// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "TextInputDialog.hxx"
#include "ui/Bell.hxx"
#include "ui/Keys.hxx"
#include "ui/Options.hxx"
#include "ui/Window.hxx"
#include "util/LocaleString.hxx"
#include "util/LocaleWord.hxx"
#include "Completion.hxx"
#include "Styles.hxx"

#ifndef _WIN32
#include "WaitUserInput.hxx"
#endif

#include <cassert>
#include <cwchar>
#include <utility> // for std::exchange()

#include <string.h>

using std::string_view_literals::operator""sv;

/** max items stored in the history list */
static constexpr std::size_t wrln_max_history_length = 32;

TextInputDialog::TextInputDialog(ModalDock &_dock,
				 std::string_view _prompt,
				 std::string &&_value,
				 TextInputDialogOptions _options) noexcept
	:ModalDialog(_dock), prompt(_prompt),
	 value(std::move(_value)),
	 history(_options.history), completion(_options.completion),
	 masked(_options.masked), fragile(_options.fragile)
{
	Show();
	MoveCursorToEnd();

	if (history) {
		/* append the a new line to our history list */
		history->emplace_back();
		/* hlist points to the current item in the history list */
		hcurrent = hlist = std::prev(history->end());
	}
}

TextInputDialog::~TextInputDialog() noexcept
{
	Hide();
}

inline void
TextInputDialog::CommitHistory() noexcept
{
	if (history == nullptr)
		return;

	if (!value.empty()) {
		/* update the current history entry */
		*hcurrent = value;
	} else {
		/* the line was empty - remove the current history entry */
		history->erase(hcurrent);
	}

	auto history_length = history->size();
	while (history_length > wrln_max_history_length) {
		history->pop_front();
		--history_length;
	}
}

inline void
TextInputDialog::SetReady() noexcept
{
	assert(!ready);
	ready = true;

	if (continuation)
		continuation.resume();
}

/** converts a byte position to a screen column */
[[gnu::pure]]
static unsigned
byte_to_screen(const char *data, size_t x) noexcept
{
#if defined(HAVE_CURSES_ENHANCED) || defined(ENABLE_MULTIBYTE)
	assert(x <= strlen(data));

	return StringWidthMB({data, x});
#else
	(void)data;

	return (unsigned)x;
#endif
}

/** finds the first character which doesn't fit on the screen */
[[gnu::pure]]
static size_t
screen_to_bytes(const char *data, unsigned width) noexcept
{
#if defined(HAVE_CURSES_ENHANCED) || defined(ENABLE_MULTIBYTE)
	size_t length = strlen(data);

	while (true) {
		unsigned p_width = StringWidthMB({data, length});
		if (p_width <= width)
			return length;

		--length;
	}
#else
	(void)data;

	return (size_t)width;
#endif
}

inline unsigned
TextInputDialog::GetCursorColumn() const noexcept
{
	return byte_to_screen(value.data() + start, cursor - start);
}

/** returns the offset in the string to align it at the right border
    of the screen */
[[gnu::pure]]
static inline size_t
right_align_bytes(const char *data, size_t right, unsigned width) noexcept
{
#if defined(HAVE_CURSES_ENHANCED) || defined(ENABLE_MULTIBYTE)
	size_t start = 0;

	assert(right <= strlen(data));

	while (start < right) {
		if (StringWidthMB({data + start, right - start}) < width)
			break;

		start += CharSizeMB({data + start, right - start});
	}

	return start;
#else
	(void)data;

	return right >= width ? right + 1 - width : 0;
#endif
}

inline void
TextInputDialog::CursorMovedRight() noexcept
{
	if (GetCursorColumn() >= width)
		start = right_align_bytes(value.c_str(), cursor, width);
}

inline void
TextInputDialog::CursorMovedLeft() noexcept
{
	if (cursor < start)
		start = cursor;
}

inline void
TextInputDialog::MoveCursorRight() noexcept
{
	if (cursor == value.length())
		return;

	size_t size = CharSizeMB(ValueAfterCursor());
	cursor += size;
	CursorMovedRight();
}

inline void
TextInputDialog::MoveCursorLeft() noexcept
{
	const char *new_cursor = LastCharMB(ValueBeforeCursor());
	cursor = new_cursor - value.data();
	CursorMovedLeft();
}

inline void
TextInputDialog::MoveCursorWordRight() noexcept
{
	if (cursor == value.length())
		return;

	const char *new_cursor = NextWordMB(ValueAfterCursor());
	cursor = new_cursor - value.data();
	CursorMovedRight();
}

inline void
TextInputDialog::MoveCursorWordLeft() noexcept
{
	const char *new_cursor = LastWordMB(ValueBeforeCursor());
	cursor = new_cursor - value.data();
	CursorMovedLeft();
}

inline void
TextInputDialog::MoveCursorToEnd() noexcept
{
	cursor = value.length();
	CursorMovedRight();
}

inline void
TextInputDialog::InsertByte([[maybe_unused]] const Window window, int key) noexcept
{
	size_t length = 1;
#if (defined(HAVE_CURSES_ENHANCED) || defined(ENABLE_MULTIBYTE)) && !defined(_WIN32)
	char buffer[32] = { (char)key };
	WaitUserInput wui;

	/* wide version: try to complete the multibyte sequence */

	while (length < sizeof(buffer)) {
		if (!IsIncompleteCharMB({buffer, length}))
			/* sequence is complete */
			break;

		/* poll for more bytes on stdin, without timeout */

		if (!wui.IsReady())
			/* no more input from keyboard */
			break;

		buffer[length++] = window.GetChar();
	}

	if (std::mbstate_t mb{}; std::mbrlen(buffer, length, &mb) != length)
		/* incomplete or invalid */
		return;

	value.insert(cursor, buffer, length);

#else
	value.insert(cursor, 1, (char)key);
#endif

	cursor += length;
	CursorMovedRight();

	InvokeModifiedCallback();
}

inline void
TextInputDialog::DeleteChar(size_t x) noexcept
{
	assert(x < value.length());

	size_t length = CharSizeMB(std::string_view{value}.substr(x));
	value.erase(x, length);

	InvokeModifiedCallback();
}

inline void
TextInputDialog::Clear() noexcept
{
	value.clear();
	cursor = start = 0;
}

void
TextInputDialog::OnLeave(const Window window) noexcept
{
	curs_set(0);

	if (ui_options.enable_colors)
		window.SetBackgroundStyle(Style::STATUS);
}

void
TextInputDialog::OnCancel() noexcept
{
	canceled = true;
	value.clear();

	if (history) {
		/* revert the temporary history entry added by our
                   constuctor */
		history->pop_back();
	}

	SetReady();
}

bool
TextInputDialog::OnKey(const Window window, int key)
{
	const bool was_selected = std::exchange(selected, false);

#ifdef NCURSES_VERSION
	if (key_control_backspace != 0 && key == key_control_backspace)
		key = KEY_CTL('W');
#endif

	if (key == KEY_RETURN || key == KEY_LINEFEED) {
		if (fragile) {
			Cancel();
			return false;
		}

		CommitHistory();
		Hide();
		SetReady();
		return true;
	}

	/* check if key is a function key */
	if (IsFKey(key)) {
		if (fragile)
			Cancel();
		return false;
	}

	if (IsBackspace(key)) {
		if (was_selected) {
			Clear();
			InvokeModifiedCallback();
		} else if (cursor > 0) { /* - 1 from buf[n+1] to buf   */
			MoveCursorLeft();
			DeleteChar();
		}

		return true;
	}

#ifdef NCURSES_VERSION
	if (key_control_right && key == key_control_right) {
		MoveCursorWordRight();
		return true;
	}

	if (key_control_left && key == key_control_left) {
		MoveCursorWordLeft();
		return true;
	}

	if (key_control_delete && key == key_control_delete) {
		const std::string_view v = ValueAfterCursor();
		const char *p = NextWordMB(v);
		if (p > v.data()) {
			value.erase(cursor, p - v.data());
			InvokeModifiedCallback();
		}

		return true;
	}
#endif // NCURSES_VERSION

	switch (key) {
	case KEY_TAB:
#ifndef NCMPC_MINI
		if (completion != nullptr) {
			completion->Pre(value);
			auto r = completion->Complete(value);
			if (!r.new_prefix.empty()) {
				value = std::move(r.new_prefix);
				MoveCursorToEnd();
			} else
				Bell();

			completion->Post(value, r.range);
			return true;
		}
#endif

		if (fragile) {
			Cancel();
			return false;
		}

		break;

	case KEY_CTL('C'):
	case KEY_CTL('G'):
		Bell();
		Cancel();
		return true;

	case KEY_LEFT:
	case KEY_CTL('B'):
		MoveCursorLeft();
		break;
	case KEY_RIGHT:
	case KEY_CTL('F'):
		MoveCursorRight();
		break;
	case KEY_HOME:
	case KEY_CTL('A'):
		cursor = 0;
		start = 0;
		break;
	case KEY_END:
	case KEY_CTL('E'):
		MoveCursorToEnd();
		break;
	case KEY_CTL('K'):
		if (was_selected) {
			Clear();
			InvokeModifiedCallback();
			return true;
		}

		value.erase(cursor);
		InvokeModifiedCallback();
		break;
	case KEY_CTL('U'):
		start = 0;
		value.erase(0, cursor);
		cursor = 0;
		InvokeModifiedCallback();
		break;
	case AltKey(KEY_BACKSPACE2):
	case AltKey(KEY_BACKSPACE3):
	case KEY_CTL('W'):
		if (const std::size_t old_cursor = cursor;
		    MoveCursorWordLeft(), cursor < old_cursor) {
			value.erase(cursor, old_cursor - cursor);
			InvokeModifiedCallback();
		}
		break;
	case KEY_DC:		/* handle delete key. As above */
	case KEY_CTL('D'):
		if (was_selected) {
			Clear();
			InvokeModifiedCallback();
			return true;
		}

		if (cursor < value.length())
			DeleteChar();
		break;
	case KEY_UP:
	case KEY_CTL('P'):
		if (fragile) {
			Cancel();
			return false;
		}

		/* get previous history entry */
		if (history && hlist != history->begin()) {
			if (hlist == hcurrent)
				/* save the current line */
				*hlist = value;

			/* get previous line */
			--hlist;
			start = 0;
			value = *hlist;
		}
		MoveCursorToEnd();
		break;
	case KEY_DOWN:
	case KEY_CTL('N'):
		if (fragile) {
			Cancel();
			return false;
		}

		/* get next history entry */
		if (history && std::next(hlist) != history->end()) {
			/* get next line */
			++hlist;
			start = 0;
			value = *hlist;
		}
		MoveCursorToEnd();
		break;

	case KEY_IC:
	case KEY_PPAGE:
	case KEY_NPAGE:
		/* ignore char */
		break;
	default:
		if (key >= 32 && key <= 0xff) {
			if (was_selected)
				Clear();

			InsertByte(window, key);
		} else  if (fragile) {
			Cancel();
			return false;
		}
	}

	return true;
}

void
TextInputDialog::OnResize([[maybe_unused]] Window window, Size size) noexcept
{
	const auto prompt_width = StringWidthMB(prompt) + 2;

	width = size.width;

	/* if the terminal is too narrow, hide the prompt */
	prompt_visible = prompt_width + 8 < size.width;

	if (prompt_visible)
		width -= prompt_width;

	/* ensure the cursor stays visible if the window shrinks */
	CursorMovedRight();
}

void
TextInputDialog::Paint(const Window window) const noexcept
{
	if (ui_options.enable_colors)
		window.SetBackgroundStyle(Style::INPUT);

	if (prompt_visible) {
		SelectStyle(window, Style::STATUS_ALERT);
		window.String({0, 0}, prompt);
		window.String(": "sv);
		point = window.GetCursor();
	} else {
		point = {};
		window.MoveCursor(point);
	}

	SelectStyle(window, Style::INPUT);

	if (selected)
		window.AttributeOn(A_REVERSE);

	/* print visible part of the line buffer */
	if (masked) {
		const unsigned value_width = StringWidthMB(std::string_view{value}.substr(start));
		window.HLine(value_width, '*');
		window.MoveCursor(point + Size{value_width, 0});
	} else {
		window.String({value.c_str() + start, screen_to_bytes(value.c_str() + start, width)});
	}

	window.AttributeOff(A_REVERSE);

	/* clear the rest */
	window.ClearToEol();
	/* move the cursor to the correct position */
	window.MoveCursor(point + Size{GetCursorColumn(), 0u});

	curs_set(1);
}
