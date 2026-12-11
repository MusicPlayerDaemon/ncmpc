// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#include "Completion.hxx"

struct Window;

/**
 * Remembers which page of a completion list was displayed.
 */
struct CompletionListState {
	Completion::Range range;
	std::size_t length = 0;

	/** where the next page starts */
	std::size_t next;
};

void
screen_display_completion_list(Window window,
			       std::string_view prefix,
			       Completion::Range range,
			       CompletionListState &state) noexcept;
