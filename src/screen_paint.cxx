// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "screen.hxx"
#include "Options.hxx"
#include "page/Page.hxx"
#include "ui/dialogs/ModalDialog.hxx"
#include "ui/Options.hxx"

inline void
ScreenManager::PaintTopWindow() noexcept
{
	assert(options.show_title_bar);

	const auto title = GetCurrentPage().GetTitle({buf, buf_size});
	title_bar.Paint(GetCurrentPageMeta(), title);
}

void
ScreenManager::Paint() noexcept
{
	/* update title/header window */
	if (options.show_title_bar)
		PaintTopWindow();

	/* paint the bottom window */

	progress_bar.Paint();

	const auto &page = GetCurrentPage();
	if (modal == nullptr &&
	    /* use PaintStatusBarOverride() only if the status bar has
	       no alert message */
	    (status_bar.HasMessage() ||
	     !page.PaintStatusBarOverride(status_bar.GetWindow())))
		status_bar.Paint();

	/* paint the main window */

	if (main_dirty) {
		main_dirty = false;
		(overlay != nullptr ? *overlay : page).Paint(main_window);
	}

	/* move the cursor to the origin */

	if (modal == nullptr && !ui_options.hardware_cursor)
		main_window.MoveCursor({0, 0});

	main_window.RefreshNoOut();

	if (modal != nullptr) {
		const auto &window = status_bar.GetWindow();
		modal->Paint(window);
		window.RefreshNoOut();
	}

	/* tell curses to update */
	doupdate();
}
