// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/Concurrency/AsyncDestroy>
#include <Mib/Concurrency/ConcurrencyManager>
#include <Mib/File/File>
#include <Mib/Process/ProcessLaunchActor>

#include "AgentConfig_App_ClaudeStatusLine_Refresh.h"
#include "AgentConfig_App_ClaudeStatusLine_Usage.h"

namespace NMib::NAgentConfig::NClaudeStatusLine
{
	using namespace NMib::NStr;
	using namespace NMib::NConcurrency;

	namespace
	{
		constexpr int64 gc_ClaudeCachedUsageMaxAgeMs = 60000; // The age of usage Claude Code cached that is used instead of asking it

		// A >= 7 day window from a codex rate limit snapshot, tolerating both key styles
		struct CWeeklyWindow
		{
			fp64 m_Percent = 0.0;
			int64 m_ResetsAt = 0;
			int64 m_WindowSeconds = 0;
		};

		// The credit balance from a codex rate limit snapshot, tolerating both key styles. The balance is a decimal string
		NStorage::TCOptional<fp64> fg_Credits(NEncoding::CJsonSorted const *_pRateLimits)
		{
			NEncoding::CJsonSorted const *pCredits = fg_JsonMember(_pRateLimits, "credits");
			NEncoding::CJsonSorted const *pBalance = fg_JsonMember(pCredits, "balance");
			NEncoding::CJsonSorted const *pUnlimited = fg_JsonMember(pCredits, "unlimited");

			if (!pBalance || (pUnlimited && pUnlimited->f_AsBoolean(false)))
				return {};

			return fg_JsonNumber(pBalance);
		}

		NStorage::TCOptional<CWeeklyWindow> fg_WeeklyWindow(NEncoding::CJsonSorted const *_pRateLimits)
		{
			for (ch8 const *pKey : {"primary", "secondary"})
			{
				NEncoding::CJsonSorted const *pWindow = fg_JsonMember(_pRateLimits, pKey);

				if (!pWindow || !pWindow->f_IsObject())
					continue;

				NEncoding::CJsonSorted const *pMinutes = fg_JsonMember(pWindow, "windowDurationMins");

				if (!pMinutes)
					pMinutes = fg_JsonMember(pWindow, "window_minutes");

				fp64 Minutes = fg_JsonNumber(pMinutes);

				if (Minutes < 10080.0)
					continue;

				NEncoding::CJsonSorted const *pPercent = fg_JsonMember(pWindow, "usedPercent");

				if (!pPercent)
					pPercent = fg_JsonMember(pWindow, "used_percent");

				NEncoding::CJsonSorted const *pResetsAt = fg_JsonMember(pWindow, "resetsAt");

				if (!pResetsAt)
					pResetsAt = fg_JsonMember(pWindow, "resets_at");

				NStorage::TCOptional<int64> ResetsAt = fg_ToEpoch(pResetsAt);

				if (pPercent && ResetsAt && *ResetsAt)
					return CWeeklyWindow{.m_Percent = fg_JsonNumber(pPercent), .m_ResetsAt = *ResetsAt, .m_WindowSeconds = Minutes.f_ToInt() * 60};
			}

			return {};
		}

		// Whether codex is set up here: an executable at the installed path or on the path, or session rollouts.
		// Blocking file work
		bool fg_CodexInstalledBlocking()
		{
			CStr Home = fg_GetHomeDirectory();

			if (NFile::CFile::fs_FileExists(Home / ".local/bin/codex", NFile::EFileAttrib_File))
				return true;

			if (NFile::CFile::fs_FileExists(Home / ".codex/sessions", NFile::EFileAttrib_Directory))
				return true;

			for (CStr const &Directory : fg_GetSys()->f_GetEnvironmentVariable("PATH").f_Split<true>(":"))
			{
				if (NFile::CFile::fs_IsPathAbsolute(Directory) && NFile::CFile::fs_FileExists(Directory / "codex", NFile::EFileAttrib_File))
					return true;
			}

			return false;
		}

		// Variables Claude Code sets for the processes of a session, which the claude started for the usage is not part of
		constexpr CStr gc_ClaudeSessionVariables[] =
			{
				gc_Str<"CLAUDECODE">
				, gc_Str<"CLAUDE_PID">
				, gc_Str<"CLAUDE_CODE_ENTRYPOINT">
				, gc_Str<"CLAUDE_CODE_SESSION_ID">
				, gc_Str<"CLAUDE_CODE_CHILD_SESSION">
				, gc_Str<"CLAUDE_CODE_CHILD_NOTES_DIR">
				, gc_Str<"CLAUDE_CODE_BRIDGE_SESSION_ID">
				, gc_Str<"CLAUDE_CODE_MESSAGING_SOCKET">
				, gc_Str<"CLAUDE_CODE_MESSAGING_TOKEN">
				, gc_Str<"CLAUDE_CODE_SESSION_ATTENDED">
				, gc_Str<"CLAUDE_CODE_SSE_PORT">
			}
		;

		// Starts the process of _Params, writes _Requests to its standard input, and resolves with the first line it writes to
		// standard output that is a JSON message _fMatch accepts. Fails when the launch fails, when the process exits first, or
		// when no such message comes in time. The process is stopped when the coroutine returns
		auto fg_ExchangeJsonLines(NProcess::CProcessLaunchParams _Params, CStr _Description, CStr _Requests, NFunction::TCFunction<bool (NEncoding::CJsonSorted const &_Message)> _fMatch)
			-> TCFuture<NEncoding::CJsonSorted>
		{
			// Started resolves when the process is running, Answer when the message is in.
			// Both carry the failure when the launch fails or the process exits early
			TCPromise<void> Started;
			TCPromise<NEncoding::CJsonSorted> Answer;
			auto fFail = [Started, Answer](NException::CExceptionPointer const &_pException)
				{
					if (!Started.f_IsSet())
						Started.f_SetException(_pException);

					if (!Answer.f_IsSet())
						Answer.f_SetException(_pException);
				}
			;

			NProcess::CProcessLaunchActor::CLaunch Launch{fg_Move(_Params)};

			// A stop is enough, the process exits on it; nothing waits for that exit
			Launch.m_DestructFlags = NProcess::EProcessLaunchCloseFlag_StopProcess;
			Launch.m_Params.m_fOnStateChange = [Started, fFail, _Description](NProcess::CProcessLaunchStateChangeVariant const &_State, fp64 _TimeSinceStart)
				{
					switch (_State.f_GetTypeID())
					{
					case NProcess::EProcessLaunchState_Launched:
						if (!Started.f_IsSet())
							Started.f_SetResult();
						break;
					case NProcess::EProcessLaunchState_LaunchFailed:
						fFail(DMibErrorInstance(fg_Format("Launching {} failed: {}", _Description, _State.f_Get<NProcess::EProcessLaunchState_LaunchFailed>())));
						break;
					case NProcess::EProcessLaunchState_Exited:
						fFail(DMibErrorInstance(fg_Format("{} exited with {} before answering", _Description, _State.f_Get<NProcess::EProcessLaunchState_Exited>())));
						break;
					}
				}
			;

			// The output comes in pieces that need not end where a line does
			TCSharedPointer<CStr> pPending = fg_Construct();

			Launch.m_Params.m_fOnOutput = [Answer, pPending, fMatch = fg_Move(_fMatch)](NProcess::EProcessLaunchOutputType _OutputType, CStr const &_Output)
				{
					if (_OutputType != NProcess::EProcessLaunchOutputType_StdOut || Answer.f_IsSet())
						return;

					CStr &Pending = *pPending;

					Pending += _Output;

					for (aint iEnd = Pending.f_FindChar('\n'); iEnd >= 0; iEnd = Pending.f_FindChar('\n'))
					{
						CStr Line = Pending.f_Left(umint(iEnd));

						Pending = Pending.f_Extract(iEnd + 1);

						NEncoding::CJsonSorted Message;

						try
						{
							Message = NEncoding::CJsonSorted::fs_FromString(Line);
						}
						catch (NException::CException const &)
						{
							// Not one of the protocol's JSON lines
							continue;
						}

						if (fMatch(Message))
						{
							Answer.f_SetResult(fg_Move(Message));
							return;
						}
					}
				}
			;

			TCActor<NProcess::CProcessLaunchActor> LaunchActor = fg_ConstructActor<NProcess::CProcessLaunchActor>();

			auto AsyncDestroy = co_await fg_AsyncDestroy(LaunchActor);

			auto Subscription = co_await (LaunchActor(&NProcess::CProcessLaunchActor::f_Launch, Launch, fg_CurrentActor()) % fg_Format("Launching {}", _Description));

			// The requests go through the launch's stdin pipe, which exists once the launch has
			// reported the process as running; written earlier they are dropped
			co_await (Started.f_Future().f_Timeout(10.0, "Not running after 10 seconds") % fg_Format("Starting {}", _Description));

			LaunchActor(&NProcess::CProcessLaunchActor::f_SendStdIn, CStrIO(_Requests)).f_DiscardResult();

			co_return co_await (Answer.f_Future().f_Timeout(15.0, "No answer within 15 seconds") % fg_Format("Waiting for the answer of {}", _Description));
		}

		// Live read over the app-server's JSON-RPC stdio protocol
		TCFuture<CCodexCache> fg_CodexFromAppServer()
		{
			CStr Executable;
			{
				auto BlockingActorCheckout = fg_BlockingActor();

				Executable = co_await
					(
						g_Dispatch(BlockingActorCheckout) / [Installed = fg_GetHomeDirectory() / ".local/bin/codex"]
						{
							return NFile::CFile::fs_FileExists(Installed, NFile::EFileAttrib_File) ? Installed : CStr{};
						}
					)
				;
			}

			// Without the installed binary, codex is looked up on the path
			bool bLocate = Executable.f_IsEmpty();

			if (bLocate)
				Executable = "codex";

			NProcess::CProcessLaunchParams Params = NProcess::CProcessLaunchParams::fs_LaunchExecutable(Executable, {"app-server"}, NFile::CFile::fs_GetCurrentDirectory(), nullptr);

			Params.m_bAllowExecutableLocate = bLocate;

			NEncoding::CJsonSorted Message = co_await fg_ExchangeJsonLines
				(
					fg_Move(Params)
					, "codex app-server"
					, "{\"id\":0,\"method\":\"initialize\",\"params\":{\"clientInfo\":"
					"{\"name\":\"statusline\",\"title\":\"statusline\",\"version\":\"0.1.0\"}}}\n"
					"{\"method\":\"initialized\",\"params\":null}\n"
					"{\"id\":1,\"method\":\"account/rateLimits/read\",\"params\":null}\n"
					, [](NEncoding::CJsonSorted const &_Message)
					{
						NEncoding::CJsonSorted const *pID = fg_JsonMember(&_Message, "id");

						return pID && pID->f_IsInteger() && pID->f_Integer() == 1;
					}
				)
			;

			NEncoding::CJsonSorted const *pRateLimits = fg_JsonMember(fg_JsonMember(&Message, "result"), "rateLimits");
			NStorage::TCOptional<CWeeklyWindow> Window = fg_WeeklyWindow(pRateLimits);

			if (!Window)
				co_return DMibErrorInstance(fg_Format("codex app-server answered account/rateLimits/read without a weekly window: {}", Message.f_ToString()));

			int64 Now = fg_UnixNow();

			co_return CCodexCache
				{
					.m_Percent = Window->m_Percent
					, .m_ResetsAt = Window->m_ResetsAt
					, .m_WindowSeconds = Window->m_WindowSeconds
					, .m_Credits = fg_Credits(pRateLimits)
					, .m_FetchedAt = Now
					, .m_SnapshotAt = Now
				}
			;
		}

		// The usage from a get_usage control request to a headless Claude Code, the request behind the usage call of its SDK. Claude
		// Code answers with its own sign-in, from the copy it cached when that is fresh and otherwise from a fetch, which it caches.
		// No prompt is sent, so no model is asked, and it starts without settings, MCP servers or a saved session
		TCFuture<NEncoding::CJsonSorted> fg_ClaudeUsageFromCli()
		{
			// The Claude Code running the session, else the installed one, else claude looked up on the path
			CStr Executable;
			{
				auto BlockingActorCheckout = fg_BlockingActor();

				Executable = co_await
					(
						g_Dispatch(BlockingActorCheckout) / [Running = fg_GetSys()->f_GetEnvironmentVariable("CLAUDE_CODE_EXECPATH"), Installed = fg_GetHomeDirectory() / ".local/bin/claude"]
						{
							if (Running && NFile::CFile::fs_FileExists(Running, NFile::EFileAttrib_File))
								return Running;

							return NFile::CFile::fs_FileExists(Installed, NFile::EFileAttrib_File) ? Installed : CStr{};
						}
					)
				;
			}

			bool bLocate = Executable.f_IsEmpty();

			if (bLocate)
				Executable = "claude";

			NProcess::CProcessLaunchParams Params = NProcess::CProcessLaunchParams::fs_LaunchExecutable
				(
					Executable
					,
					{
						"-p"
						, "--input-format"
						, "stream-json"
						, "--output-format"
						, "stream-json"
						, "--verbose"
						, "--strict-mcp-config"
						, "--setting-sources="
						, "--no-session-persistence"
					}
					, fg_GetHomeDirectory()
					, nullptr
				)
			;

			Params.m_bAllowExecutableLocate = bLocate;
			Params.m_bMergeEnvironment = false;
			Params.m_Environment = fg_GetSys()->f_Environment();

			for (CStr const &Variable : gc_ClaudeSessionVariables)
				Params.m_Environment.f_Remove(Variable);

			NEncoding::CJsonSorted Message = co_await fg_ExchangeJsonLines
				(
					fg_Move(Params)
					, "claude"
					, "{\"type\":\"control_request\",\"request_id\":\"initialize\",\"request\":{\"subtype\":\"initialize\"}}\n"
					"{\"type\":\"control_request\",\"request_id\":\"usage\",\"request\":{\"subtype\":\"get_usage\",\"skip_behaviors\":true}}\n"
					, [](NEncoding::CJsonSorted const &_Message)
					{
						if (fg_JsonText(fg_JsonMember(&_Message, "type")) != "control_response")
							return false;

						return fg_JsonText(fg_JsonMember(fg_JsonMember(&_Message, "response"), "request_id")) == "usage";
					}
				)
			;

			NEncoding::CJsonSorted const *pResponse = fg_JsonMember(&Message, "response");

			if (fg_JsonText(fg_JsonMember(pResponse, "subtype")) != "success")
				co_return DMibErrorInstance(fg_Format("claude answered get_usage with an error: {}", fg_JsonText(fg_JsonMember(pResponse, "error"))));

			NEncoding::CJsonSorted const *pUsage = fg_JsonMember(pResponse, "response");

			if (!pUsage || !pUsage->f_IsObject())
				co_return DMibErrorInstance(fg_Format("claude answered get_usage without the usage: {}", Message.f_ToString()));

			co_return *pUsage;
		}

		// Fallback: last rate_limits snapshot in the newest session rollout. Blocking file work
		// that never suspends; the wrapped result carries a failure, its own or one that escaped
		TCWrapped<CCodexCache> fg_CodexFromRolloutBlocking()
		{
			CStr Base = fg_GetHomeDirectory() / ".codex/sessions";
			NContainer::TCVector<CStr> Directories;
			auto fSortedDirectories = [](CStr const &_Path)
				{
					NContainer::TCVector<CStr> Found = NFile::CFile::fs_FindFiles(_Path / "*", NFile::EFileAttrib_Directory);

					Found.f_Sort();

					return Found;
				}
			;

			for (CStr const &Year : fSortedDirectories(Base))
			{
				for (CStr const &Month : fSortedDirectories(Year))
				{
					for (CStr const &Day : fSortedDirectories(Month))
						Directories.f_Insert(Day);
				}
			}

			struct CRollout
			{
				CStr m_Path;
				NTime::CTime m_Modified;
			};

			NContainer::TCVector<CRollout> Files;

			for (umint iDirectory = Directories.f_GetLen() > 2 ? Directories.f_GetLen() - 2 : 0; iDirectory < Directories.f_GetLen(); ++iDirectory)
			{
				try
				{
					for (CStr const &Path : NFile::CFile::fs_FindFiles(Directories[iDirectory] / "rollout-*.jsonl", NFile::EFileAttrib_File))
						Files.f_Insert(CRollout{.m_Path = Path, .m_Modified = NFile::CFile::fs_GetWriteTime(Path)});
				}
				catch (NException::CException const &)
				{
					// Directory vanished mid-scan
				}
			}

			if (Files.f_IsEmpty())
				co_return DMibErrorInstance(fg_Format("No rollout files in the newest session days under {}", Base));

			CRollout const *pNewest = &Files[0];

			for (CRollout const &File : Files)
			{
				if (File.m_Modified > pNewest->m_Modified)
					pNewest = &File;
			}

			CStr Text;
			{
				NFile::CFile File(pNewest->m_Path, NFile::EFileOpen_Read | NFile::EFileOpen_ShareAll);
				int64 Length = File.f_GetLength();
				int64 Start = fg_Max(int64(0), Length - 400000);
				NContainer::CByteVector Buffer;

				Buffer.f_SetLen(umint(Length - Start));
				File.f_SetPosition(Start);
				File.f_Read(Buffer.f_GetArray(), Buffer.f_GetLen());

				Text = CStr((ch8 const *)Buffer.f_GetArray(), Buffer.f_GetLen());
			}

			NStorage::TCOptional<CWeeklyWindow> Best;
			NStorage::TCOptional<fp64> BestCredits;
			CStr BestTimestamp;

			for (CStr const &Line : Text.f_Split("\n"))
			{
				if (Line.f_Find("\"rate_limits\"") < 0)
					continue;

				NEncoding::CJsonSorted Entry;

				try
				{
					Entry = NEncoding::CJsonSorted::fs_FromString(Line);
				}
				catch (NException::CException const &)
				{
					// A line cut by the 400 KB window, or not JSON
					continue;
				}

				NEncoding::CJsonSorted const *pRateLimits = fg_JsonMember(fg_JsonMember(&Entry, "payload"), "rate_limits");
				NStorage::TCOptional<CWeeklyWindow> Window = fg_WeeklyWindow(pRateLimits);

				if (!Window)
					continue;

				Best = Window;
				BestCredits = fg_Credits(pRateLimits);
				BestTimestamp.f_Clear();

				NEncoding::CJsonSorted const *pTimestamp = fg_JsonMember(&Entry, "timestamp");

				if (pTimestamp && pTimestamp->f_IsString())
					BestTimestamp = pTimestamp->f_String();
			}

			if (!Best)
				co_return DMibErrorInstance(fg_Format("No rate_limits snapshot with a weekly window in {}", pNewest->m_Path));

			NStorage::TCOptional<int64> SnapshotAt;

			if (!BestTimestamp.f_IsEmpty())
			{
				NEncoding::CJsonSorted Timestamp;

				Timestamp = BestTimestamp;
				SnapshotAt = fg_ToEpoch(&Timestamp);
			}

			co_return CCodexCache
				{
					.m_Percent = Best->m_Percent
					, .m_ResetsAt = Best->m_ResetsAt
					, .m_WindowSeconds = Best->m_WindowSeconds
					, .m_Credits = BestCredits
					, .m_FetchedAt = fg_UnixNow()
					, .m_SnapshotAt = SnapshotAt ? *SnapshotAt : 0
				}
			;
		}

		TCFuture<CCodexCache> fg_CodexFromRollout()
		{
			auto BlockingActorCheckout = fg_BlockingActor();

			// The dispatched coroutine unwraps the result, so the future carries the value or the failure
			co_return co_await
				(
					g_Dispatch(BlockingActorCheckout) / []() -> TCFuture<CCodexCache>
					{
						co_return co_await fg_CodexFromRolloutBlocking();
					}
					% "Reading the codex session rollouts"
				)
			;
		}
	}

	TCFuture<CClaudeCache> fg_FetchClaudeUsage(CStr _SeenWeekly)
	{
		NStorage::TCOptional<CCachedClaudeUsage> Cached;
		{
			auto BlockingActorCheckout = fg_BlockingActor();

			Cached = co_await
				(
					g_Dispatch(BlockingActorCheckout) / []() -> NStorage::TCOptional<CCachedClaudeUsage>
					{
						// A config that is missing, or that Claude Code is rewriting, leaves the usage to get_usage
						try
						{
							NEncoding::CJsonSorted GlobalConfig = NEncoding::CJsonSorted::fs_FromString(NFile::CFile::fs_ReadStringFromFile(fg_ClaudeGlobalConfigPath(), true));

							return fg_CachedClaudeUsage(GlobalConfig, fg_UnixNowMilliseconds(), gc_ClaudeCachedUsageMaxAgeMs);
						}
						catch (NException::CException const &)
						{
							return {};
						}
					}
				)
			;
		}

		CClaudeCache Claude;

		if (Cached)
		{
			Claude = fg_ClaudeFromUsage(Cached->m_Usage);
			Claude.m_FetchedAtMs = Cached->m_FetchedAtMs;
		}
		else
		{
			NEncoding::CJsonSorted Usage = co_await (fg_ClaudeUsageFromCli() % "Asking Claude Code for the usage");
			NEncoding::CJsonSorted const *pAvailable = fg_JsonMember(&Usage, "rate_limits_available");
			NEncoding::CJsonSorted const *pRateLimits = fg_JsonMember(&Usage, "rate_limits");

			// Without plan rate limits, as with an API key, there is nothing to show, which is not a failure
			if (pRateLimits && pRateLimits->f_IsObject())
				Claude = fg_ClaudeFromUsage(*pRateLimits);
			else if (!pAvailable || pAvailable->f_AsBoolean(false))
				co_return DMibErrorInstance(fg_Format("Claude Code answered get_usage without the rate limits: {}", Usage.f_ToString()));

			Claude.m_FetchedAtMs = fg_UnixNowMilliseconds();
		}

		Claude.m_FetchedAt = Claude.m_FetchedAtMs / 1000;
		Claude.m_SeenWeekly = _SeenWeekly;

		co_return Claude;
	}

	TCFuture<NStorage::TCOptional<CCodexCache>> fg_FetchCodexUsage()
	{
		bool bInstalled;
		{
			auto BlockingActorCheckout = fg_BlockingActor();

			bInstalled = co_await
				(
					g_Dispatch(BlockingActorCheckout) / []
					{
						return fg_CodexInstalledBlocking();
					}
				)
			;
		}

		if (!bInstalled)
			co_return {};

		auto FromAppServer = co_await fg_CodexFromAppServer().f_Wrap();

		if (FromAppServer)
			co_return *FromAppServer;

		auto FromRollout = co_await fg_CodexFromRollout().f_Wrap();

		if (FromRollout)
			co_return *FromRollout;

		// Both failed: reported together
		NContainer::TCVector<TCAsyncResult<void>> Failures;

		Failures.f_Insert(fg_Outcome(FromAppServer));
		Failures.f_Insert(fg_Outcome(FromRollout));

		co_await (fg_Move(Failures) | (g_Unwrap % "Codex usage unavailable"));

		co_return DMibErrorInstance("Codex usage unavailable");
	}

	TCAsyncResult<void> fg_Outcome(CAsyncResult const &_Result)
	{
		TCAsyncResult<void> Outcome;

		if (_Result)
			Outcome.f_SetResult();
		else
			Outcome.f_SetException(_Result);

		return Outcome;
	}
}
