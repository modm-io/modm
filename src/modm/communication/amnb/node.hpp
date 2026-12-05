/*
 * Copyright (c) 2020, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#pragma once

#include "interface.hpp"
#include "handler.hpp"
#include <modm/processing.hpp>
#include <modm/container.hpp>

namespace modm::amnb
{

/// @author	Niklas Hauser
/// @ingroup modm_communication_amnb
template < size_t TxBufferSize = 2, size_t MaxHeapAllocation = 0 >
class Node
{
	static_assert(2 <= TxBufferSize, "TxBuffer must have at least two messages!");
public:
	constexpr Node(Device &device, uint8_t address): interface(device), address(address)
	{ setSeed(); }

	template< size_t Actions >
	constexpr Node(Device &device, uint8_t address, Action (&actions)[Actions])
	:	interface(device), actionList(actions), actionCount(Actions), address(address)
	{
		static_assert(Actions <= 0xff, "Actions list must be smaller than 255!");
		setSeed();
	}

	template< size_t Listeners >
	constexpr Node(Device &device, uint8_t address, Listener (&listeners)[Listeners])
	:	interface(device), listenerList(listeners), listenerCount(Listeners), address(address)
	{
		static_assert(Listeners <= 0xff, "Listeners list must be smaller than 255!");
		setSeed();
	}

	template< size_t Actions, size_t Listeners >
	constexpr Node(Device &device, uint8_t address, Action (&actions)[Actions], Listener (&listeners)[Listeners])
	:	interface(device), actionList(actions), listenerList(listeners),
		actionCount(Actions), listenerCount(Listeners), address(address)
	{
		static_assert(Actions <= 0xff, "Actions list must be smaller than 255!");
		static_assert(Listeners <= 0xff, "Listeners list must be smaller than 255!");
		setSeed();
	}

	void
	setAddress(uint8_t address)
	{
		this->address = address;
	}

	void
	setSeed(uint16_t seed)
	{ lfsr = seed; }

public:
	bool
	broadcast(uint8_t command)
	{
		return tx_queue.append(Message(address, command, Type::Broadcast));
	}
	bool
	broadcast(uint8_t command, const uint8_t *data, size_t length)
	{
		if (tx_queue.full()) return false;
		Message msg(address, command, length, Type::Broadcast);
		uint8_t* t = msg.get<uint8_t>();
		if (t == nullptr) return false;
		std::memcpy(t, data, length);
		return tx_queue.append(std::move(msg));
	}
	template< typename T >
	bool
	broadcast(uint8_t command, const T &argument)
	{
		return broadcast(command, (const uint8_t *)&argument, sizeof(T));
	}

	template< class ReturnType = void, class ErrorType = void >
	Result<ReturnType, ErrorType>
	request(uint8_t from, uint8_t command)
	{
		request_msg = Message(from, command, Type::Request);
		request();
		return request_msg;
	}

	template< class ReturnType = void, class ErrorType = void >
	Result<ReturnType, ErrorType>
	request(uint8_t from, uint8_t command, const uint8_t *data, size_t length)
	{
		{
			request_msg = Message(from, command, length, Type::Request);
			uint8_t* arg = request_msg.get<uint8_t>();
			if (arg == nullptr) {
				request_msg = SystemError(Error::RequestAllocationFailed).msg;
				return request_msg;
			}
			std::memcpy(arg, data, length);
		}
		request();
		return request_msg;
	}

	template< class ReturnType = void, class ErrorType = void, class T >
	Result<ReturnType, ErrorType>
	request(uint8_t from, uint8_t command, const T &argument)
	{
		return request<ReturnType, ErrorType>(from, command, (uint8_t*)&argument, sizeof(T));
	}

public:
	void
	update_transmit()
	{
		while(1)
		{
			if (not tx_queue.empty())
			{
				modm::this_fiber::poll([&]{ return not is_sending; });
				send(tx_queue.front());
				tx_queue.pop_front();
			}
			modm::this_fiber::yield();
		}
	}

	void
	update_receive()
	{
		while(1)
		{
			rx_msg.deallocate();	// deallocates previous message
			if (interface.receiveHeader(&rx_msg) == InterfaceStatus::Ok)
			{
				// Check lists if we are interested in this message
				is_rx_msg_for_us = handleRxMessage(false);
				// Receive the message data, only allocate if it's for us
				if (interface.receiveData(&rx_msg, is_rx_msg_for_us) == InterfaceStatus::Ok)
				{
					// Only handle message *with* data if it's for us
					if (is_rx_msg_for_us) handleRxMessage(true);
				}
			}
			modm::this_fiber::yield();
		}
	}

protected:
	void
	send(Message &msg)
	{
		is_sending = true;
		msg.setValid();
		tx_counter = std::clamp(uint8_t(msg.command() >> (8 - PRIORITY_BITS)), uint8_t(1), MIN_TX_TRIES);
		while(1)
		{
			while (interface.isMediumBusy())
			{
				modm::this_fiber::poll([&]{ return not interface.isMediumBusy(); });
				reschedule(RESCHEDULE_MASK_SHORT);
				modm::this_fiber::poll([&]{ return tx_timer.isExpired(); });
			}

			if (interface.transmit(&msg) == InterfaceStatus::Ok)
				break;

			if (--tx_counter == 0) break;

			// a collision or other write issue occurred
			modm::this_fiber::poll([&]{ return not interface.isMediumBusy(); });
			reschedule(RESCHEDULE_MASK_LONG);
			modm::this_fiber::poll([&]{ return tx_timer.isExpired(); });
		}
		is_sending = false;
	}

	void
	request()
	{
		modm::this_fiber::poll([&]{ return not is_sending; });
		response_status = ResponseStatus::Waiting;
		send(request_msg);

		response_timer.restart(1s);
		modm::this_fiber::poll([&]{ return (response_status == ResponseStatus::Received) or response_timer.isExpired(); });
		response_status = ResponseStatus::NotWaiting;

		if (response_timer.isExpired()) {
			request_msg = Message(address, request_msg.command(), 1, Type::Error);
			*request_msg.get<Error>() = Error::RequestTimeout;
		}

	}

protected:
	bool
	handleRxMessage(bool complete)
	{
		switch(rx_msg.type())
		{
			case Type::Broadcast:
				for (size_t ii=0; ii<listenerCount; ii++)
				{
					if (auto& listener = listenerList[ii]; rx_msg.command() == listener.command) {
						if (complete) listener.call(rx_msg);
						else return true;
					}
				}
				break;

			case Type::Request:
				if (rx_msg.address() == address)
				{
					for (size_t ii=0; ii<actionCount; ii++)
					{
						if (auto& action = actionList[ii]; rx_msg.command() == action.command)
						{
							if (complete)
							{
								auto msg = action.call(rx_msg);
								msg.setAddress(address);
								msg.setCommand(action.command);
								tx_queue.append(std::move(msg));
							}
							return true;
						}
					}
					Message msg(address, rx_msg.command(), 1, Type::Error);
					*msg.get<Error>() = Error::NoAction;
					tx_queue.append(std::move(msg));
				}
				break;

			default:
				if (response_status == ResponseStatus::Waiting)
				{
					if (complete and
					    request_msg.address() == rx_msg.address() and
						request_msg.command() == rx_msg.command())
					{
						request_msg = std::move(rx_msg);
						response_status = ResponseStatus::Received;
					}
					return true;
				}
		}
		return false;
	}

	void
	setSeed()
	{ lfsr = address << 8 | (address + 1); }

	void
	reschedule(uint8_t mask)
	{
		lfsr ^= lfsr >> 7;
		lfsr ^= lfsr << 9;
		lfsr ^= lfsr >> 13;

		const uint16_t priority = ((1u << PRIORITY_BITS) - 1 - tx_counter) >> 3;
		const uint16_t delay = (lfsr & ((1ul << mask) - 1)) | (priority << mask);
		tx_timer.restart(std::chrono::microseconds(delay));
	}

protected:
	Interface<MaxHeapAllocation> interface;

	Action *const actionList{nullptr};
	Listener *const listenerList{nullptr};

	modm::ShortPreciseTimeout tx_timer;
	modm::ShortTimeout response_timer;

	modm::BoundedDeque<Message, TxBufferSize> tx_queue;
	Message request_msg;
	Message rx_msg;

	uint16_t lfsr;
	const uint8_t actionCount{0};
	const uint8_t listenerCount{0};
	uint8_t address;
	bool is_sending{false};

	uint8_t tx_counter;
	bool is_rx_msg_for_us;

	enum class ResponseStatus : uint8_t
	{
		NotWaiting = 0,
		Waiting,
		Received,
	}
	response_status{ResponseStatus::NotWaiting};

	static constexpr uint8_t MIN_TX_TRIES{20};
	static constexpr uint8_t PRIORITY_BITS{6};
	static constexpr uint8_t RESCHEDULE_MASK_SHORT{7};
	static constexpr uint8_t RESCHEDULE_MASK_LONG{11};
};

}
