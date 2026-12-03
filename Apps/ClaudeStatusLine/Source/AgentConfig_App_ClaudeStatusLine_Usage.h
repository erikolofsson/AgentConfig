// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>
#include <Mib/Encoding/Json>
#include <Mib/Storage/Optional>

#include "AgentConfig_App_ClaudeStatusLine_Cache.h"

namespace NMib::NAgentConfig::NClaudeStatusLine
{
	// The usage answer Claude Code cached in its global config from its last fetch
	struct CCachedClaudeUsage
	{
		NEncoding::CJsonSorted m_Usage;
		int64 m_FetchedAtMs = 0;
	};

	NStr::CStr fg_ClaudeGlobalConfigPath();
	NStorage::TCOptional<CCachedClaudeUsage> fg_CachedClaudeUsage(NEncoding::CJsonSorted const &_GlobalConfig, int64 _NowMs, int64 _MaxAgeMs);
	CClaudeCache fg_ClaudeFromUsage(NEncoding::CJsonSorted const &_Usage);
}
