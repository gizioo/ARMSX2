// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+

#include "GS/Renderers/Common/GSShaderChainSupport.h"

#ifdef ARMSX2_HAS_LIBRASHADER


std::vector<GSShaderChainParam> GSEnumerateShaderChainParams(const std::string& preset_path)
{
	std::vector<GSShaderChainParam> out;
	if (preset_path.empty())
		return out;

	libra_shader_preset_t preset = nullptr;
	if (libra_error_t err = libra_preset_create(preset_path.c_str(), &preset))
	{
		libra_error_free(&err);
		return out;
	}

	libra_preset_param_list_t params = {};
	if (libra_error_t err = libra_preset_get_runtime_params(&preset, &params))
	{
		libra_error_free(&err);
		libra_preset_free(&preset);
		return out;
	}

	out.reserve(static_cast<size_t>(params.length));
	for (uint64_t i = 0; i < params.length; i++)
	{
		const libra_preset_param_t& p = params.parameters[i];
		out.push_back({p.name ? p.name : "", p.description ? p.description : "",
			p.initial, p.minimum, p.maximum, p.step});
	}

	// free_runtime_params takes the list by value, and get_runtime_params does not consume
	// the preset -- unlike filter_chain_create.
	libra_preset_free_runtime_params(params);
	libra_preset_free(&preset);
	return out;
}

#endif
