/*
 * Copyright (c) 2009, Martin Rosekeit
 * Copyright (c) 2009-2012, Fabian Greif
 * Copyright (c) 2012, 2017-2018, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_STDLIB_QUEUE_HPP
#	error "Don't use this file directly, use 'queue.hpp' instead!"
#endif

#include <chrono>

template <typename T>
modm::rtos::Queue<T>::Queue(uint32_t length) :
	maxSize(length)
{
}

template <typename T>
modm::rtos::Queue<T>::~Queue()
{
}

template <typename T>
std::size_t
modm::rtos::Queue<T>::getSize() const
{
	std::lock_guard<std::timed_mutex> lock(mutex);
	return deque.size();
}

template <typename T>
bool
modm::rtos::Queue<T>::append(const T& item, uint32_t timeout)
{
	std::unique_lock<std::timed_mutex> lock(mutex, std::chrono::milliseconds(timeout));
	if (not lock or deque.size() >= maxSize) {
		return false;
	}

	deque.push_back(item);
	return true;
}

template <typename T>
bool
modm::rtos::Queue<T>::prepend(const T& item, uint32_t timeout)
{
	std::unique_lock<std::timed_mutex> lock(mutex, std::chrono::milliseconds(timeout));
	if (not lock or deque.size() >= maxSize) {
		return false;
	}

	deque.push_front(item);
	return true;
}

// ----------------------------------------------------------------------------
template <typename T>
bool
modm::rtos::Queue<T>::peek(T& item, uint32_t timeout) const
{
	std::unique_lock<std::timed_mutex> lock(mutex, std::chrono::milliseconds(timeout));
	if (not lock or deque.empty()) {
		return false;
	}

	item = deque.front();
	return true;
}

template <typename T>
bool
modm::rtos::Queue<T>::get(T& item, uint32_t timeout)
{
	std::unique_lock<std::timed_mutex> lock(mutex, std::chrono::milliseconds(timeout));
	if (not lock or deque.empty()) {
		return false;
	}

	item = deque.front();
	deque.pop_front();
	return true;
}

// ----------------------------------------------------------------------------
template <typename T>
inline bool
modm::rtos::Queue<T>::appendFromInterrupt(const T& item)
{
	return append(item);
}

template <typename T>
inline bool
modm::rtos::Queue<T>::prependFromInterrupt(const T& item)
{
	return prepend(item);
}

template <typename T>
inline bool
modm::rtos::Queue<T>::getFromInterrupt(T& item)
{
	return get(item);
}
