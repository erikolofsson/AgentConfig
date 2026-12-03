// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>

#include "AgentConfig_App_ClaudeStatusLine_Usage.h"

namespace NMib::NAgentConfig::NClaudeStatusLine
{
	using namespace NMib::NStr;

	namespace
	{
		CUsageLimit fg_UsageLimit(CStr const &_Name, NEncoding::CJsonSorted const *_pPercent, NEncoding::CJsonSorted const *_pResetsAt)
		{
			NStorage::TCOptional<int64> ResetsAt = fg_ToEpoch(_pResetsAt);

			return CUsageLimit{.m_Name = _Name, .m_Percent = fg_JsonNumber(_pPercent), .m_ResetsAt = ResetsAt ? *ResetsAt : 0};
		}

		// The monthly spend cap of a usage answer: "spend", or the older "extra_usage" without it. None when spending is off
		NStorage::TCOptional<CSpendLimit> fg_SpendLimit(NEncoding::CJsonSorted const &_Usage)
		{
			if (NEncoding::CJsonSorted const *pSpend = fg_JsonMember(&_Usage, "spend"))
			{
				NEncoding::CJsonSorted const *pEnabled = fg_JsonMember(pSpend, "enabled");
				NEncoding::CJsonSorted const *pUsed = fg_JsonMember(pSpend, "used");

				if (!pUsed || !pEnabled || !pEnabled->f_AsBoolean(false))
					return {};

				CSpendLimit Spend;

				Spend.m_Currency = fg_JsonText(fg_JsonMember(pUsed, "currency"));
				Spend.m_UsedMinor = fg_JsonNumber(fg_JsonMember(pUsed, "amount_minor")).f_ToInt();

				if (NEncoding::CJsonSorted const *pExponent = fg_JsonMember(pUsed, "exponent"))
					Spend.m_Exponent = fg_JsonNumber(pExponent).f_ToInt();

				if (NEncoding::CJsonSorted const *pLimitAmount = fg_JsonMember(fg_JsonMember(pSpend, "limit"), "amount_minor"))
					Spend.m_LimitMinor = fg_JsonNumber(pLimitAmount).f_ToInt();

				return Spend;
			}

			NEncoding::CJsonSorted const *pExtraUsage = fg_JsonMember(&_Usage, "extra_usage");
			NEncoding::CJsonSorted const *pEnabled = fg_JsonMember(pExtraUsage, "is_enabled");

			if (!pEnabled || !pEnabled->f_AsBoolean(false))
				return {};

			CSpendLimit Spend;

			Spend.m_Currency = fg_JsonText(fg_JsonMember(pExtraUsage, "currency"));
			Spend.m_UsedMinor = fg_JsonNumber(fg_JsonMember(pExtraUsage, "used_credits")).f_Floor().f_ToInt();

			if (NEncoding::CJsonSorted const *pDecimals = fg_JsonMember(pExtraUsage, "decimal_places"))
				Spend.m_Exponent = fg_JsonNumber(pDecimals).f_ToInt();

			if (NEncoding::CJsonSorted const *pLimit = fg_JsonMember(pExtraUsage, "monthly_limit"))
				Spend.m_LimitMinor = fg_JsonNumber(pLimit).f_ToInt();

			return Spend;
		}
	}

	// Claude Code's global config: .claude.json in CLAUDE_CONFIG_DIR, or in the home directory
	CStr fg_ClaudeGlobalConfigPath()
	{
		CStr ConfigDirectory = fg_GetSys()->f_GetEnvironmentVariable("CLAUDE_CONFIG_DIR");

		if (!ConfigDirectory)
			ConfigDirectory = fg_GetHomeDirectory();

		return ConfigDirectory / ".claude.json";
	}

	// The usage answer that Claude Code cached in _GlobalConfig, its .claude.json, as cachedUsageUtilization. None unless it is for the
	// account signed in and was fetched less than _MaxAgeMs before _NowMs, or when Claude Code no longer keeps it there
	NStorage::TCOptional<CCachedClaudeUsage> fg_CachedClaudeUsage(NEncoding::CJsonSorted const &_GlobalConfig, int64 _NowMs, int64 _MaxAgeMs)
	{
		NEncoding::CJsonSorted const *pCached = fg_JsonMember(&_GlobalConfig, "cachedUsageUtilization");
		NEncoding::CJsonSorted const *pUsage = fg_JsonMember(pCached, "utilization");
		NEncoding::CJsonSorted const *pFetchedAt = fg_JsonMember(pCached, "fetchedAtMs");
		CStr Account = fg_JsonText(fg_JsonMember(fg_JsonMember(&_GlobalConfig, "oauthAccount"), "accountUuid"));

		if (!pUsage || !pUsage->f_IsObject() || !pFetchedAt || !Account || fg_JsonText(fg_JsonMember(pCached, "accountUuid")) != Account)
			return {};

		int64 FetchedAtMs = fg_JsonNumber(pFetchedAt).f_ToInt();
		int64 AgeMs = _NowMs - FetchedAtMs;

		if (AgeMs < 0 || AgeMs >= _MaxAgeMs)
			return {};

		return CCachedClaudeUsage{.m_Usage = *pUsage, .m_FetchedAtMs = FetchedAtMs};
	}

	// The weekly limits and the spend cap of a usage answer: the rate_limits of Claude Code's get_usage answer, or the copy of it Claude
	// Code caches. The limits come from its limits[] rows, and from model_scoped and seven_day when it has none, as an answer that
	// get_usage serves from what it had cached
	CClaudeCache fg_ClaudeFromUsage(NEncoding::CJsonSorted const &_Usage)
	{
		CClaudeCache Claude;
		NEncoding::CJsonSorted const *pLimits = fg_JsonMember(&_Usage, "limits");

		if (pLimits && pLimits->f_IsArray())
		{
			for (NEncoding::CJsonSorted const &Entry : pLimits->f_Array())
			{
				NEncoding::CJsonSorted const *pKind = fg_JsonMember(&Entry, "kind");

				if (!pKind || !pKind->f_IsString())
					continue;

				bool bScoped = pKind->f_String() == "weekly_scoped";

				if (!bScoped && pKind->f_String() != "weekly_all")
					continue;

				CUsageLimit Limit = fg_UsageLimit
					(
						fg_JsonText(fg_JsonMember(fg_JsonMember(fg_JsonMember(&Entry, "scope"), "model"), "display_name"))
						, fg_JsonMember(&Entry, "percent")
						, fg_JsonMember(&Entry, "resets_at")
					)
				;

				if (bScoped)
					Claude.m_Scoped = Limit;
				else
					Claude.m_AllModels = Limit;
			}
		}
		else
		{
			NEncoding::CJsonSorted const *pModelScoped = fg_JsonMember(&_Usage, "model_scoped");

			if (pModelScoped && pModelScoped->f_IsArray())
			{
				for (NEncoding::CJsonSorted const &Entry : pModelScoped->f_Array())
				{
					NEncoding::CJsonSorted const *pName = fg_JsonMember(&Entry, "display_name");
					NEncoding::CJsonSorted const *pPercent = fg_JsonMember(&Entry, "utilization");

					if (pName && pName->f_IsString() && pPercent)
						Claude.m_Scoped = fg_UsageLimit(pName->f_String(), pPercent, fg_JsonMember(&Entry, "resets_at"));
				}
			}

			NEncoding::CJsonSorted const *pSevenDay = fg_JsonMember(&_Usage, "seven_day");

			if (NEncoding::CJsonSorted const *pPercent = fg_JsonMember(pSevenDay, "utilization"))
				Claude.m_AllModels = fg_UsageLimit({}, pPercent, fg_JsonMember(pSevenDay, "resets_at"));
		}

		Claude.m_Spend = fg_SpendLimit(_Usage);

		return Claude;
	}
}
