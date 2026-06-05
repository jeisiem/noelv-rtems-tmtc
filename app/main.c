#include <rtems.h>
#include <stdio.h>

#include "drivers/riscv_gpio.h"
#include "rtems_config.h"
#include "services/sdp.h"
#include "services/tc_descriptor.h"
#include "services/tmtc_channel.h"
#include "services/tmtc_pool.h"
#include "tasks/housekeeping.h"
#include "tasks/manager.h"

// Global variable that stores the housekeeping task identifier.
rtems_id housekeeping_task_id;

rtems_task Init(rtems_task_argument ignored)
{
	// Avoid unused parameter warnings.
	(void) ignored;

	// Status code of a routine.
	rtems_status_code status;

	// Initialize low-level services before the tasks start their execution.
	gpio_init(); // General-Purpose Input/Output controller.
	sdp_init(); // System Data Pool.

	// Initialize the TM/TC pool internal static structures.
	status = tmtc_pool_init();

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error initializing the TM/TC pool: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Initialize the TM/TC channel.
	status = tmtc_channel_init();

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error initializing the TM/TC channel: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Create the TC message queue.
	status = rtems_message_queue_create
	(
		rtems_build_name('T', 'C', 'M', 'Q'), // Name.
		10, // Maximum number of messages that can be stored.
		sizeof(tc_descriptor_t), // Maximum size, in bytes, of each message.
		RTEMS_FIFO, // Discipline.
		&tc_message_queue_id // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error creating TC message queue: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Create the housekeeping message queue.
	status = rtems_message_queue_create
	(
		rtems_build_name('H', 'K', 'M', 'Q'), // Name.
		5, // Maximum number of messages that can be stored.
		sizeof(tc_descriptor_t), // Maximum size, in bytes, of each message.
		RTEMS_FIFO, // Discipline.
		&hk_message_queue_id // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error creating the housekeeping message queue: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Create the housekeeping task.
	status = rtems_task_create
	(
		rtems_build_name('H', 'K', 'T', 'K'), // Name.
		10, // Priority.
		RTEMS_MINIMUM_STACK_SIZE, // Stack size.
		RTEMS_DEFAULT_MODES, // Initial modes.
		RTEMS_DEFAULT_ATTRIBUTES, // Initial attributes.
		&housekeeping_task_id // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error creating the housekeeping task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Create the manager task.
	status = rtems_task_create
	(
		rtems_build_name('M', 'G', 'T', 'K'), // Name.
		8, // Priority.
		RTEMS_MINIMUM_STACK_SIZE, // Stack size.
		RTEMS_DEFAULT_MODES, // Initial modes.
		RTEMS_DEFAULT_ATTRIBUTES, // Initial attributes.
		&manager_task_id // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error creating the manager task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Create the TC reception task.
	status = rtems_task_create
	(
		rtems_build_name('T', 'C', 'R', 'X'), // Name.
		5, // Priority.
		RTEMS_MINIMUM_STACK_SIZE, // Stack size.
		RTEMS_DEFAULT_MODES, // Initial modes.
		RTEMS_DEFAULT_ATTRIBUTES, // Initial attributes.
		&tc_rx_task_id // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error creating the TC reception task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Start the housekeeping task.
	status = rtems_task_start
	(
		housekeeping_task_id, // Task to start.
		housekeeping_task, // Function executed by the task.
		0 // Value that it receives as an argument.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error starting the housekeeping task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Start the manager task.
	status = rtems_task_start
	(
		manager_task_id, // Task to start.
		manager_task, // Function executed by the task.
		0 // Value that it receives as an argument.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error starting the manager task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Start the TC reception task.
	status = rtems_task_start
	(
		tc_rx_task_id, // Task to start.
		tc_rx_task, // Function executed by the task.
		0 // Value that it receives as an argument.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error starting the TC reception task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	printf("Application tasks created and started successfully!\n");

	// The initial task deletes itself from the system.
	rtems_task_delete(RTEMS_SELF);
}
