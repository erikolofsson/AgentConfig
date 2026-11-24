// Copyright © Erik Olofsson
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>
#include <Mib/Encoding/Json>
#include <Mib/Storage/Optional>

namespace NMib::NAgentConfig::NClaudeStatusLine
{
	// The autoCompactWindow settings that apply in one project directory, merged across its settings files the way Claude
	// Code merges them. A window of 0 is "auto", the window Claude Code tunes for the model, which the line cannot know
	struct CAutoCompactWindows
	{
		NContainer::TCMap<NStr::CStr, int64> m_ByModel; // By canonical model name
		NStorage::TCOptional<int64> m_Default;
		int64 m_CheckedAt = 0;                          // When the settings files were last read
		int64 m_AttemptedAt = 0;                        // When a refresh was last started for the directory, so it is not started on every render
	};

	NStr::CStr fg_CanonicalModelName(NStr::CStr const &_Model);
	NStorage::TCOptional<int64> fg_ParseAutoCompactWindow(NStr::CStr const &_Value);
	CAutoCompactWindows fg_MergeAutoCompactWindows(NContainer::TCVector<NEncoding::CJsonOrdered> const &_Settings);
	int64 fg_ResolveAutoCompactWindow(CAutoCompactWindows const &_Windows, NStr::CStr const &_ModelID);
	CAutoCompactWindows fg_ReadAutoCompactWindows(NStr::CStr const &_ProjectDirectory);
}
