// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#include "Completion.hxx"
#include "page/Page.hxx"

#include <string>

class ScreenManager;

/**
 * A #Page which shows a completion list as an overlay in the main
 * window.  Calling Show() again with the same list shows the next
 * page.
 */
class CompletionListPage final : public Page {
	ScreenManager &screen;

	/** the directory part stripped from all items */
	std::string prefix;

	Completion::Range range;

	/** the number of items in #range; 0 if not shown */
	std::size_t length = 0;

	/** the first item on the current page */
	Completion::Range::const_iterator first;

	/** the first item on the next page */
	Completion::Range::const_iterator next;

public:
	explicit CompletionListPage(ScreenManager &_screen) noexcept;

	~CompletionListPage() noexcept override {
		Hide();
	}

	void Show(std::string_view value, Completion::Range _range) noexcept;
	void Hide() noexcept;

private:
	void UpdateNext() noexcept;

public:
	/* virtual methods from class Page */
	void OnResize(Size) noexcept override {
		UpdateNext();
	}

	void Paint(Window window) const noexcept override;

	bool OnCommand(struct mpdclient &, Command) override {
		return false;
	}

	std::string_view GetTitle(std::span<char>) const noexcept override {
		return {};
	}
};
