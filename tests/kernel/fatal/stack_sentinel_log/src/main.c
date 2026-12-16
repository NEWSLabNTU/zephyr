/*
 * Copyright The Zephyr Project Contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * A thread overflows its stack, which the stack sentinel catches in
 * do_swap() with the scheduler lock held. With deferred logging the fatal
 * error report must still reach the console and name the thread.
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define STACKSIZE          4096
#define OVERFLOW_STACKSIZE (STACKSIZE / 2)

/*
 * The thread runs on the upper half of this stack, so that what it writes
 * past its own end lands in the lower half and corrupts nothing else.
 */
static K_THREAD_STACK_DEFINE(alt_stack, STACKSIZE);
static k_thread_stack_t *overflow_stack = alt_stack + (STACKSIZE - OVERFLOW_STACKSIZE);
static struct k_thread overflow_thread;

static __no_optimization void blow_up_stack(void)
{
	char buf[OVERFLOW_STACKSIZE];

	(void)memset(buf, 0xbb, sizeof(buf));
}

static void overflower(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	blow_up_stack();

	/* The sentinel is checked on the context switch */
	k_yield();
}

int main(void)
{
	k_tid_t tid =
		k_thread_create(&overflow_thread, overflow_stack, OVERFLOW_STACKSIZE, overflower,
				NULL, NULL, NULL, K_PRIO_PREEMPT(5), 0, K_FOREVER);

	k_thread_name_set(tid, "overflower");
	k_thread_start(tid);
	(void)k_thread_join(tid, K_FOREVER);

	printk("The overflow was not caught\n");

	return 0;
}
