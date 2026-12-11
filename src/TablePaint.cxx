// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "TablePaint.hxx"
#include "TableLayout.hxx"
#include "TableStructure.hxx"
#include "strfsong.hxx"
#include "ui/RowPaint.hxx"
#include "util/LocaleString.hxx"

static void
FillSpace(const Window window, unsigned n) noexcept
{
	// TODO: use whline(), which unfortunately doesn't move the cursor
	while (n-- > 0)
		window.Char(' ');
}

void
PaintTableRow(const Window window, unsigned width,
	      bool selected, bool highlight, const struct mpd_song &song,
	      const TableLayout &layout) noexcept
{
	const auto color = highlight ? Style::LIST_BOLD : Style::LIST;
	SelectRowStyle(window, color, selected);

	unsigned x = 0;
	const size_t n_columns = layout.structure.columns.size();
	for (size_t i = 0; i < n_columns; ++i) {
		const auto &cl = layout.columns[i];
		const auto &cs = layout.structure.columns[i];
		if (cl.width == 0)
			break;

		if (i > 0) {
			/* this space is a placeholder just to move
			   the cursor and will be overwritten with
			   ACS_VLINE by PaintTableLines() */
			window.Char(' ');
			++x;
		}

		char buffer[1024];

		std::string_view s = TruncateAtWidthMB(strfsong(buffer, cs.format.c_str(), song), cl.width);
		window.String(s);
		FillSpace(window, cl.width - StringWidthMB(s));
		x += cl.width;
	}

	/* on a full row, the cursor has already wrapped (or, on the
	   bottom row, would erase the last character) */
	if (x < width)
		ClearRowEnd(window, width, selected);
}

void
PaintTableLines(const Window window, const TableLayout &layout) noexcept
{
	/* VLine() moves the (hardware) cursor */
	const auto cursor = window.GetCursor();

	SelectStyle(window, Style::LIST_LINE);

	const unsigned height = window.GetHeight();

	unsigned x = 0;
	const size_t n_columns = layout.structure.columns.size();
	for (size_t i = 0; i < n_columns; ++i) {
		const auto &cl = layout.columns[i];
		if (cl.width == 0)
			break;

		if (i > 0)
			window.VLine({x++, 0u}, height, ACS_VLINE);

		x += cl.width;
	}

	window.MoveCursor(cursor);
}
