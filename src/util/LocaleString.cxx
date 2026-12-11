// SPDX-License-Identifier: BSD-2-Clause
// author: Max Kellermann <max.kellermann@gmail.com>

#include "LocaleString.hxx"

#include <cstring>
#include <cwchar>

#ifdef _WIN32
/* mingw lacks wcwidth(); ncmpc provides one in src/win/ */
#include <cstdint>

extern "C" int PDC_wcwidth(int32_t ucs);

static int
wcwidth(wchar_t c) noexcept
{
	return PDC_wcwidth(c);
}

#endif // _WIN32

bool
IsIncompleteCharMB(std::string_view s) noexcept
{
	std::mbstate_t mb{};
	const std::size_t length = std::mbrlen(s.data(), s.size(), &mb);
	return length == static_cast<std::size_t>(-2);
}

std::size_t
StringLengthMB(std::string_view _s) noexcept
{
	const char *s = _s.data();
	const char *const end = s + _s.size();
	std::mbstate_t state{};

	size_t length = 0;
	while (s < end) {
		wchar_t w;
		std::size_t n = std::mbrtowc(&w, s, end - s, &state);
		if (n == static_cast<std::size_t>(-2))
			break;

		if (n == static_cast<std::size_t>(-1) || n == 0) {
			++s;
		} else {
			s += n;
			++length;
		}
	}

	return length;

}

std::size_t
CharSizeMB(std::string_view s) noexcept
{
	std::mbstate_t mb{};
	const std::size_t length = std::mbrlen(s.data(), s.size(), &mb);
	if (length == static_cast<std::size_t>(-2))
		return s.size();

	if (length == static_cast<std::size_t>(-1))
		return 1;

	return length;
}

const char *
LastCharMB(std::string_view s) noexcept
{
	const char *const end = s.data() + s.size();

	for (std::size_t n = 1; n <= s.size(); ++n) {
		const char *p = end - n;

		std::mbstate_t mb{};
		const std::size_t length = std::mbrlen(p, n, &mb);
		if (length == static_cast<std::size_t>(-1))
			/* maybe a continuation byte; go back further */
			continue;

		if (length == n || length == static_cast<std::size_t>(-2))
			/* a (possibly incomplete) character which ends
			   at the end of the string */
			return p;

		break;
	}

	/* invalid sequence: treat the last byte as a character */
	return s.empty() ? end : end - 1;
}

const char *
AtCharMB(std::string_view _s, size_t i) noexcept
{
	const char *s = _s.data();
	const char *const end = s + _s.size();
	std::mbstate_t state{};

	while (i > 0) {
		wchar_t w;
		std::size_t n = std::mbrtowc(&w, s, end - s, &state);

		if (n == static_cast<std::size_t>(-2)) {
			s += std::strlen(s);
			break;
		}

		--i;

		if (n == static_cast<std::size_t>(-1) || n == 0)
			++s;
		else
			s += n;
	}

	return s;
}

size_t
StringWidthMB(std::string_view _s) noexcept
{
	const char *s = _s.data();
	const char *const end = s + _s.size();
	std::mbstate_t state{};

	size_t width = 0;
	while (s < end) {
		wchar_t w;
		std::size_t n = std::mbrtowc(&w, s, end - s, &state);
		if (n == static_cast<std::size_t>(-2))
			break;

		if (n == static_cast<std::size_t>(-1) || n == 0) {
			++s;
		} else {
			s += n;
			int cw = wcwidth(w);
			if (cw > 0)
				width += cw;
		}
	}

	return width;
}

const char *
AtWidthMB(std::string_view _s, size_t width) noexcept
{
	const char *s = _s.data();
	const char *const end = s + _s.size();
	std::mbstate_t state{};

	while (width > 0 && s < end) {
		wchar_t w;
		std::size_t n = std::mbrtowc(&w, s, end - s, &state);
		if (n == static_cast<std::size_t>(-2))
			break;

		if (n == static_cast<std::size_t>(-1) || n == 0) {
			--width;
			++s;
		} else {
			int cw = wcwidth(w);
			if (cw > 0) {
				if (size_t(cw) > width)
					break;
				width -= cw;
			}

			s += n;
		}
	}

	return s;
}
