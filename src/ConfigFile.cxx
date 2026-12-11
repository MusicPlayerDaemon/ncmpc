// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#include "ConfigFile.hxx"
#include "ConfigParser.hxx"
#include "config.h"
#include "Options.hxx"
#include "io/Path.hxx"

#include <sys/stat.h>

#include "XdgBaseDirectory.hxx"

#ifdef _WIN32
#define CONFIG_FILENAME "ncmpc.conf"
#define KEYS_FILENAME "keys.conf"
#else
#define CONFIG_FILENAME "config"
#define KEYS_FILENAME "keys"
#endif

[[gnu::pure]]
static bool
IsFile(const char *path) noexcept
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

std::string
MakeKeysPath()
{
	const auto dir = GetUserConfigDirectory(PACKAGE);
	if (dir.empty())
		return {};

#ifdef _WIN32
	mkdir(dir.c_str());
#else
	mkdir(dir.c_str(), 0777);
#endif
	return BuildPath(dir, KEYS_FILENAME);
}

std::string
GetUserConfigPath() noexcept
{
	const auto dir = GetUserConfigDirectory(PACKAGE);
	if (dir.empty())
		return {};

	return BuildPath(dir, CONFIG_FILENAME);
}

std::string
GetSystemConfigPath() noexcept
{
	return BuildPath(SYSCONFDIR, PACKAGE, CONFIG_FILENAME);
}

[[gnu::pure]]
static std::string
GetUserKeysPath() noexcept
{
	const auto dir = GetUserConfigDirectory(PACKAGE);
	if (dir.empty())
		return {};

	return BuildPath(dir, KEYS_FILENAME);
}

[[gnu::pure]]
static std::string
GetSystemKeysPath() noexcept
{
	return BuildPath(SYSCONFDIR, PACKAGE, KEYS_FILENAME);
}

static std::string
find_config_file() noexcept
{
	/* check for command line configuration file */
	if (!options.config_file.empty())
		return options.config_file;

	/* check for user configuration ~/.config/ncmpc/config */
	auto filename = GetUserConfigPath();
	if (!filename.empty() && IsFile(filename.c_str()))
		return filename;

	/* check for  global configuration SYSCONFDIR/ncmpc/config */
	filename = GetSystemConfigPath();
	if (IsFile(filename.c_str()))
		return filename;

	return {};
}

static std::string
find_keys_file() noexcept
{
	/* check for command line key binding file */
	if (!options.key_file.empty())
		return options.key_file;

	/* check for user key bindings ~/.config/ncmpc/keys */
	auto filename = GetUserKeysPath();
	if (!filename.empty() && IsFile(filename.c_str()))
		return filename;

	/* check for  global key bindings SYSCONFDIR/ncmpc/keys */
	filename = GetSystemKeysPath();
	if (IsFile(filename.c_str()))
		return filename;

	return {};
}

void
read_configuration()
{
	/* load configuration */
	auto filename = find_config_file();
	if (!filename.empty())
		ReadConfigFile(filename.c_str());

	/* load key bindings */
	filename = find_keys_file();
	if (!filename.empty())
		ReadConfigFile(filename.c_str());
}
