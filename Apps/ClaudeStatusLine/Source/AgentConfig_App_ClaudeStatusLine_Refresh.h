// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>
#include <Mib/Concurrency/ConcurrencyManager>

#include "AgentConfig_App_ClaudeStatusLine_Cache.h"

namespace NMib::NAgentConfig::NClaudeStatusLine
{
	// The Claude weekly limits and spend cap, from the usage Claude Code cached in its .claude.json when
	// that is under a minute old, and otherwise from a get_usage control request to a headless claude,
	// which fetches it with Claude Code's own sign-in. This never reads Claude Code's credentials.
	// Fails with the reason when claude cannot be started or does not answer with the usage
	NConcurrency::TCFuture<CClaudeCache> fg_FetchClaudeUsage(NStr::CStr _SeenWeekly);

	// The Codex weekly limit: `codex app-server` -> account/rateLimits/read, the same live call
	// Codex's own /status makes; it starts no session and burns no quota. Falls back to the last
	// snapshot in the newest session rollout, and fails with both reasons when that is missing too.
	// None when codex is not set up here: no executable and no session rollouts
	NConcurrency::TCFuture<NStorage::TCOptional<CCodexCache>> fg_FetchCodexUsage();

	// The success or failure of a result without its value, for reporting several at once
	NConcurrency::TCAsyncResult<void> fg_Outcome(NConcurrency::CAsyncResult const &_Result);
}
