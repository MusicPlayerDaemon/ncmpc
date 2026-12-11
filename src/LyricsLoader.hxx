// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#include "plugin.hxx"

class LyricsLoader {
	const PluginList plugins;

public:
	LyricsLoader() noexcept;

	PluginCycle *Load(EventLoop &event_loop,
			  const char *artist, const char *title,
			  PluginResponseHandler &handler) noexcept;
};
