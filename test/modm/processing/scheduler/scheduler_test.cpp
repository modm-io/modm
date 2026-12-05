/*
 * Copyright (c) 2009, Martin Rosekeit
 * Copyright (c) 2009-2010, Fabian Greif
 * Copyright (c) 2012, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include <modm/processing/scheduler/scheduler.hpp>

#include "scheduler_test.hpp"

// ----------------------------------------------------------------------------

static unsigned int count = 1;

class TestTask : public modm::Scheduler::Task
{
public:
	TestTask() :
		order(0)
	{
	}

	virtual void
	run()
	{
		order = count;
		count++;
	}

	uint8_t order;
};

// ----------------------------------------------------------------------------

void
SchedulerTest::testScheduler()
{
	modm::Scheduler scheduler;

	TestTask task1;
	TestTask task2;
	TestTask task3;
	TestTask task4;

	scheduler.scheduleTask(task1, 3, 10);
	scheduler.scheduleTask(task2, 3);
	scheduler.scheduleTask(task3, 3, 20);
	scheduler.scheduleTask(task4, 3, 200);

	scheduler.schedule();
	scheduler.schedule();

	TEST_ASSERT_EQUALS(task1.order, 0);
	TEST_ASSERT_EQUALS(task2.order, 0);
	TEST_ASSERT_EQUALS(task3.order, 0);
	TEST_ASSERT_EQUALS(task4.order, 0);

	scheduler.schedule();

	TEST_ASSERT_EQUALS(task1.order, 4);
	TEST_ASSERT_EQUALS(task2.order, 2);
	TEST_ASSERT_EQUALS(task3.order, 3);
	TEST_ASSERT_EQUALS(task4.order, 1);

	count = 1;
	task1.order = 0;
	task2.order = 0;
	task3.order = 0;
	task4.order = 0;

	scheduler.schedule();
	scheduler.schedule();

	TEST_ASSERT_EQUALS(task1.order, 0);
	TEST_ASSERT_EQUALS(task2.order, 0);
	TEST_ASSERT_EQUALS(task3.order, 0);
	TEST_ASSERT_EQUALS(task4.order, 0);

	scheduler.schedule();

	TEST_ASSERT_EQUALS(task1.order, 4);
	TEST_ASSERT_EQUALS(task2.order, 2);
	TEST_ASSERT_EQUALS(task3.order, 3);
	TEST_ASSERT_EQUALS(task4.order, 1);
}

// ----------------------------------------------------------------------------
static modm::Scheduler nestedScheduler;
static bool lowRunning = false;
static bool nestedOnce = false;
static bool midRanInsideLow = false;
static uint8_t lowRuns = 0, highRuns = 0, midRuns = 0;

class FunctionTask : public modm::Scheduler::Task
{
public:
	FunctionTask(void (*function)()) : function(function) {}
	void run() override { function(); }
	void (*function)();
};

void
SchedulerTest::testNestedPriority()
{
	// the low priority task is interrupted by another scheduler tick
	FunctionTask low([] {
		lowRuns++;
		lowRunning = true;
		if (not nestedOnce) { nestedOnce = true; nestedScheduler.schedule(); }
		lowRunning = false;
	});
	FunctionTask high([] { highRuns++; });
	FunctionTask mid([] { midRuns++; midRanInsideLow |= lowRunning; });

	nestedScheduler.scheduleTask(low, 1, 10);
	nestedScheduler.scheduleTask(high, 2, 100);
	nestedScheduler.scheduleTask(mid, 2, 5);

	nestedScheduler.schedule();

	// the nested tick may only preempt with higher priority tasks
	TEST_ASSERT_EQUALS(highRuns, 1);
	TEST_ASSERT_FALSE(midRanInsideLow);
	TEST_ASSERT_EQUALS(midRuns, 1);
	TEST_ASSERT_EQUALS(lowRuns, 2);
}

void
SchedulerTest::testReadyTaskNotInsertedTwice()
{
	modm::Scheduler scheduler;
	// a priority 0 task stays in the ready list, since it never runs
	TestTask idle;
	TestTask task;
	scheduler.scheduleTask(idle, 1, 0);
	scheduler.scheduleTask(task, 1, 1);

	count = 1;
	// used to loop forever in the ready list insertion on the third call
	for (uint8_t ii = 0; ii < 5; ii++)
		scheduler.schedule();

	TEST_ASSERT_EQUALS(idle.order, 0);
	TEST_ASSERT_EQUALS(task.order, 5);
}
