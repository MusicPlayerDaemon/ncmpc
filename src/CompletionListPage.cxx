// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "CompletionListPage.hxx"
#include "screen.hxx"
#include "Styles.hxx"
#include "ui/Window.hxx"

#include <cassert>

using std::string_view_literals::operator""sv;

/**
 * Returns the string to be displayed for this item, or a nulled
 * std::string_view if it is in a deeper directory level.
 */
[[gnu::pure]]
static std::string_view
GetDisplayName(std::string_view prefix, std::string_view s) noexcept
{
	assert(s.size() >= prefix.size());

	if (s.size() == prefix.size())
		/* if the prefix equals this item, use this special
		   string which means "current directory" */
		return "."sv;

	/* strip the prefix */
	s = s.substr(prefix.size());

	if (const auto slash = s.find('/');
	    slash != s.npos && slash + 1 < s.size())
		/* this item is from a deeper directory level: skip
		   it */
		return {};

	return s;
}

CompletionListPage::CompletionListPage(ScreenManager &_screen) noexcept
	:Page(_screen), screen(_screen) {}

void
CompletionListPage::UpdateNext() noexcept
{
	const unsigned height = GetLastSize().height;

	next = first;
	for (unsigned n = 0; n < height && next != range.end(); ++next)
		if (GetDisplayName(prefix, *next).data() != nullptr)
			++n;

	if (next == range.end())
		next = range.begin();
}

void
CompletionListPage::Show(std::string_view value,
			 Completion::Range _range) noexcept
{
	const std::size_t _length = std::distance(_range.begin(), _range.end());
	if (_length == length && _range == range) {
		first = next;
	} else {
		range = _range;
		length = _length;
		first = range.begin();

		/* strip only directories and not truncate
		   filenames */
		const auto slash = value.rfind('/');
		prefix = slash != value.npos ? value.substr(0, slash + 1) : ""sv;
	}

	if (screen.IsOverlay(*this))
		SchedulePaint();
	else
		screen.SetOverlay(*this);

	UpdateNext();
}

void
CompletionListPage::Hide() noexcept
{
	length = 0;

	if (screen.IsOverlay(*this))
		screen.CancelOverlay();
}

void
CompletionListPage::Paint(const Window window) const noexcept
{
	const unsigned height = window.GetHeight();

	SelectStyle(window, Style::LIST);

	unsigned y = 0;
	for (auto i = first; y < height && i != range.end(); ++i) {
		const auto s = GetDisplayName(prefix, *i);
		if (s.data() == nullptr)
			continue;

		window.MoveCursor({0u, y++});
		window.String(s);
		window.ClearToEol();
	}

	if (y < height) {
		window.MoveCursor({0u, y});
		window.ClearToBottom();
	}
}
