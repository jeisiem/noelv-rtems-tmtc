#ifndef __RTEMS_CONFIG_H__
#define __RTEMS_CONFIG_H__

#include <rtems.h>

#include "drivers/uart_driver.h"
#include "services/tc_descriptor.h"

/**
 * \brief RTEMS initial task only in charge of application software
 * initialization.
 *
 * When the initialization is finished, it eliminates itself from the system to
 * give way to the rest of the tasks. The Init task is executed with the
 * highest priority level by default. This allows the task to run continuously
 * without being preempted, as it creates the rest of the tasks.
 *
 * \param ignored Unused RTEMS task argument.
 */
rtems_task Init(rtems_task_argument ignored);

// Required drivers.
#define CONFIGURE_APPLICATION_NEEDS_CLOCK_DRIVER

/*
 * The UART is used by the TM/TC channel, so the RTEMS console driver is
 * disabled.
 */
#define CONFIGURE_APPLICATION_DOES_NOT_NEED_CONSOLE_DRIVER

// Default value of microseconds per tick.
#define CONFIGURE_MICROSECONDS_PER_TICK (10000)

// RTEMS resources.
#define CONFIGURE_MAXIMUM_FILE_DESCRIPTORS (4)
#define CONFIGURE_MAXIMUM_MESSAGE_QUEUES (2)
#define CONFIGURE_MAXIMUM_SEMAPHORES (3)
#define CONFIGURE_MAXIMUM_TASKS (4)

// Total amount of memory the system must reserve to store the message queues.
#define CONFIGURE_MESSAGE_BUFFER_MEMORY \
	(CONFIGURE_MESSAGE_BUFFERS_FOR_QUEUE(10, sizeof(tc_descriptor_t)) + \
	CONFIGURE_MESSAGE_BUFFERS_FOR_QUEUE(5, sizeof(tc_descriptor_t)))

// Register the UART driver into the device driver table.
#define CONFIGURE_APPLICATION_EXTRA_DRIVERS { \
	.initialization_entry = riscv_uart_driver_initialize, \
	.open_entry = riscv_uart_driver_open, \
	.close_entry = riscv_uart_driver_close, \
	.read_entry = riscv_uart_driver_read, \
	.write_entry = riscv_uart_driver_write, \
	.control_entry = NULL \
}

// Ensure that the default initialization table is defined.
#define CONFIGURE_RTEMS_INIT_TASKS_TABLE

// Generate the RTEMS configuration data from the previous CONFIGURE_* macros.
#define CONFIGURE_INIT

// Include RTEMS configuration definitions.
#include <rtems/confdefs.h>

#endif // __RTEMS_CONFIG_H__.
