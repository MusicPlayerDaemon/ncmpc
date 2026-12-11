// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "Completion.hxx"
#include "util/LocaleString.hxx"

#include <algorithm> // for std::mismatch()

#include <assert.h>

Completion::Result
Completion::Complete(const std::string_view prefix) const noexcept
{
	auto lower = list.lower_bound(prefix);
	if (lower == list.end() || !lower->starts_with(prefix))
		return {std::string(), {lower, lower}};

	auto upper = list.upper_bound(prefix);
	while (upper != list.end() && upper->starts_with(prefix))
		++upper;

	assert(upper != lower);

	auto m = std::mismatch(lower->begin(), lower->end(),
			       std::prev(upper)->begin()).first;

	std::string_view new_prefix{lower->begin(), m};
	if (const char *last = LastCharMB(new_prefix);
	    IsIncompleteCharMB({last, new_prefix.data() + new_prefix.size()}))
		new_prefix = {new_prefix.data(), last};

	return {std::string{new_prefix}, {lower, upper}};
}
