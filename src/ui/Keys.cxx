// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "Keys.hxx"
#include "util/StringAPI.hxx"

#ifdef NCURSES_VERSION
int key_control_up, key_control_down, key_control_left, key_control_right;
int key_control_delete, key_control_backspace;

/**
 * Wrapper for key_defined(tigetstr()).
 */
[[gnu::pure]]
static int
GetKeyCode(const char *cap_code) noexcept
{
#ifdef __APPLE__
	/* wtf, Apple ships a broken ncurses on macOS (NCURSES_CONST is empty) */
	return key_defined(tigetstr(const_cast<char *>(cap_code)));
#else
	return key_defined(tigetstr(cap_code));
#endif
}

#endif // NCURSES_VERSION

void
InitKeys() noexcept
{
#ifdef NCURSES_VERSION
	/* define Alt-* keys which for some reasons aren't defined by
	   default (tested with ncurses 6.1 on Linux) */

	char buffer[] = {033, 0, 0};
	for (int ch = 1; ch < 0x80; ++ch) {
		buffer[1] = ch;
		define_key(buffer, AltKey(ch));
	}

	key_control_up = GetKeyCode("kUP5");
	key_control_down = GetKeyCode("kDN5");
	key_control_left = GetKeyCode("kLFT5");
	key_control_right = GetKeyCode("kRIT5");
	key_control_delete = GetKeyCode("kDC5");

	/* if Backspace sends DEL, then Ctrl-Backspace sends ^H */
	if (const char *kbs = tigetstr(const_cast<char *>("kbs"));
	    kbs != nullptr && kbs != reinterpret_cast<char *>(-1) &&
	    StringIsEqual(kbs, "\177") && erasechar() == '\177')
		key_control_backspace = KEY_BACKSPACE2;

#endif // NCURSES_VERSION
}
