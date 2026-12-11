// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#include "config.h"
#include "filelist.hxx"
#include "page/ListPage.hxx"
#include "ui/ListRenderer.hxx"
#include "ui/ListText.hxx"

struct mpdclient;
struct MpdQueue;
class ScreenManager;

class FileListPage : public ListPage, ListRenderer, ListText {
protected:
	ScreenManager &screen;

	FileList filelist;
	const char *const song_format;

public:
	FileListPage(PageContainer &_parent, ScreenManager &_screen,
		     const char *_song_format) noexcept;

	~FileListPage() noexcept override;

protected:
	[[gnu::pure]]
	FileListEntry *GetSelectedEntry() noexcept;

	[[gnu::pure]]
	const FileListEntry *GetSelectedEntry() const noexcept;

	[[gnu::pure]]
	const struct mpd_entity *GetSelectedEntity() const noexcept;

	[[gnu::pure]]
	FileListEntry *GetIndex(unsigned i) noexcept;

protected:
	virtual bool HandleEnter(struct mpdclient &c);

private:
	bool EnqueueAndPlay(struct mpdclient &c, FileListEntry &entry) noexcept;
	bool LoadPlaylist(struct mpdclient &c,
			  const struct mpd_playlist &playlist) noexcept;
	bool HandleSelectEntry(struct mpdclient &c, FileListEntry &entry,
			       bool toggle) noexcept;
	bool HandleSelect(struct mpdclient &c) noexcept;
	bool HandleAdd(struct mpdclient &c) noexcept;
	bool HandleInsert(struct mpdclient &c) noexcept;
	bool HandleEdit(struct mpdclient &c) noexcept;

	void HandleSelectAll(struct mpdclient &c) noexcept;

	static void PaintRow(Window window, unsigned i,
			     unsigned y, unsigned width,
			     bool selected, const void *data) noexcept;

	/* virtual methods from class ListRenderer */
	void PaintListItem(Window window, unsigned i,
			   unsigned y, unsigned width,
			   bool selected) const noexcept final;

	/* virtual methods from class ListText */
	std::string_view GetListItemText(std::span<char> buffer,
					 unsigned i) const noexcept override;

public:
	/* virtual methods from class Page */
	void Paint(Window window) const noexcept override;
	bool PaintStatusBarOverride(Window window) const noexcept override;
	bool OnCommand(struct mpdclient &c, Command cmd) override;

#ifdef HAVE_GETMOUSE
	bool OnMouse(struct mpdclient &c, Point p,
		     mmask_t bstate) override;
#endif

	const struct mpd_song *GetSelectedSong() const noexcept override;
};

#ifndef NCMPC_MINI

void
screen_browser_sync_highlights(FileList &fl,
			       const MpdQueue &playlist) noexcept;

#else

static inline void
screen_browser_sync_highlights(FileList &, const MpdQueue &) noexcept
{
}

#endif

void
screen_browser_paint_directory(Window window, unsigned width,
			       bool selected, std::string_view name) noexcept;
