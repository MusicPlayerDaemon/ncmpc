// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "screen_utils.hxx"
#include "Styles.hxx"
#include "ui/Window.hxx"

#include <cassert>

using std::string_view_literals::operator""sv;

void
screen_display_completion_list(const Window window,
			       std::string_view prefix,
			       Completion::Range range,
			       CompletionListState &state) noexcept
{
	const unsigned height = window.GetHeight();

	if (!prefix.ends_with('/')) {
		/* the current prefix is not a directory; backtrack to
		   the last slash because we want to strip only
		   directories and not truncate filenames */

		if (const auto slash = prefix.rfind('/'); slash != prefix.npos) {
			prefix = prefix.substr(0, slash + 1);
		} else {
			prefix = {};
		}
	}

	size_t length = std::distance(range.begin(), range.end());
	const bool next_page = length == state.length && range == state.range;
	if (!next_page) {
		state.range = range;
		state.length = length;
	}

	SelectStyle(window, Style::LIST);

	auto i = std::next(range.begin(), next_page ? state.next : 0);
	for (unsigned y = 0; y < height; ++i) {
		window.MoveCursor({0u, y});
		if (i == range.end())
			break;

		std::string_view s = *i;
		assert(s.size() >= prefix.size());

		if (s.size() > prefix.size())
			/* strip the prefix */
			s = s.substr(prefix.size());
		else
			/* if the prefix equals this item, use this
                           special string which means "current
                           directory" */
			s = "."sv;

		if (const auto slash = s.find('/');
		    slash != s.npos && slash + 1 < s.size())
			/* this item is from a deeper directory level:
			   skip it */
			continue;

		window.String(s);
		window.ClearToEol();
		++y;
	}

	state.next = i == range.end() ? 0 : std::distance(range.begin(), i);

	window.ClearToBottom();

	window.Refresh();
}
