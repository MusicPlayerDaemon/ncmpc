// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "strfsong.hxx"

#include <mpd/client.h>

#include <gtest/gtest.h>

#include <clocale>
#include <initializer_list>
#include <memory>
#include <string>

using std::string_view_literals::operator""sv;

namespace {

struct SongDeleter {
	void operator()(struct mpd_song *song) const noexcept {
		mpd_song_free(song);
	}
};

using SongPtr = std::unique_ptr<struct mpd_song, SongDeleter>;

SongPtr
MakeSong(const char *uri,
	 std::initializer_list<struct mpd_pair> tags={}) noexcept
{
	const struct mpd_pair file{"file", uri};
	SongPtr song{mpd_song_begin(&file)};
	for (const auto &i : tags)
		mpd_song_feed(song.get(), &i);
	return song;
}

std::string
Format(const char *format, const struct mpd_song &song) noexcept
{
	char buffer[256];
	return std::string{strfsong(buffer, format, song)};
}

const SongPtr song = MakeSong("dir/song.flac", {
		{"Artist", "Artist"},
		{"Title", "Title"},
		{"Time", "245"},
	});

} // anonymous namespace

TEST(StrfSong, Literal)
{
	EXPECT_EQ(Format("foo bar", *song), "foo bar");
	EXPECT_EQ(Format("##%title%#[#]#|#&", *song), "#Title[]|&");
}

TEST(StrfSong, Tags)
{
	EXPECT_EQ(Format("%artist% - %title%", *song), "Artist - Title");
	EXPECT_EQ(Format("%time%", *song), "4:05");
	EXPECT_EQ(Format("%file%", *song), "dir/song.flac");
	EXPECT_EQ(Format("%shortfile%", *song), "song.flac");

	const auto stream = MakeSong("http://example.com/foo/bar");
	EXPECT_EQ(Format("%shortfile%", *stream), "http://example.com/foo/bar");
}

TEST(StrfSong, Prio)
{
	const auto s = MakeSong("x", {{"Title", "Title"}, {"Prio", "42"}});
	EXPECT_EQ(Format("[(%prio%) ]%title%", *s), "(42) Title");
	EXPECT_EQ(Format("[(%prio%) ]%title%", *song), "Title");
}

TEST(StrfSong, MultiValue)
{
	const auto s = MakeSong("x", {{"Artist", "A"}, {"Artist", "B"}});
	EXPECT_EQ(Format("%artist%", *s), "A, B");
}

TEST(StrfSong, Missing)
{
	const auto s = MakeSong("x", {{"Title", "Title"}});
	EXPECT_EQ(Format("[%artist% - ]%title%", *s), "Title");
	EXPECT_EQ(Format("[%time%]%title%", *s), "Title");
	EXPECT_EQ(Format("[%artist% - ]%title%", *song), "Artist - Title");
}

TEST(StrfSong, Or)
{
	EXPECT_EQ(Format("[%album%]|[%title%]", *song), "Title");
	EXPECT_EQ(Format("[%artist%]|[%title%]", *song), "Artist");
	EXPECT_EQ(Format("%album%|%file%", *song), "dir/song.flac");
}

TEST(StrfSong, And)
{
	EXPECT_EQ(Format("[%artist%&%title%]", *song), "ArtistTitle");
	EXPECT_EQ(Format("[%artist%&%album%]", *song), "");
	EXPECT_EQ(Format("[%album%&%artist%]", *song), "");
}

TEST(StrfSong, Unknown)
{
	EXPECT_EQ(Format("%bogus% - %title%", *song), "%bogus% - Title");
	EXPECT_EQ(Format("100% %title%", *song), "100% Title");
	EXPECT_EQ(Format("%title%%", *song), "Title%");

	const auto s = MakeSong("x", {{"Title", "Title"}});
	EXPECT_EQ(Format("%time% %title%", *s), "%time% Title");
}

TEST(StrfSong, Truncate)
{
	char buffer[4];
	EXPECT_EQ(strfsong(buffer, "%title%", *song), "Titl"sv);
	EXPECT_EQ(strfsong(buffer, "foo bar", *song), "foo "sv);
}

TEST(StrfSong, ShortAlbum)
{
	const auto s = MakeSong("x", {{"Album", "abcdefghijklmnopqrstuvwxyz"}});
	EXPECT_EQ(Format("%shortalbum%", *s), "abcdefghijklmnopqrstuv...");

	const auto t = MakeSong("x", {{"Album", "abcdefghijklmnopqrstuvwxy"}});
	EXPECT_EQ(Format("%shortalbum%", *t), "abcdefghijklmnopqrstuvwxy");
}

TEST(StrfSong, ShortAlbumMultiByte)
{
	const std::string saved_locale = std::setlocale(LC_CTYPE, nullptr);
	if (std::setlocale(LC_CTYPE, "C.UTF-8") == nullptr)
		GTEST_SKIP() << "No UTF-8 locale available";

	const auto s = MakeSong("x", {{"Album", "äöüäöüäöüäöüäöüäöüäöüäöüäöü"}});
	EXPECT_EQ(Format("%shortalbum%", *s), "äöüäöüäöüäöüäöüäöüäöüä...");

	const auto t = MakeSong("x", {{"Album", "日本語日本語日本語日本語日本語"}});
	EXPECT_EQ(Format("%shortalbum%", *t), "日本語日本語日本語日本...");

	std::setlocale(LC_CTYPE, saved_locale.c_str());
}
