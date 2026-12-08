// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>

#ifdef DPlatformFamily_Windows

#include <Mib/Concurrency/Actor/Timer>
#include <Mib/Container/Set>
#include <Mib/Core/PlatformSpecific/WindowsError>
#include <Mib/Core/PlatformSpecific/WindowsRegistry>
#include <Mib/Core/PlatformSpecific/WindowsString>
#include <Mib/File/File>

#include <Windows.h>
#include <TlHelp32.h>

#include "AgentConfig_App_DesktopHelper.h"

namespace NMib::NAgentConfig::NDesktopHelper
{
	using namespace NMib::NStr;
	using namespace NMib::NConcurrency;

	namespace
	{
		constexpr fp64 gc_GamePollInterval = 5.0;

		// On processors where one CCD has stacked cache, such as the Ryzen X3D parts with two CCDs, the logical processors that share
		// the smaller L3 cache. Zero when every L3 cache is the same size, or when the processors span several processor groups
		uint64 fg_SmallerL3CacheProcessors()
		{
			if (GetActiveProcessorGroupCount() != 1)
				return 0;

			DWORD Length = 0;
			if (GetLogicalProcessorInformationEx(RelationCache, nullptr, &Length) || GetLastError() != ERROR_INSUFFICIENT_BUFFER)
				return 0;

			NContainer::CByteVector Buffer;
			Buffer.f_SetLen(Length);

			if (!GetLogicalProcessorInformationEx(RelationCache, (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)Buffer.f_GetArray(), &Length))
				return 0;

			struct CL3Cache
			{
				uint32 m_Size;
				uint64 m_Mask;
			};

			NContainer::TCVector<CL3Cache> L3Caches;

			for (umint Offset = 0; Offset < Length;)
			{
				auto const *pInfo = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)(Buffer.f_GetArray() + Offset);
				Offset += pInfo->Size;

				if (pInfo->Relationship == RelationCache && pInfo->Cache.Level == 3)
					L3Caches.f_Insert(CL3Cache{.m_Size = pInfo->Cache.CacheSize, .m_Mask = uint64(pInfo->Cache.GroupMask.Mask)});
			}

			if (L3Caches.f_IsEmpty())
				return 0;

			uint32 SmallestSize = L3Caches[0].m_Size;
			uint32 LargestSize = L3Caches[0].m_Size;

			for (auto const &Cache : L3Caches)
			{
				SmallestSize = fg_Min(SmallestSize, Cache.m_Size);
				LargestSize = fg_Max(LargestSize, Cache.m_Size);
			}

			if (SmallestSize == LargestSize)
				return 0;

			uint64 Mask = 0;

			for (auto const &Cache : L3Caches)
			{
				if (Cache.m_Size == SmallestSize)
					Mask |= Cache.m_Mask;
			}

			return Mask;
		}

		// The executables that Game Bar has recognized as games, which is also what the AMD 3D V-Cache driver goes by when it
		// prefers the cores with the larger cache for a game
		NContainer::TCSet<CStr> fg_KnownGameExecutables()
		{
			NContainer::TCSet<CStr> Executables;

			try
			{
				NMib::NPlatform::CWin32_Registry Registry(NMib::NPlatform::CWin32_Registry::ERegRoot_CurrentUser, "System\\GameConfigStore\\Children");

				NContainer::TCVector<CStr> Children;
				Registry.f_EnumKeys("", Children);

				for (auto const &Child : Children)
				{
					CStr Path = Registry.f_Read_Str(Child, "MatchedExeFullPath", "");

					if (!Path.f_IsEmpty())
						Executables[NStr::NPlatform::fg_WindowsUpperCaseName(NFile::CFile::fs_GetFile(Path))];
				}
			}
			catch (NException::CException const &)
			{
				// Without Game Bar's store no game is known
			}

			return Executables;
		}

		// Matches by file name, since anti-cheat protection often denies opening a game's process to read its path
		CStr fg_RunningGame()
		{
			auto KnownGames = fg_KnownGameExecutables();

			if (KnownGames.f_IsEmpty())
				return {};

			HANDLE pSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

			if (pSnapshot == INVALID_HANDLE_VALUE)
				return {};

			auto CloseSnapshot = g_OnScopeExit / [&]
				{
					CloseHandle(pSnapshot);
				}
			;

			PROCESSENTRY32W ProcessEntry;
			ProcessEntry.dwSize = sizeof(ProcessEntry);

			for (bool bValid = Process32FirstW(pSnapshot, &ProcessEntry); bValid; bValid = Process32NextW(pSnapshot, &ProcessEntry))
			{
				CStr Name = NStr::NPlatform::fg_StrFromWindows(CWStr(ProcessEntry.szExeFile));

				if (KnownGames.f_FindEqual(NStr::NPlatform::fg_WindowsUpperCaseName(Name)))
					return Name;
			}

			return {};
		}
	}

	// The helper and the processes it launches share a job, and the affinity of the job limits them all at once, also the
	// processes of runs that started before the game did. The job doesn't allow breakaway: the MSYS runtime of Git's bash starts
	// native programs breaking away from every job that allows it, and launches that don't ask to break away are unaffected
	TCFuture<void> CDesktopHelperActor::fp_StartGameAffinity()
	{
		uint64 Mask = fg_SmallerL3CacheProcessors();

		if (!Mask)
			co_return {};

		HANDLE pJob = CreateJobObjectW(nullptr, nullptr);

		if (!pJob)
		{
			DMibLogWithCategory(DesktopHelper, Error, "Failed to create the job for game affinity: {}", NMib::NPlatform::fg_Win32_GetLastErrorStr());
			co_return {};
		}

		if (!AssignProcessToJobObject(pJob, GetCurrentProcess()))
		{
			DMibLogWithCategory(DesktopHelper, Error, "Failed to put the helper in the job for game affinity: {}", NMib::NPlatform::fg_Win32_GetLastErrorStr());
			CloseHandle(pJob);
			co_return {};
		}

		mp_pGameAffinityJob = pJob;
		mp_GameAffinityMask = Mask;

		DMibLogWithCategory(DesktopHelper, Info, "While a game runs, launched processes are limited to the processors {nfh}", Mask);

		fp_UpdateGameAffinity();

		mp_GameAffinityTimerSubscription = co_await fg_RegisterTimer
			(
				gc_GamePollInterval
				, [this]() -> TCFuture<void>
				{
					fp_UpdateGameAffinity();
					co_return {};
				}
			)
		;

		co_return {};
	}

	void CDesktopHelperActor::fp_UpdateGameAffinity()
	{
		if (!mp_pGameAffinityJob)
			return;

		CStr Game = fg_RunningGame();
		bool bLimit = !Game.f_IsEmpty();

		if (bLimit == mp_bGameAffinityLimited)
			return;

		// Without the affinity limit the processes would keep the affinity they last had, so the limit is lifted by setting it
		// to every processor of the system
		DWORD_PTR ProcessAffinity = 0;
		DWORD_PTR SystemAffinity = 0;

		if (!GetProcessAffinityMask(GetCurrentProcess(), &ProcessAffinity, &SystemAffinity))
		{
			DMibLogWithCategory(DesktopHelper, Error, "Failed to get the processors of the system: {}", NMib::NPlatform::fg_Win32_GetLastErrorStr());
			return;
		}

		JOBOBJECT_EXTENDED_LIMIT_INFORMATION LimitInfo;
		NMemory::fg_MemClear(LimitInfo);
		LimitInfo.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_AFFINITY;
		LimitInfo.BasicLimitInformation.Affinity = bLimit ? DWORD_PTR(mp_GameAffinityMask) : SystemAffinity;

		if (!SetInformationJobObject(mp_pGameAffinityJob, JobObjectExtendedLimitInformation, &LimitInfo, sizeof(LimitInfo)))
		{
			DMibLogWithCategory(DesktopHelper, Error, "Failed to set the processor affinity of launched processes: {}", NMib::NPlatform::fg_Win32_GetLastErrorStr());
			return;
		}

		mp_bGameAffinityLimited = bLimit;

		if (bLimit)
			DMibLogWithCategory(DesktopHelper, Info, "{} is running, limiting launched processes to the processors {nfh}", Game, mp_GameAffinityMask);
		else
			DMibLogWithCategory(DesktopHelper, Info, "No game is running, launched processes can use every processor");
	}

	void CDesktopHelperActor::fp_StopGameAffinity()
	{
		mp_GameAffinityTimerSubscription.f_Clear();

		if (!mp_pGameAffinityJob)
			return;

		CloseHandle(mp_pGameAffinityJob);
		mp_pGameAffinityJob = nullptr;
	}
}

#endif
