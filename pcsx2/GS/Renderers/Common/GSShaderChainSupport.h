// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+

#pragma once

/// Shared librashader plumbing for the GS backends that host a filter chain. Plain C++ on
/// purpose, so the .mm and the .cpp backends can all reach it.
#ifdef ARMSX2_HAS_LIBRASHADER

#include "librashader.h"

#include <string>
#include <vector>

/// One `#pragma parameter` a preset declares. Author-supplied and unsanitised: [step] is
/// routinely 0, and [minimum] can equal [maximum] (those are captions, not controls).
struct GSShaderChainParam
{
	std::string name;
	std::string description;
	float initial;
	float minimum;
	float maximum;
	float step;
};

/// Every `#pragma parameter` [preset_path] declares, in declaration order -- which is
/// load-bearing, since captions introduce the run below them. Blocking disk work, no device.
std::vector<GSShaderChainParam> GSEnumerateShaderChainParams(const std::string& preset_path);

#endif
