#include <rtems.h>
#include <stdio.h>
#include <string.h>

#include "services/tc_descriptor.h"
#include "services/tmtc_channel.h"
#include "services/tmtc_pool.h"
#include "tasks/emu_tc_rx.h"

rtems_id emu_tc_rx_task_id;

/**
 * \brief TC[17,1] with valid CRC and sequence number 0x0000.
 *
 * The execution of this telecommand should cause the generation of a
 * TM[1,1] telemetry packet upon acceptance, a TM[17,2] telemetry packet
 * in response to the connection test request, and a TM[1,7] telemetry
 * packet to indicate that the telecommand has been successfully executed.
 */
const static uint8_t test_tc_17_1[] =
{
	0x1B, 0x2C, 0xC0, 0x00, 0x00, 0x05,
	0x19, 0x11, 0x01, 0x78, 0xE4, 0xEC
};

/**
 * \brief TC[20,1] with invalid CRC and sequence number 0x0001.
 *
 * Execution of this telecommand should result in generating a single
 * "Incorrect CRC" TM[1,2] reject telemetry packet.
 */
const static uint8_t test_tc_with_crc_error[] =
{
	0x1B, 0x2C, 0xC0, 0x01, 0x00, 0x09,
	0x19, 0x14, 0x01, 0x78, 0x00, 0x01,
	0x00, 0x00, 0x6E, 0xCF
};

/**
 * \brief TC[20,3] with valid CRC and sequence number 0x0002.
 *
 * Execution of this telecommand should result in generating a single
 * "Illegal service type" reject telemetry packet TM[1,2].
 */
const static uint8_t test_tc_illegal_type[] =
{
	0x1B, 0x2C, 0xC0, 0x02, 0x00, 0x11,
	0x19, 0x14, 0x03, 0x78, 0x00, 0x01,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0xAA, 0x7E, 0xAA
};

/**
 * \brief TC[3,6] with valid CRC and sequence number 0x0003.
 *
 * The execution of this telecommand should result in generating a single
 * "Illegal service subtype" TM[1,2] reject telemetry packet.
 */
const static uint8_t test_tc_illegal_subtype[] =
{
	0x1B, 0x2C, 0xC0, 0x03, 0x00, 0x05,
	0x19, 0x03, 0x06, 0x78, 0x88, 0xFA
};

/**
 * \brief TC[3,31] with valid CRC and sequence number 0x0004.
 *
 * The telecommand sets the housekeeping report generation period of
 * SID 0 to 20 seconds. The execution of this telecommand shall cause
 * the generation of a TM[1,1] telemetry packet upon acceptance and a
 * TM[1,7] telemetry packet to indicate that the telecommand has been
 * successfully executed by the housekeeping task.
 */
const static uint8_t test_tc_3_31[] =
{
	0x1B, 0x2C, 0xC0, 0x04, 0x00, 0x08,
	0x19, 0x03, 0x1F, 0x78, 0x00, 0x00,
	0x14, 0xDA, 0xFC
};

/**
 * \brief TC[3,31] with valid CRC and sequence number 0x0005.
 *
 * This second TC[3,31] telecommand attempts to set the housekeeping
 * report generation period of the invalid SID 2. The execution of this
 * telecommand should cause the generation of a TM[1,1] telemetry packet
 * upon acceptance and a TM[1,8] telemetry packet to indicate the
 * housekeeping task failed to execute the telecommand.
 */
const static uint8_t test_tc_3_31_invalid_sid[] =
{
	0x1B, 0x2C, 0xC0, 0x05, 0x00, 0x08,
	0x19, 0x03, 0x1F, 0x78, 0x02, 0x00,
	0x20, 0xAD, 0x0E
};

/**
 * \brief Allocates a memory block, copies a test telecommand into it and
 *		sends the corresponding descriptor through the TC message queue.
 *
 * \param p_tc_bytes pointer to the test telecommand bytes to copy.
 * \param tc_num_bytes number of bytes in the test telecommand.
 */
static void send_test_tc(const uint8_t * p_tc_bytes, uint16_t tc_num_bytes)
{
	rtems_status_code status;
	tc_descriptor_t tc_descriptor;

	tc_descriptor.p_tc_bytes = NULL;
	tc_descriptor.tc_num_bytes = 0;

	/*
	 * Allocate the memory block and store its address into the descriptor
	 * pointer to the allocated memory.
	 */
	tc_descriptor.p_tc_bytes = tmtc_pool_alloc();

	if (tc_descriptor.p_tc_bytes == NULL)
	{
		printf("Error: No free blocks in the pool left to allocate.\n");
		rtems_fatal_error_occurred(1);
	}

	// Copy the test TC into the memory block.
	memcpy(tc_descriptor.p_tc_bytes, p_tc_bytes, tc_num_bytes);
	tc_descriptor.tc_num_bytes = tc_num_bytes;

	// Send tc_descriptor through the message queue.
	status = rtems_message_queue_send
	(
		tc_message_queue_id, // Message queue identifier.
		&tc_descriptor, // Address of buffer from which to copy the message.
		sizeof(tc_descriptor_t) // Size of the data to be sent.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error sending the TC descriptor through the message queue: "
				"%d\n", status);

		/*
		 * The message has not been sent, so the task still owns the block.
		 */
		tmtc_pool_free(tc_descriptor.p_tc_bytes);

		rtems_fatal_error_occurred(status);
	}

	/*
	 * According to the chosen design pattern, the task, once it sends the
	 * message, no longer "owns" the reserved memory block. The block's memory
	 * address has been copied into the message queue buffer and, therefore,
	 * cannot be safely used again within the task.
	 */
}

rtems_task emu_tc_rx_task(rtems_task_argument ignored)
{
	rtems_status_code status;

	// Avoid unused parameter warnings.
	(void) ignored;

	send_test_tc(test_tc_17_1, 12);
	send_test_tc(test_tc_with_crc_error, 16);
	send_test_tc(test_tc_illegal_type, 24);
	send_test_tc(test_tc_illegal_subtype, 12);
	send_test_tc(test_tc_3_31, 15);
	send_test_tc(test_tc_3_31_invalid_sid, 15);

	status = rtems_task_delete(RTEMS_SELF);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error deleting the TC reception emulator task: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	/*
	 * Execution should not reach this point.
	 */
	printf("Error: execution continued after deleting the TC reception "
			"emulator task.\n");
	rtems_shutdown_executive(1);
}
