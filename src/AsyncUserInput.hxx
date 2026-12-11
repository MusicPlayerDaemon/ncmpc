// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The Music Player Daemon Project

#pragma once

#ifdef _WIN32
#include "event/FineTimerEvent.hxx"
#else
#include "event/PipeEvent.hxx"
#endif

#include <curses.h>

class UserInputHandler;

class AsyncUserInput {
#ifdef _WIN32
	FineTimerEvent poll_timer;
#else
	PipeEvent stdin_event;
#endif

	WINDOW &w;

	UserInputHandler &handler;

public:
	AsyncUserInput(EventLoop &event_loop, WINDOW &_w,
		       UserInputHandler &_handler) noexcept;

	// TODO remove this kludge
	void InjectKey(int key) noexcept;

private:
	void OnKey(int key) noexcept;

#ifdef _WIN32
	void OnPollTimer() noexcept;
#else
	void OnSocketReady(unsigned flags) noexcept;
#endif
};

void
keyboard_unread(int key) noexcept;
