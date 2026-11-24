// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/File/File>

#include <cmath>
#include <cstdlib>

#include "AgentConfig_App_ClaudeStatusLine_Settings.h"
#include "AgentConfig_App_ClaudeStatusLine_Cache.h"
#include "AgentConfig_App_ClaudeStatusLine_Render.h"

namespace NMib::NAgentConfig::NClaudeStatusLine
{
	using namespace NMib::NStr;

	namespace
	{
		constexpr int64 gc_MinimumAutoCompactWindow = 100000; // Claude Code's minimum, which smaller values are raised to

		// A window as settings hold it: a whole number of tokens of at least the minimum, or "auto"
		NStorage::TCOptional<int64> fg_SettingsWindow(NEncoding::CJsonOrdered const &_Value)
		{
			if (_Value.f_IsString())
			{
				if (_Value.f_String() == "auto")
					return int64(0);

				return {};
			}

			if (_Value.f_IsInteger())
			{
				int64 Tokens = _Value.f_Integer();

				if (Tokens >= gc_MinimumAutoCompactWindow)
					return Tokens;

				return {};
			}

			if (_Value.f_IsFloat())
			{
				double Tokens = _Value.f_Float().f_Get();

				if (std::floor(Tokens) == Tokens && Tokens >= double(gc_MinimumAutoCompactWindow) && Tokens < double(int64(1) << 53))
					return int64(Tokens);
			}

			return {};
		}

		// The settings files of _ProjectDirectory in the order Claude Code layers them, lowest first: user, project, local
		// and managed. A file that is the same as an earlier one, as the project settings of the home directory, is read once
		NContainer::TCVector<CStr> fg_SettingsFiles(CStr const &_ProjectDirectory)
		{
			CStr ConfigDirectory = fg_GetSys()->f_GetEnvironmentVariable("CLAUDE_CONFIG_DIR");

			if (!ConfigDirectory)
				ConfigDirectory = fg_GetHomeDirectory() / ".claude";

#if defined(DPlatformFamily_macOS)
			CStr ManagedDirectory = "/Library/Application Support/ClaudeCode";
#elif defined(DPlatformFamily_Windows)
			CStr ManagedDirectory = "C:/Program Files/ClaudeCode";
#else
			CStr ManagedDirectory = "/etc/claude-code";
#endif

			NContainer::TCVector<CStr> Files;

			auto fAdd = [&](CStr const &_Path)
				{
					if (Files.f_Contains(_Path) < 0)
						Files.f_Insert(_Path);
				}
			;

			fAdd(ConfigDirectory / "settings.json");

			if (_ProjectDirectory)
			{
				fAdd(_ProjectDirectory / ".claude/settings.json");
				fAdd(_ProjectDirectory / ".claude/settings.local.json");
			}

			fAdd(ManagedDirectory / "managed-settings.json");

			return Files;
		}
	}

	// A model as Claude Code keys its settings: the canonical name, which its dated, [1m], Bedrock and Vertex spellings
	// share, such as claude-opus-5-5 for claude-opus-5-5[1m], us.anthropic.claude-opus-5-5-v1:0 and claude-opus-5-5@20261001
	CStr fg_CanonicalModelName(CStr const &_Model)
	{
		CStr Name = _Model.f_Trim().f_LowerCase();

		if (aint iBracket = Name.f_FindChar('['); iBracket > 0)
			Name = Name.f_Left(iBracket);

		if (aint iVertexDate = Name.f_FindChar('@'); iVertexDate > 0)
			Name = Name.f_Left(iVertexDate);

		if (aint iProvider = Name.f_FindReverse("anthropic."); iProvider >= 0)
			Name = Name.f_Extract(iProvider + 10);

		// The Bedrock version, such as -v1:0 or -v2
		if (aint iVersion = Name.f_FindReverse("-v"); iVersion > 0)
		{
			ch8 const *pParse = Name.f_GetStr() + iVersion + 2;
			bool bDigits = *pParse >= '0' && *pParse <= '9';

			while (*pParse >= '0' && *pParse <= '9')
				++pParse;

			if (bDigits && *pParse == ':')
			{
				++pParse;

				while (*pParse >= '0' && *pParse <= '9')
					++pParse;
			}

			if (bDigits && !*pParse)
				Name = Name.f_Left(iVersion);
		}

		// A date of eight digits at the end
		umint Length = Name.f_GetLen();

		if (Length > 9 && Name.f_GetStr()[Length - 9] == '-')
		{
			bool bDate = true;

			for (umint iCharacter = Length - 8; iCharacter < Length; ++iCharacter)
				bDate = bDate && Name.f_GetStr()[iCharacter] >= '0' && Name.f_GetStr()[iCharacter] <= '9';

			if (bDate)
				Name = Name.f_Left(Length - 9);
		}

		return Name;
	}

	// CLAUDE_CODE_AUTO_COMPACT_WINDOW read the way Claude Code reads it: a number of tokens, with k or m for thousands or
	// millions, raised to the minimum when it is below it. None when it is not a usable size
	NStorage::TCOptional<int64> fg_ParseAutoCompactWindow(CStr const &_Value)
	{
		CStr Value = _Value.f_Trim();

		if (!Value)
			return {};

		ch8 Suffix = Value.f_GetStr()[Value.f_GetLen() - 1];
		double Multiplier = (Suffix == 'k' || Suffix == 'K') ? 1000.0 : (Suffix == 'm' || Suffix == 'M') ? 1000000.0 : 0.0;
		double Tokens;

		if (Multiplier > 0.0)
		{
			// JavaScript's parseFloat: the number the value starts with, in decimal
			ch8 const *pParse = Value.f_GetStr();
			ch8 const *pStart = pParse;

			if (*pParse == '+' || *pParse == '-')
				++pParse;

			bool bDigits = false;

			while (*pParse >= '0' && *pParse <= '9')
			{
				++pParse;
				bDigits = true;
			}

			if (*pParse == '.')
			{
				++pParse;

				while (*pParse >= '0' && *pParse <= '9')
				{
					++pParse;
					bDigits = true;
				}
			}

			if (!bDigits)
				return {};

			if (*pParse == 'e' || *pParse == 'E')
			{
				ch8 const *pExponent = pParse + 1;

				if (*pExponent == '+' || *pExponent == '-')
					++pExponent;

				if (*pExponent >= '0' && *pExponent <= '9')
				{
					while (*pExponent >= '0' && *pExponent <= '9')
						++pExponent;

					pParse = pExponent;
				}
			}

			Tokens = std::strtod(CStr(pStart, umint(pParse - pStart)).f_GetStr(), nullptr) * Multiplier;
		}
		else
		{
			NStorage::TCOptional<int64> Integer = fg_ParseClaudeCodeInteger(Value);

			if (!Integer)
				return {};

			Tokens = double(*Integer);
		}

		// Math.round, and Number.isSafeInteger for what it gives
		double Rounded = std::floor(Tokens + 0.5);

		if (!std::isfinite(Rounded) || Tokens < 1.0 || Rounded > double(int64(1) << 53))
			return {};

		return fg_Max(int64(Rounded), gc_MinimumAutoCompactWindow);
	}

	// Merges the autoCompactWindow of _Settings, the settings files from the lowest layer to the highest, the way Claude
	// Code does. A file's model entries go over those of lower files, unless the file sets a top-level window, which
	// replaces the default and every lower entry. Within a file, an entry under the canonical name wins over its aliases
	CAutoCompactWindows fg_MergeAutoCompactWindows(NContainer::TCVector<NEncoding::CJsonOrdered> const &_Settings)
	{
		CAutoCompactWindows Windows;

		for (NEncoding::CJsonOrdered const &Settings : _Settings)
		{
			if (!Settings.f_IsObject())
				continue;

			NContainer::TCMap<CStr, int64> FileByModel;

			if (auto const *pModelSettings = Settings.f_GetMember("modelSettings", NEncoding::EJsonType_Object))
			{
				for (auto const &Entry : pModelSettings->f_Object())
				{
					auto const *pWindow = Entry.f_Value().f_IsObject() ? Entry.f_Value().f_GetMember("autoCompactWindow") : nullptr;

					if (!pWindow)
						continue;

					NStorage::TCOptional<int64> Window = fg_SettingsWindow(*pWindow);

					if (!Window)
						continue;

					CStr Canonical = fg_CanonicalModelName(Entry.f_Name());

					if (Entry.f_Name() == Canonical || !FileByModel.f_FindEqual(Canonical))
						FileByModel[Canonical] = *Window;
				}
			}

			NStorage::TCOptional<int64> FileDefault;

			if (auto const *pWindow = Settings.f_GetMember("autoCompactWindow"))
				FileDefault = fg_SettingsWindow(*pWindow);

			if (FileDefault)
			{
				Windows.m_Default = FileDefault;
				Windows.m_ByModel = fg_Move(FileByModel);
			}
			else
			{
				for (int64 const &Window : FileByModel)
					Windows.m_ByModel[FileByModel.fs_GetKey(Window)] = Window;
			}
		}

		return Windows;
	}

	// The window that applies to _ModelID: its own entry, else the default. 0 when it is "auto" or not set, and Claude
	// Code's own window for the model applies
	int64 fg_ResolveAutoCompactWindow(CAutoCompactWindows const &_Windows, CStr const &_ModelID)
	{
		if (auto const *pWindow = _Windows.m_ByModel.f_FindEqual(fg_CanonicalModelName(_ModelID)))
			return *pWindow;

		return _Windows.m_Default.f_Get(int64(0));
	}

	// Reads the settings files that apply in _ProjectDirectory. A file that is missing or not valid JSON counts as empty
	CAutoCompactWindows fg_ReadAutoCompactWindows(CStr const &_ProjectDirectory)
	{
		NContainer::TCVector<NEncoding::CJsonOrdered> Settings;

		for (CStr const &File : fg_SettingsFiles(_ProjectDirectory))
		{
			try
			{
				if (NFile::CFile::fs_FileExists(File, NFile::EFileAttrib_File))
					Settings.f_Insert(NEncoding::CJsonOrdered::fs_FromString(NFile::CFile::fs_ReadStringFromFile(File, true), File));
			}
			catch (NException::CException const &)
			{
			}
		}

		return fg_MergeAutoCompactWindows(Settings);
	}
}
