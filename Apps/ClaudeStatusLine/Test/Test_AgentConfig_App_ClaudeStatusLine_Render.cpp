// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/Test/Test>

#include "../Source/AgentConfig_App_ClaudeStatusLine_Render.h"
#include "../Source/AgentConfig_App_ClaudeStatusLine_Install.h"
#include "../Source/AgentConfig_App_ClaudeStatusLine_Usage.h"

using namespace NMib;
using namespace NMib::NAgentConfig::NClaudeStatusLine;

namespace
{
	struct CRender_Tests : public NMib::NTest::CTest
	{
		void f_DoTests();
	};

	void CRender_Tests::f_DoTests()
	{
		DMibTestSuite("AutocompactReserve")
		{
			DMibTestCategory("Default")
			{
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {}), ==, 165);
				DMibExpect(fg_AutocompactReserveTenths(1000000.0, {}), ==, 33);
				DMibExpect(fg_AutocompactReserveTenths(0.0, {}), ==, 165);
			};

			DMibTestCategory("Override")
			{
				// The override is the percent of the effective window, the window less 20k for output, at which compaction starts
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {.m_PctOverride = 80.0}), ==, 280);
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {.m_PctOverride = 50.0}), ==, 550);
				DMibExpect(fg_AutocompactReserveTenths(1000000.0, {.m_PctOverride = 80.0}), ==, 216);
				DMibExpect(fg_AutocompactReserveTenths(1000000.0, {.m_PctOverride = 92.5}), ==, 93);
				DMibExpect(fg_AutocompactReserveTenths(0.0, {.m_PctOverride = 70.0}), ==, 370);
			};

			DMibTestCategory("OverrideAfterDefault")
			{
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {.m_PctOverride = 95.0}), ==, 165);
				DMibExpect(fg_AutocompactReserveTenths(1000000.0, {.m_PctOverride = 99.0}), ==, 33);
				DMibExpect(fg_AutocompactReserveTenths(1000000.0, {.m_PctOverride = 150.0}), ==, 33);
			};

			DMibTestCategory("MaxOutputTokens")
			{
				// A maximum output below 20k makes the output reserve, and so the effective window, that size
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {.m_MaxOutputTokens = 4096}), ==, 85);
				DMibExpect((fg_AutocompactReserveTenths(200000.0, CAutocompactSettings{.m_PctOverride = 80.0, .m_MaxOutputTokens = 4096})), ==, 216);
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {.m_MaxOutputTokens = 64000}), ==, 165);
			};
		};

		DMibTestSuite("AutoCompactWindow")
		{
			DMibTestCategory("Reserve")
			{
				// With a 400k window on a 1M context compaction starts at 400k - 20k - 13k = 367k, 633k from the end
				DMibExpect(fg_AutocompactReserveTenths(1000000.0, {.m_AutoCompactWindow = 400000}), ==, 633);
				DMibExpect(fg_AutocompactReserveTenths(200000.0, {.m_AutoCompactWindow = 400000}), ==, 165);
				DMibExpect((fg_AutocompactReserveTenths(1000000.0, CAutocompactSettings{.m_PctOverride = 50.0, .m_AutoCompactWindow = 400000})), ==, 810);
			};

			DMibTestCategory("CanonicalModelName")
			{
				DMibExpect(fg_CanonicalModelName("claude-opus-5-5[1m]"), ==, "claude-opus-5-5");
				DMibExpect(fg_CanonicalModelName("claude-opus-5-5-20261001"), ==, "claude-opus-5-5");
				DMibExpect(fg_CanonicalModelName("us.anthropic.claude-opus-5-5-v1:0"), ==, "claude-opus-5-5");
				DMibExpect(fg_CanonicalModelName("claude-opus-5-5@20261001"), ==, "claude-opus-5-5");
				DMibExpect(fg_CanonicalModelName("Claude-Fable-5-2"), ==, "claude-fable-5-2");
			};

			DMibTestCategory("ParseEnvironment")
			{
				auto fCheck = [](NStr::CStr const &_Case, NStr::CStr const &_Value, NStorage::TCOptional<int64> const &_Expected)
					{
						DMibTestPath(_Case);
						NStorage::TCOptional<int64> Parsed = fg_ParseAutoCompactWindow(_Value);

						DMibExpect(bool(Parsed), ==, bool(_Expected));
						if (Parsed && _Expected)
							DMibExpect(*Parsed, ==, *_Expected);
					}
				;

				fCheck("Plain", "400000", 400000);
				fCheck("Thousands", "400k", 400000);
				fCheck("Millions", "1.5M", 1500000);
				fCheck("Grouped", "400,000", 400000);
				fCheck("BelowMinimum", "50k", 100000);
				fCheck("Zero", "0", {});
				fCheck("NotANumber", "big", {});
			};

			DMibTestCategory("Merge")
			{
				auto fParse = [](NStr::CStr const &_Json)
					{
						return NEncoding::CJsonOrdered::fs_FromString(_Json);
					}
				;

				// Project entries go over the user's, and a top-level window in a later file replaces every earlier entry
				CAutoCompactWindows Layered = fg_MergeAutoCompactWindows
					(
						{
							fParse(R"({"modelSettings": {"claude-opus-5-5": {"autoCompactWindow": 300000}, "claude-fable-5-2": {"autoCompactWindow": 500000}}})")
							, fParse(R"({"modelSettings": {"claude-opus-5-5[1m]": {"autoCompactWindow": 400000}}})")
						}
					)
				;

				DMibExpect(fg_ResolveAutoCompactWindow(Layered, "claude-opus-5-5[1m]"), ==, 400000);
				DMibExpect(fg_ResolveAutoCompactWindow(Layered, "claude-fable-5-2"), ==, 500000);
				DMibExpect(fg_ResolveAutoCompactWindow(Layered, "claude-haiku-5-5"), ==, 0);

				CAutoCompactWindows Replaced = fg_MergeAutoCompactWindows
					(
						{
							fParse(R"({"modelSettings": {"claude-opus-5-5": {"autoCompactWindow": 300000}}})")
							, fParse(R"({"autoCompactWindow": 600000})")
						}
					)
				;

				DMibExpect(fg_ResolveAutoCompactWindow(Replaced, "claude-opus-5-5"), ==, 600000);

				// Within a file the canonical name wins over an alias, and "auto" or a window below the minimum counts as none
				CAutoCompactWindows Aliased = fg_MergeAutoCompactWindows
					(
						{
							fParse
							(
								R"({"modelSettings": {"claude-opus-5-5[1m]": {"autoCompactWindow": 400000}, "claude-opus-5-5": {"autoCompactWindow": 450000}, )"
								R"("claude-fable-5-2": {"autoCompactWindow": "auto"}, "claude-haiku-5-5": {"autoCompactWindow": 5000}}})"
							)
						}
					)
				;

				DMibExpect(fg_ResolveAutoCompactWindow(Aliased, "claude-opus-5-5"), ==, 450000);
				DMibExpect(fg_ResolveAutoCompactWindow(Aliased, "claude-fable-5-2"), ==, 0);
				DMibExpect(Aliased.m_ByModel.f_FindEqual("claude-haiku-5-5") == nullptr, ==, true);
			};

			DMibTestCategory("CacheRoundTrip")
			{
				CStatusCache Cache;
				CAutoCompactWindows &Windows = Cache.m_AutoCompactWindows["/opt/Source/AgentConfig"];

				Windows.m_ByModel["claude-opus-5-5"] = 400000;
				Windows.m_Default = 0;
				Windows.m_CheckedAt = 1800000000;

				CStatusCache Read = CStatusCache::fs_FromJson(Cache.f_ToJson());
				CAutoCompactWindows const *pRead = Read.m_AutoCompactWindows.f_FindEqual("/opt/Source/AgentConfig");

				DMibAssertTrue(pRead != nullptr);
				DMibExpect(fg_ResolveAutoCompactWindow(*pRead, "claude-opus-5-5"), ==, 400000);
				DMibExpect(bool(pRead->m_Default), ==, true);
				DMibExpect(pRead->m_CheckedAt, ==, 1800000000);
			};
		};

		DMibTestSuite("ParseClaudeCodeInteger")
		{
			auto fCheck = [](NStr::CStr const &_Case, NStr::CStr const &_Value, NStorage::TCOptional<int64> const &_Expected)
				{
					DMibTestPath(_Case);
					NStorage::TCOptional<int64> Parsed = fg_ParseClaudeCodeInteger(_Value);

					DMibExpect(bool(Parsed), ==, bool(_Expected));
					if (Parsed && _Expected)
						DMibExpect(*Parsed, ==, *_Expected);
				}
			;

			fCheck("Plain", "4096", 4096);
			fCheck("Trimmed", " 4096 ", 4096);
			fCheck("Comma", "4,096", 4096);
			fCheck("Underscore", "1_000_000", 1000000);
			fCheck("NoBreakSpace", "4\xC2\xA0" "096", 4096);
			fCheck("NarrowNoBreakSpace", "4\xE2\x80\xAF" "096", 4096);
			fCheck("Exponent", "4.096e3", 4096);
			fCheck("ExponentFraction", "4.0961e3", {});
			fCheck("ExponentDecimal", "8.2e2", 820);
			fCheck("ExponentLeadingPoint", ".5e1", 5);
			fCheck("ExponentNegative", "4096000e-3", 4096);
			fCheck("ExponentHuge", "1e300", int64(1) << 53);
			fCheck("ExponentRoundsToInteger", "4.095999999999999999e3", 4096);
			fCheck("MixedSeparators", "1,000_000", 1);
			fCheck("BadGroup", "4,09", 4);
			fCheck("LeadingDigits", "4096tokens", 4096);
			fCheck("Negative", "-4,096", -4096);
			fCheck("TrailingNoBreakSpace", "4,096\xC2\xA0", 4096);
			fCheck("LeadingIdeographicSpace", "\xE3\x80\x80" "4096", 4096);
			// 37 bytes but 25 characters, so within Claude Code's limit of 32, and above the 2^53 the parser stops at
			fCheck("LongUnicodeGrouping", "1\xE2\x80\xAF" "000\xE2\x80\xAF" "000\xE2\x80\xAF" "000\xE2\x80\xAF" "000\xE2\x80\xAF" "000\xE2\x80\xAF" "000", int64(1) << 53);
			fCheck("NoDigits", "many", {});
			fCheck("Empty", "", {});
		};

		DMibTestSuite("NormalizedPath")
		{
			DMibExpect(fg_NormalizedPath("C:\\PortableGit\\cmd\\."), ==, "C:/PortableGit/cmd");
			DMibExpect(fg_NormalizedPath("C:/PortableGit/cmd/../cmd/"), ==, "C:/PortableGit/cmd");
			DMibExpect(fg_NormalizedPath("C:/.."), ==, "C:/");
			DMibExpect(fg_NormalizedPath("D:\\"), ==, "D:/");
			DMibExpect(fg_NormalizedPath("//server/share/./git"), ==, "//server/share/git");
			DMibExpect(fg_NormalizedPath("/usr/local/../bin"), ==, "/usr/bin");
		};

		DMibTestSuite("StatusLineCommand")
		{
			DMibExpect(fg_StatusLineCommand("/opt/Deploy/AgentConfig/ClaudeStatusLine", EStatusLineShell::mc_Bash), ==, "/opt/Deploy/AgentConfig/ClaudeStatusLine --status-line");
			DMibExpect(fg_StatusLineCommand("C:/Deploy/AgentConfig/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell), ==, "C:/Deploy/AgentConfig/ClaudeStatusLine.exe --status-line");
			DMibExpect(fg_StatusLineCommand("C:/Users/Andr\xC3\xA9/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell), ==, "C:/Users/Andr\xC3\xA9/ClaudeStatusLine.exe --status-line");

			DMibTestCategory("Quoted")
			{
				DMibExpect
					(
						fg_StatusLineCommand("C:/Program Files/Tools(Dev)/ClaudeStatusLine.exe", EStatusLineShell::mc_Bash)
						, ==
						, "'C:/Program Files/Tools(Dev)/ClaudeStatusLine.exe' --status-line"
					)
				;
				DMibExpect(fg_StatusLineCommand("C:/Program Files/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell), ==, "& 'C:/Program Files/ClaudeStatusLine.exe' --status-line");
				DMibExpect(fg_StatusLineCommand("C:/Tools/O'Brien/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell), ==, "& 'C:/Tools/O''Brien/ClaudeStatusLine.exe' --status-line");
				DMibExpect
					(
						fg_StatusLineCommand("C:/Tools/Build=Local/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell)
						, ==
						, "& 'C:/Tools/Build=Local/ClaudeStatusLine.exe' --status-line"
					)
				;
				DMibExpect(fg_StatusLineCommand("C:/My\xC2\xA0Tools/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell), ==, "& 'C:/My\xC2\xA0Tools/ClaudeStatusLine.exe' --status-line");
				DMibExpect
					(
						fg_StatusLineCommand("C:/O\xE2\x80\x99" "Brien/ClaudeStatusLine.exe", EStatusLineShell::mc_PowerShell)
						, ==
						, "& 'C:/O\xE2\x80\x99\xE2\x80\x99" "Brien/ClaudeStatusLine.exe' --status-line"
					)
				;
			};
		};

		DMibTestSuite("ScopedLimitApplies")
		{
			CUsageLimit Fable{.m_Name = "Fable"};

			DMibExpectTrue(fg_ScopedLimitApplies("Fable 5.2", Fable));
			DMibExpectTrue(fg_ScopedLimitApplies("fable 5.2", Fable));
			DMibExpectTrue(fg_ScopedLimitApplies("", Fable));
			DMibExpectFalse(fg_ScopedLimitApplies("Opus 5.5", Fable));

			DMibTestCategory("Alias")
			{
				DMibExpectTrue(fg_ScopedLimitApplies("Mythos 5.2", Fable));
				DMibExpectTrue(fg_ScopedLimitApplies("mythos 5.2", Fable));
				DMibExpectFalse(fg_ScopedLimitApplies("Mythos 5.2", CUsageLimit{.m_Name = "Opus"}));
			};

			DMibTestCategory("WithoutName")
			{
				CUsageLimit Unnamed;

				DMibExpectFalse(fg_ScopedLimitApplies("Opus 5.5", Unnamed));
				DMibExpectFalse(fg_ScopedLimitApplies("", Unnamed));
			};
		};

		DMibTestSuite("ClaudeStale")
		{
			int64 Now = 1800000000;
			CStatusLineInput Input;
			Input.m_ModelName = "Fable 5.2";

			auto fRender = [&](int64 _FetchedAt)
				{
					CClaudeCache Claude;
					Claude.m_Scoped = CUsageLimit{.m_Name = "Fable", .m_Percent = 50.0, .m_ResetsAt = Now + 86400};
					Claude.m_AllModels = CUsageLimit{.m_Percent = 30.0, .m_ResetsAt = Now + 86400};
					Claude.m_FetchedAt = _FetchedAt;

					CStatusCache Cache;
					Cache.m_Claude = Claude;

					return fg_RenderStatusLine(Input, Cache, Now, {}).m_Line;
				}
			;

			DMibTestCategory("Fresh")
			{
				NStr::CStr Line = fRender(Now - 600);

				DMibExpect(Line.f_Find("50%"), >=, 0);
				DMibExpect(Line.f_Find("30%"), >=, 0);
				DMibExpect(Line.f_Find("50%~"), <, 0);
				DMibExpect(Line.f_Find("30%~"), <, 0);
			};

			DMibTestCategory("Stale")
			{
				NStr::CStr Line = fRender(Now - 7200);

				DMibExpect(Line.f_Find("50%~"), >=, 0);
				DMibExpect(Line.f_Find("30%~"), >=, 0);
			};

			DMibTestCategory("DocumentBehindCache")
			{
				// The document's limit is what the session's responses last said, which can be far behind the usage answer
				Input.m_bWeeklyPresent = true;
				Input.m_WeeklyPercent = 1.0;

				NStr::CStr Line = fRender(Now - 600);

				DMibExpect(Line.f_Find("30%"), >=, 0);
				DMibExpect(Line.f_Find(":1%"), <, 0);
			};

			DMibTestCategory("DocumentWithoutCache")
			{
				Input.m_bWeeklyPresent = true;
				Input.m_WeeklyPercent = 7.0;

				CStatusCache Cache;
				Cache.m_Claude = CClaudeCache{.m_Scoped = CUsageLimit{.m_Name = "Fable", .m_Percent = 50.0, .m_ResetsAt = Now + 86400}, .m_FetchedAt = Now - 7200};

				NStr::CStr Line = fg_RenderStatusLine(Input, Cache, Now, {}).m_Line;

				DMibExpect(Line.f_Find("50%~"), >=, 0);
				DMibExpect(Line.f_Find("7%"), >=, 0);
				DMibExpect(Line.f_Find("7%~"), <, 0);
			};

			DMibTestCategory("LastErrorRoundTrip")
			{
				CStatusCache Cache;
				Cache.m_Claude = CClaudeCache{.m_LastError = "claude exited with 1 before answering", .m_ClaimID = "5JtmDkjNATBMeH6bX"};

				CStatusCache Read = CStatusCache::fs_FromJson(Cache.f_ToJson());

				DMibAssertTrue(bool(Read.m_Claude));
				DMibExpect(Read.m_Claude->m_LastError, ==, "claude exited with 1 before answering");
				DMibExpect(Read.m_Claude->m_ClaimID, ==, "5JtmDkjNATBMeH6bX");
			};
		};

		DMibTestSuite("ScopedLabel")
		{
			int64 Now = 1800000000;

			auto fRender = [&](NStr::CStr const &_ModelName)
				{
					CStatusLineInput Input;
					Input.m_ModelName = _ModelName;

					CClaudeCache Claude;
					Claude.m_Scoped = CUsageLimit{.m_Name = "Fable", .m_Percent = 50.0, .m_ResetsAt = Now + 86400};
					Claude.m_AllModels = CUsageLimit{.m_Percent = 30.0, .m_ResetsAt = Now + 86400};
					Claude.m_FetchedAt = Now;

					CStatusCache Cache;
					Cache.m_Claude = Claude;

					return fg_RenderStatusLine(Input, Cache, Now, {}).m_Line;
				}
			;

			NStr::CStr const InUse = "\x1b[38;5;75m";

			DMibTestCategory("Scoped")
			{
				NStr::CStr Line = fRender("Fable 5.2");

				DMibExpect(Line.f_Find(InUse + "F"), >=, 0);
				DMibExpect(Line.f_Find("O:"), >=, 0);
			};

			DMibTestCategory("Alias")
			{
				NStr::CStr Line = fRender("Mythos 5.2");

				DMibExpect(Line.f_Find(InUse + "M"), >=, 0);
				DMibExpect(Line.f_Find(InUse + "F"), <, 0);
				DMibExpect(Line.f_Find("O:"), >=, 0);
			};

			DMibTestCategory("Other")
			{
				NStr::CStr Line = fRender("Opus 5.5");

				DMibExpect(Line.f_Find("F:"), >=, 0);
				DMibExpect(Line.f_Find(InUse + "O"), >=, 0);
			};
		};

		DMibTestSuite("CacheErrorText")
		{
			// "å" is two bytes, so a cut at 4 bytes in "abcåd" falls inside it
			NStr::CStr Text = "abc\xC3\xA5" "d";

			DMibExpect(fg_CacheErrorText(Text, 4), ==, "abc...");
			DMibExpect(fg_CacheErrorText(Text, 5), ==, "abc\xC3\xA5...");
			DMibExpect(fg_CacheErrorText(Text, 100), ==, Text);
			DMibExpect(fg_CacheErrorText("ab\xFF" "c", 100), ==, "ab\xEF\xBF\xBD" "c");
		};

		DMibTestSuite("ClaudeUsage")
		{
			DMibTestCategory("Limits")
			{
				CClaudeCache Claude = fg_ClaudeFromUsage
					(
						NEncoding::CJsonSorted::fs_FromString
						(
							R"({
								"seven_day": {"utilization": 99, "resets_at": "2026-12-10T01:00:00+00:00"}
								, "limits":
								[
									{"kind": "session", "percent": 80, "resets_at": "2026-12-03T15:00:00+00:00"}
									, {"kind": "weekly_all", "percent": 12, "resets_at": "2026-12-10T01:00:00.277316+00:00", "scope": null}
									, {"kind": "weekly_scoped", "percent": 34, "resets_at": "2026-12-10T01:00:00+00:00", "scope": {"model": {"display_name": "Fable"}}}
								]
							})"
						)
					)
				;

				DMibAssertTrue(bool(Claude.m_AllModels));
				DMibAssertTrue(bool(Claude.m_Scoped));
				DMibExpect(Claude.m_AllModels->m_Percent, ==, 12.0);
				DMibExpect(Claude.m_AllModels->m_ResetsAt, ==, 1796864400);
				DMibExpect(Claude.m_Scoped->m_Name, ==, "Fable");
				DMibExpect(Claude.m_Scoped->m_Percent, ==, 34.0);
				DMibExpectFalse(bool(Claude.m_Spend));
			};

			DMibTestCategory("WithoutLimitRows")
			{
				// get_usage leaves the rows out when it answers from what it had cached
				CClaudeCache Claude = fg_ClaudeFromUsage
					(
						NEncoding::CJsonSorted::fs_FromString
						(
							R"({
								"seven_day": {"utilization": 12, "resets_at": "2026-12-10T01:00:00+00:00"}
								, "model_scoped": [{"display_name": "Fable", "utilization": 34, "resets_at": "2026-12-10T01:00:00+00:00"}]
							})"
						)
					)
				;

				DMibAssertTrue(bool(Claude.m_AllModels));
				DMibAssertTrue(bool(Claude.m_Scoped));
				DMibExpect(Claude.m_AllModels->m_Percent, ==, 12.0);
				DMibExpect(Claude.m_Scoped->m_Name, ==, "Fable");
				DMibExpect(Claude.m_Scoped->m_Percent, ==, 34.0);
				DMibExpect(Claude.m_Scoped->m_ResetsAt, ==, 1796864400);
			};

			DMibTestCategory("Spend")
			{
				CClaudeCache Claude = fg_ClaudeFromUsage
					(
						NEncoding::CJsonSorted::fs_FromString
						(
							R"({
								"spend": {"enabled": true, "used": {"amount_minor": 1234, "currency": "EUR", "exponent": 2}, "limit": {"amount_minor": 5000}}
								, "extra_usage": {"is_enabled": true, "used_credits": 1, "monthly_limit": 2}
							})"
						)
					)
				;

				DMibAssertTrue(bool(Claude.m_Spend));
				DMibExpect(Claude.m_Spend->m_Currency, ==, "EUR");
				DMibExpect(Claude.m_Spend->m_UsedMinor, ==, 1234);
				DMibAssertTrue(bool(Claude.m_Spend->m_LimitMinor));
				DMibExpect(*Claude.m_Spend->m_LimitMinor, ==, 5000);
			};

			DMibTestCategory("ExtraUsage")
			{
				CClaudeCache Claude = fg_ClaudeFromUsage
					(
						NEncoding::CJsonSorted::fs_FromString
						(
							R"({"extra_usage": {"is_enabled": true, "used_credits": 250.5, "monthly_limit": 1000, "currency": "USD", "decimal_places": 2}})"
						)
					)
				;

				DMibAssertTrue(bool(Claude.m_Spend));
				DMibExpect(Claude.m_Spend->m_UsedMinor, ==, 250);
				DMibAssertTrue(bool(Claude.m_Spend->m_LimitMinor));
				DMibExpect(*Claude.m_Spend->m_LimitMinor, ==, 1000);
			};
		};

		DMibTestSuite("CachedClaudeUsage")
		{
			int64 NowMs = 1800000000000;

			auto fConfig = [&](NStr::CStr const &_Account, NStr::CStr const &_CachedAccount, int64 _FetchedAtMs)
				{
					NEncoding::CJsonSorted Config = NEncoding::CJsonSorted::fs_FromString(R"({"cachedUsageUtilization": {"utilization": {"limits": []}}})");

					Config["oauthAccount"]["accountUuid"] = _Account;
					Config["cachedUsageUtilization"]["accountUuid"] = _CachedAccount;
					Config["cachedUsageUtilization"]["fetchedAtMs"] = _FetchedAtMs;

					return Config;
				}
			;

			DMibTestCategory("Fresh")
			{
				auto Cached = fg_CachedClaudeUsage(fConfig("A", "A", NowMs - 59999), NowMs, 60000);

				DMibAssertTrue(bool(Cached));
				DMibExpect(Cached->m_FetchedAtMs, ==, NowMs - 59999);
				DMibExpectTrue(bool(Cached->m_Usage.f_GetMember("limits")));
			};

			DMibTestCategory("Old")
			{
				DMibExpectFalse(bool(fg_CachedClaudeUsage(fConfig("A", "A", NowMs - 60000), NowMs, 60000)));
			};

			DMibTestCategory("FromTheFuture")
			{
				DMibExpectFalse(bool(fg_CachedClaudeUsage(fConfig("A", "A", NowMs + 1000), NowMs, 60000)));
			};

			DMibTestCategory("OtherAccount")
			{
				DMibExpectFalse(bool(fg_CachedClaudeUsage(fConfig("A", "B", NowMs - 1000), NowMs, 60000)));
				DMibExpectFalse(bool(fg_CachedClaudeUsage(fConfig("", "", NowMs - 1000), NowMs, 60000)));
			};

			DMibTestCategory("Missing")
			{
				DMibExpectFalse(bool(fg_CachedClaudeUsage(NEncoding::CJsonSorted::fs_FromString(R"({"oauthAccount": {"accountUuid": "A"}})"), NowMs, 60000)));
			};
		};

		DMibTestSuite("RefreshFailed")
		{
			int64 Now = 1800000000;
			NStr::CStr const Marker = "\x1b[1;31m!\x1b[0m";

			auto fRender = [&](CStatusCache const &_Cache)
				{
					CStatusLineInput Input;
					Input.m_ModelName = "Opus 5.5";

					return fg_RenderStatusLine(Input, _Cache, Now, {}).m_Line;
				}
			;

			DMibTestCategory("ClaudeWithUsage")
			{
				CStatusCache Cache;
				Cache.m_Claude = CClaudeCache{.m_AllModels = CUsageLimit{.m_Percent = 30.0, .m_ResetsAt = Now + 86400}, .m_FetchedAt = Now - 120};

				DMibExpect(fRender(Cache).f_Find(Marker), <, 0);

				Cache.m_Claude->m_LastError = "claude exited with 1 before answering";
				NStr::CStr Line = fRender(Cache);

				DMibExpect(Line.f_Find("30%"), >=, 0);
				DMibExpect(Line.f_Find(Marker), >, Line.f_Find("30%"));
			};

			DMibTestCategory("ClaudeWithoutUsage")
			{
				CStatusCache Cache;
				Cache.m_Claude = CClaudeCache{.m_LastError = "Launching claude failed"};

				DMibExpect(fRender(Cache).f_Find("  " + Marker), >=, 0);
			};

			DMibTestCategory("CodexWithUsage")
			{
				CStatusCache Cache;
				Cache.m_Codex = CCodexCache{.m_Percent = 20.0, .m_ResetsAt = Now + 86400, .m_WindowSeconds = 604800, .m_FetchedAt = Now, .m_SnapshotAt = Now};

				DMibExpect(fRender(Cache).f_Find(Marker), <, 0);

				Cache.m_Codex->m_LastError = "Codex usage unavailable";
				NStr::CStr Line = fRender(Cache);

				DMibExpect(Line.f_Find(Marker), >, Line.f_Find("Cx:20%"));
			};

			DMibTestCategory("CodexWithoutUsage")
			{
				CStatusCache Cache;
				Cache.m_Codex = CCodexCache{.m_LastError = "Codex usage unavailable", .m_AttemptedAt = Now};

				DMibExpect(fRender(Cache).f_Find("Cx:\x1b[0m" + Marker), >=, 0);
			};

			DMibTestCategory("CodexLastErrorRoundTrip")
			{
				CStatusCache Cache;
				Cache.m_Codex = CCodexCache{.m_LastError = "Codex usage unavailable"};

				CStatusCache Read = CStatusCache::fs_FromJson(Cache.f_ToJson());

				DMibAssertTrue(bool(Read.m_Codex));
				DMibExpect(Read.m_Codex->m_LastError, ==, "Codex usage unavailable");
			};
		};

		DMibTestSuite("ApplyClaudeRefresh")
		{
			auto fClaimed = [](NStr::CStr const &_ClaimID, int64 _FetchedAt)
				{
					CStatusCache Cache;
					Cache.m_Claude = CClaudeCache{.m_ClaimID = _ClaimID, .m_FetchedAt = _FetchedAt, .m_AttemptedAt = 200};
					return Cache;
				}
			;

			DMibTestCategory("OwnSuccess")
			{
				CStatusCache Cache = fClaimed("A", 100);
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 210}, "", "A", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 210);
				DMibExpect(Cache.m_Claude->m_ClaimID, ==, "");
			};

			DMibTestCategory("OwnFailure")
			{
				CStatusCache Cache = fClaimed("A", 100);
				fg_ApplyClaudeRefresh(Cache, {}, "Failed", "A", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 100);
				DMibExpect(Cache.m_Claude->m_LastError, ==, "Failed");
			};

			DMibTestCategory("SupersededFailure")
			{
				CStatusCache Cache = fClaimed("B", 100);
				fg_ApplyClaudeRefresh(Cache, {}, "Failed", "A", 0);

				DMibExpect(Cache.m_Claude->m_LastError, ==, "");
			};

			DMibTestCategory("OlderSuccessKeepsNewerClaim")
			{
				CStatusCache Cache = fClaimed("B", 100);
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 150}, "", "A", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 150);
				DMibExpect(Cache.m_Claude->m_ClaimID, ==, "B");
				DMibExpect(Cache.m_Claude->m_AttemptedAt, ==, 200);

				fg_ApplyClaudeRefresh(Cache, {}, "Failed", "B", 0);
				DMibExpect(Cache.m_Claude->m_LastError, ==, "Failed");
			};

			DMibTestCategory("OlderSuccessKeepsNewerError")
			{
				CStatusCache Cache = fClaimed("B", 100);
				Cache.m_Claude->m_LastError = "Failed";
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 150}, "", "A", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 150);
				DMibExpect(Cache.m_Claude->m_LastError, ==, "Failed");
			};

			DMibTestCategory("OwnSuccessAfterNewerUsage")
			{
				CStatusCache Cache = fClaimed("B", 300);
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 250}, "", "B", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 300);
				DMibExpect(Cache.m_Claude->m_ClaimID, ==, "");
			};

			DMibTestCategory("SameSecondKeepsLaterFetch")
			{
				CStatusCache Cache = fClaimed("B", 300);
				Cache.m_Claude->m_FetchedAtMs = 300500;
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 300, .m_FetchedAtMs = 300200}, "", "A", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAtMs, ==, 300500);
			};

			DMibTestCategory("ClockMovedBack")
			{
				// Nothing saved since the claim, so an earlier fetch time is the clock, not another refresh
				CStatusCache Cache = fClaimed("A", 300);
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 250}, "", "A", 300000);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 250);
			};

			DMibTestCategory("OlderSuccessAfterNewerUsage")
			{
				CStatusCache Cache = fClaimed("", 300);
				fg_ApplyClaudeRefresh(Cache, CClaudeCache{.m_FetchedAt = 250}, "", "A", 0);

				DMibExpect(Cache.m_Claude->m_FetchedAt, ==, 300);
			};
		};
	}
}

DMibTestRegister(CRender_Tests, AgentConfig::ClaudeStatusLine);
