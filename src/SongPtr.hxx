// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#include "Deleter.hxx"

#include <memory>

using SongPtr = std::unique_ptr<struct mpd_song, LibmpdclientDeleter>;
