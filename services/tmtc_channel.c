#include <fcntl.h>
#include <rtems.h>
#include <stdio.h>
#include <unistd.h>

#include "services/serialize.h"
#include "services/tc_descriptor.h"
#include "services/tm_descriptor.h"
#include "services/tmtc_channel.h"
#include "services/tmtc_pool.h"

#define TMTC_FRAME_HEADER_SIZE 6
#define TMTC_MAX_PACKET_SIZE 256

rtems_id tc_message_queue_id;
rtems_id tc_rx_task_id;

/**
 * \brief Identifier of the mutex used to control access to the TM channel.
 */
static rtems_id tm_channel_mutex_id;

/**
 * \brief Next telemetry sequence count to be assigned.
 */
static uint16_t tm_count = 0;

/**
 * \brief File descriptor used to perform read and write operations on the
 * UART device.
 */
static int uart_fd;

rtems_status_code tmtc_channel_init(void)
{
	rtems_status_code status;

	/*
	 * Open the UART device using the name registered by the UART driver.
	 * The returned file descriptor will be used later to perform read and
	 * write operations through the POSIX API.
	 */
	uart_fd = open("uart0", O_RDWR);

	if (uart_fd < 0)
	{
		return RTEMS_IO_ERROR;
	}

	// Create the mutex.
	status = rtems_semaphore_create
	(
		rtems_build_name('T', 'M', 'C', 'H'), // Name.
		1, // Initial count.
		RTEMS_BINARY_SEMAPHORE | RTEMS_PRIORITY | RTEMS_PRIORITY_CEILING, // Attribute set.
		8, // Priority ceiling.
		&tm_channel_mutex_id // Identifier.
	);

	return status;
}

uint16_t tmtc_channel_get_next_tm_count(void)
{
	uint16_t ret;
	rtems_status_code status;

	/*
	 * Since the function will be accessed from several locations of the
	 * application and by multiple tasks, defining a critical section that
	 * allows access to the tm_count variable in mutual exclusion will be
	 * necessary. For this purpose, and for simplicity, the same mutex of the
	 * telemetry channel will be used.
	 */

	// P() operation.
	status = rtems_semaphore_obtain
	(
		tm_channel_mutex_id, // Semaphore identifier.
		RTEMS_WAIT, // The task blocks if another task owns the semaphore.
		RTEMS_NO_TIMEOUT // The task blocks indefinitely for the release.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error obtaining the TM channel mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	/*
	 * Critical section. It encompasses the necessary code statements to
	 * guarantee that no two tasks can ever obtain the same telemetry count
	 * value.
	 */
	ret = tm_count;
	tm_count = (tm_count + 1) & 0x3FFF;

	// V() operation.
	status = rtems_semaphore_release(tm_channel_mutex_id);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error releasing the TM channel mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	return ret;
}

/*
 * In its previous version, this function used the low-level primitives
 * implemented during the Device and Interface Programming course to send the
 * characters over the UART. Now, instead, the function will send the data
 * using the write() system call.
 */
rtems_status_code tmtc_channel_send_tm(tm_descriptor_t descriptor)
{
	uint8_t frame_header[TMTC_FRAME_HEADER_SIZE];
	rtems_status_code status;
	ssize_t bytes_written;

	/*
	 * Each frame sent will begin with a syncword that will identify the start
	 * of the packet transfer.
	 */
	frame_header[0] = 0xBE;
	frame_header[1] = 0xBA;
	frame_header[2] = 0xBE;
	frame_header[3] = 0xEF;

	/*
	 * The size field of the header is encoded in big-endian format.
	 */
	serialize_uint16(descriptor.tm_num_bytes, &frame_header[4]);

	/*
	 * The mutex is necessary to ensure that telemetry transfer is always
	 * carried out in full.
	 */

	// P() operation.
	status = rtems_semaphore_obtain
	(
		tm_channel_mutex_id, // Semaphore identifier.
		RTEMS_WAIT, // The task blocks if another task owns the semaphore.
		RTEMS_NO_TIMEOUT // The task blocks indefinitely for the release.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error obtaining the TM channel mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Send the frame header.
	bytes_written = write(uart_fd, frame_header, TMTC_FRAME_HEADER_SIZE);

	if (bytes_written != TMTC_FRAME_HEADER_SIZE)
	{
		status = rtems_semaphore_release(tm_channel_mutex_id);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error releasing the TM channel mutex: %d\n", status);
			rtems_fatal_error_occurred(status);
		}

		tmtc_pool_free(descriptor.p_tm_bytes);

		return RTEMS_IO_ERROR;
	}

	/*
	 * After the header, all the bytes that make up the telemetry packet will
	 * be sent sequentially.
	 */
	bytes_written = write(uart_fd, descriptor.p_tm_bytes,
			descriptor.tm_num_bytes);

	if (bytes_written != descriptor.tm_num_bytes)
	{
		status = rtems_semaphore_release(tm_channel_mutex_id);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error releasing the TM channel mutex: %d\n", status);
			rtems_fatal_error_occurred(status);
		}

		tmtc_pool_free(descriptor.p_tm_bytes);

		return RTEMS_IO_ERROR;
	}

	// V() operation.
	status = rtems_semaphore_release(tm_channel_mutex_id);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error releasing the TM channel mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	/*
	 * Once the sending has been completed, the function shall release the
	 * memory associated with the telemetry descriptor.
	 */
	tmtc_pool_free(descriptor.p_tm_bytes);

	return RTEMS_SUCCESSFUL;
}

rtems_task tc_rx_task(rtems_task_argument ignored)
{
	// Avoid unused parameter warnings.
	(void) ignored;

	while (1)
	{
		rtems_status_code status;
		tc_descriptor_t tc_descriptor;
		uint8_t frame_header[TMTC_FRAME_HEADER_SIZE];
		ssize_t bytes_read;

		tc_descriptor.p_tc_bytes = NULL;
		tc_descriptor.tc_num_bytes = 0;

		// Allocate a new block from the pool to store the telecommand.
		tc_descriptor.p_tc_bytes = tmtc_pool_alloc();

		if (tc_descriptor.p_tc_bytes == NULL)
		{
			printf("Error allocating memory for the received telecommand.\n");
			rtems_fatal_error_occurred(1);
		}

		/*
		 * Read the frame header. The task blocks waiting to receive the first
		 * 6 bytes that form the frame in which the telecommand is
		 * encapsulated.
		 */
		bytes_read = read(uart_fd, frame_header, TMTC_FRAME_HEADER_SIZE);

		if (bytes_read != TMTC_FRAME_HEADER_SIZE)
		{
			printf("Error reading the TC frame header.\n");

			tmtc_pool_free(tc_descriptor.p_tc_bytes);

			rtems_fatal_error_occurred(RTEMS_IO_ERROR);
		}

		/*
		 * Check the syncword that identifies the start of the packet transfer.
		 */
		if
		(
			frame_header[0] != 0xBE ||
			frame_header[1] != 0xBA ||
			frame_header[2] != 0xBE ||
			frame_header[3] != 0xEF
		)
		{
			printf("Error receiving the TC frame. Invalid syncword.\n");

			tmtc_pool_free(tc_descriptor.p_tc_bytes);

			rtems_fatal_error_occurred(RTEMS_IO_ERROR);
		}

		/*
		 * Deserialize the size field. The size field of the header is encoded
		 * in big-endian format.
		 */
		tc_descriptor.tc_num_bytes =
			(((uint16_t) frame_header[4]) << 8) |
			((uint16_t) frame_header[5]);

		if (tc_descriptor.tc_num_bytes == 0 ||
				tc_descriptor.tc_num_bytes > TMTC_MAX_PACKET_SIZE)
		{
			printf("Error receiving the TC frame. Invalid telecommand size.\n");

			tmtc_pool_free(tc_descriptor.p_tc_bytes);

			rtems_fatal_error_occurred(RTEMS_IO_ERROR);
		}

		/*
		 * Read the telecommand and store it into the descriptor.
		 */
		bytes_read = read(uart_fd, tc_descriptor.p_tc_bytes,
				tc_descriptor.tc_num_bytes);

		if (bytes_read != tc_descriptor.tc_num_bytes)
		{
			printf("Error reading the telecommand bytes.\n");

			tmtc_pool_free(tc_descriptor.p_tc_bytes);

			rtems_fatal_error_occurred(RTEMS_IO_ERROR);
		}

		/*
		 * Deliver the telecommand through the message queue.
		 */
		status = rtems_message_queue_send
		(
			tc_message_queue_id, // Message queue identifier.
			&tc_descriptor, // Address of buffer from which to copy the message.
			sizeof(tc_descriptor_t) // Size of the data to be sent.
		);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error sending the TC descriptor through the TC message "
					"queue: %d\n",
				   status);

			/*
			 * The message has not been sent, so the task still owns the block.
			 */
			tmtc_pool_free(tc_descriptor.p_tc_bytes);

			rtems_fatal_error_occurred(status);
		}

		/*
		 * The descriptor has been moved to the manager task. It cannot be used
		 * beyond this point.
		 */
	}
}

