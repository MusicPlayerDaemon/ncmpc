// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#include <string>

std::string
MakeKeysPath();

std::string
GetUserConfigPath() noexcept;

std::string
GetSystemConfigPath() noexcept;

void
read_configuration();
