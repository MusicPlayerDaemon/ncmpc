// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "ListWindow.hxx"
#include "ListRenderer.hxx"
#include "ListText.hxx"
#include "Bell.hxx"
#include "config.h"
#include "Match.hxx"
#include "Options.hxx"
#include "Command.hxx"
#include "RowPaint.hxx"

void
ListWindow::Paint(Window window, const ListRenderer &renderer) const noexcept
{
	bool cursor_visible = IsCursorVisible() &&
		(!ui_options.hardware_cursor || HasRangeSelection());
	ListWindowRange range;

	if (cursor_visible)
		range = GetRange();

	for (unsigned i = 0; i < GetHeight(); i++) {
		window.MoveCursor({0u, i});

		const unsigned j = GetOrigin() + i;
		if (j >= GetLength()) {
			window.ClearToBottom();
			break;
		}

		bool is_selected = cursor_visible &&
			range.Contains(j);

		renderer.PaintListItem(window, j, i, width, is_selected);
	}

	EndRowStyle(window);

	if (ui_options.hardware_cursor) {
		if (IsCursorVisible() && IsVisible(GetCursorIndex())) {
			curs_set(1);
			window.MoveCursor({0u, GetCursorIndex() - GetOrigin()});
		} else
			curs_set(0);
	}
}

[[gnu::pure]]
static bool
MatchListItemText(const MatchExpression &m, const ListText &text, unsigned i) noexcept
{
	char buffer[1024];
	return m(text.GetListItemText(buffer, i));
}

[[gnu::pure]]
static bool
MatchSecondListItemText(const MatchExpression &m, const ListText &text, unsigned i) noexcept
{
	char buffer[1024];
	return m(text.GetSecondListItemText(buffer, i));
}

[[gnu::pure]]
static bool
MatchListItem(const MatchExpression &m, const ListText &text, unsigned i) noexcept
{
	return MatchListItemText(m, text, i) ||
		MatchSecondListItemText(m, text, i);
}

bool
ListWindow::Find(const ListText &text,
		 std::string_view str) noexcept
{
	unsigned i = GetCursorIndex() + 1;

	if (GetLength() == 0)
		return false;

	MatchExpression m;
	if (!m.Compile(str, false))
		return false;

	const bool wrap = ui_options.find_wrap;

	do {
		while (i < GetLength()) {
			if (MatchListItem(m, text, i)) {
				MoveCursor(i);
				HighlightCursor();
				return true;
			}
			if (wrap && i == GetCursorIndex())
				return false;
			i++;
		}
		if (wrap) {
			i=0; /* first item */
			if (ui_options.bell_on_wrap) {
				Bell();
			}
		}
	} while (wrap);

	return false;
}

bool
ListWindow::ReverseFind(const ListText &text,
			std::string_view str) noexcept
{
	int i = GetCursorIndex() - 1;

	if (GetLength() == 0)
		return false;

	MatchExpression m;
	if (!m.Compile(str, false))
		return false;

	const bool wrap = ui_options.find_wrap;

	do {
		while (i >= 0) {
			if (MatchListItem(m, text, i)) {
				MoveCursor(i);
				HighlightCursor();
				return true;
			}
			if (wrap && i == (int)GetCursorIndex())
				return false;
			i--;
		}
		if (wrap) {
			i = GetLength() - 1; /* last item */
			if (ui_options.bell_on_wrap) {
				Bell();
			}
		}
	} while (wrap);

	return false;
}

bool
ListWindow::Jump(const ListText &text, std::string_view str) noexcept
{
	MatchExpression m;
	if (!m.Compile(str, ui_options.jump_prefix_only))
		return false;

	for (unsigned i = 0; i < GetLength(); i++) {
		if (MatchListItem(m, text, i)) {
			MoveCursor(i);
			HighlightCursor();
			return true;
		}
	}

	return false;
}

/* perform basic list window commands (movement) */
bool
ListWindow::HandleCommand(Command cmd) noexcept
{
	switch (cmd) {
	case Command::LIST_PREVIOUS:
		MoveCursorPrevious();
		break;
	case Command::LIST_NEXT:
		MoveCursorNext();
		break;
	case Command::LIST_TOP:
		MoveCursorTop();
		break;
	case Command::LIST_MIDDLE:
		MoveCursorMiddle();
		break;
	case Command::LIST_BOTTOM:
		MoveCursorBottom();
		break;
	case Command::LIST_FIRST:
		MoveCursorFirst();
		break;
	case Command::LIST_LAST:
		MoveCursorLast();
		break;
	case Command::LIST_NEXT_PAGE:
		MoveCursorNextPage();
		break;
	case Command::LIST_PREVIOUS_PAGE:
		MoveCursorPreviousPage();
		break;
	case Command::LIST_RANGE_SELECT:
		if (HasRangeSelection()) {
			DisableRangeSelection();
		} else {
			EnableRangeSelection();
		}
		break;
	case Command::LIST_SCROLL_UP_LINE:
		ScrollUp(1);
		break;
	case Command::LIST_SCROLL_DOWN_LINE:
		ScrollDown(1);
		break;
	case Command::LIST_SCROLL_UP_HALF:
		ScrollUp((GetHeight() - 1) / 2);
		break;
	case Command::LIST_SCROLL_DOWN_HALF:
		ScrollDown((GetHeight() - 1) / 2);
		break;
	default:
		return false;
	}

	return true;
}

bool
ListWindow::HandleScrollCommand(Command cmd) noexcept
{
	switch (cmd) {
	case Command::LIST_SCROLL_UP_LINE:
	case Command::LIST_PREVIOUS:
		ScrollUp(1);
		break;

	case Command::LIST_SCROLL_DOWN_LINE:
	case Command::LIST_NEXT:
		ScrollDown(1);
		break;

	case Command::LIST_FIRST:
		SetOrigin(0);
		break;

	case Command::LIST_LAST:
		ScrollToBottom();
		break;

	case Command::LIST_NEXT_PAGE:
		ScrollNextPage();
		break;

	case Command::LIST_PREVIOUS_PAGE:
		ScrollPreviousPage();
		break;

	case Command::LIST_SCROLL_UP_HALF:
		ScrollPreviousHalfPage();
		break;

	case Command::LIST_SCROLL_DOWN_HALF:
		ScrollNextHalfPage();
		break;

	default:
		return false;
	}

	return true;
}

#ifdef HAVE_GETMOUSE
bool
ListWindow::HandleMouse(mmask_t bstate, int y) noexcept
{
#if defined(BUTTON4_PRESSED) && defined(BUTTON5_PRESSED)
	if (bstate & BUTTON4_PRESSED) {
		/* mouse wheel up */
		ScrollUp(4);
		return true;
	}

	if (bstate & BUTTON5_PRESSED) {
		/* mouse wheel down */
		ScrollDown(4);
		return true;
	}
#endif

	/* if the event occurred above the list window move up */
	if (y < 0) {
		if (bstate & BUTTON3_CLICKED)
			MoveCursorFirst();
		else
			MoveCursorPreviousPage();
		return true;
	}

	/* if the event occurred below the list window move down */
	if (GetOrigin() + unsigned(y) >= GetLength()) {
		if (bstate & BUTTON3_CLICKED)
			MoveCursorLast();
		else
			MoveCursorNextPage();
		return true;
	}

	return false;
}
#endif
