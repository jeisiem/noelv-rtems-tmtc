#include <rtems.h>
#include <stdio.h>
#include <stdlib.h>

#include "drivers/riscv_gpio.h"
#include "services/ccsds_pus_format.h"
#include "services/delay.h"
#include "services/epd_pus_tmtc.h"
#include "services/sdp.h"
#include "services/tc_descriptor.h"
#include "services/tm_descriptor.h"
#include "services/tmtc_channel.h"
#include "services/tmtc_pool.h"
#include "tasks/housekeeping.h"

#define HK_INITIAL_INTERVAL 10

/*
 * Integers used to control the number of iterations after which the
 * housekeeping telemetry will be generated.
 */
uint16_t interval = HK_INITIAL_INTERVAL;
uint16_t interval_control = 0;

// Identifier of the housekeeping task's message queue.
rtems_id hk_message_queue_id;

// This variable stores the random seed.
static unsigned int seed;

void init_housekeeping(void)
{
	// Initialize the random seed with a default value.
	seed = 0;
}

void do_housekeeping(void)
{
	uint8_t i;
	uint8_t value;
	uint8_t hk_parameter[SDP_NUM_PARAMETERS];

	tm_descriptor_t tm_descriptor;
	rtems_status_code status;

	// Store the sampled values into the System Data Pool.

	/*
	 * As already mentioned, the first 4 values will correspond to the state
	 * of the 4 switches of the simulated board.
	 */
	for (i = 0; i < 4; i++)
	{
		value = read_switch(i);
		sdp_set_parameter(i, value);
	}

	/*
	 * The remaining values will be obtained using the random number generator
	 * function rand_r().
	 */
	for (i = 4; i < SDP_NUM_PARAMETERS; i++)
	{
		value = rand_r(&seed) % 21 + 90;
		sdp_set_parameter(i, value);
	}

	interval_control++;

	// Generate telemetry every "interval" iterations.
	if (interval_control == interval)
	{
		/*
		 * The function must first retrieve the current values of the
		 * SDP_NUM_PARAMETERS parameters from the System Data Pool by calling
		 * sdp_get_parameter() for each index and storing them into a local
		 * uint8_t array.
		 */
		for (i = 0; i < SDP_NUM_PARAMETERS; i++)
		{
			hk_parameter[i] = sdp_get_parameter(i);
		}

		tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
		tm_descriptor.tm_num_bytes = 0;

		if (tm_descriptor.p_tm_bytes == NULL)
		{
			printf("Error allocating memory for the housekeeping telemetry."
					"\n");
			rtems_fatal_error_occurred(1);
		}

		epd_pus_build_tm_3_25_sid0
		(
			&tm_descriptor,
			tmtc_channel_get_next_tm_count(),
			hk_parameter,
			SDP_NUM_PARAMETERS
		);

		/*
		 * The resulting telemetry packet shall be sent through the UART using
		 * the tm_channel_send_tm() function.
		 */
		status = tmtc_channel_send_tm(tm_descriptor);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error sending the housekeeping telemetry: %d\n", status);
			rtems_fatal_error_occurred(status);
		}

		/*
		 * The TM descriptor has been moved to tm_channel_send_tm().
		 * It cannot be used beyond this point.
		 */

		interval_control = 0;
	}
}

rtems_task housekeeping_task(rtems_task_argument ignored)
{
	// Avoid unused parameter warnings.
	(void) ignored;

	rtems_interval ticks_per_second = 0;
	rtems_interval next_activation_time = 0;

	rtems_status_code status;

	init_housekeeping();

	ticks_per_second = rtems_clock_get_ticks_per_second();
	next_activation_time = rtems_clock_get_ticks_since_boot();

	while (1)
	{
		tc_descriptor_t tc_descriptor;
		size_t size;

		/*
		 * Check if there is a telecommand for the housekeeping task. The
		 * receive operation is non-blocking so that the task can continue
		 * with its periodic housekeeping operation if the queue is empty.
		 */
		status = rtems_message_queue_receive
		(
			hk_message_queue_id, // Message queue identifier.
			&tc_descriptor, // Memory address where to copy the message.
			&size, // Address where the size in bytes of the message is stored.
			RTEMS_NO_WAIT, // The task does not block if the queue is empty.
			0 // No timeout.
		);

		if (status == RTEMS_SUCCESSFUL)
		{
			struct ccsds_pus_tmtc_packet_header tc_packet_header;
			struct ccsds_pus_tc_df_header tc_df_header;
			uint16_t tc_packet_err_ctrl;

			tm_descriptor_t tm_descriptor;

			uint8_t sid;
			uint16_t new_interval;

			if (size != sizeof(tc_descriptor_t))
			{
				printf("Error receiving the housekeeping TC descriptor. Invalid "
						"descriptor size.\n");
				rtems_fatal_error_occurred(1);
			}

			// Decode the telecommand.
			ccsds_pus_tc_get_fields
			(
				tc_descriptor.p_tc_bytes,
				&tc_packet_header,
				&tc_df_header,
				&tc_packet_err_ctrl
			);

			/*
			 * TC[3,31] application data:
			 * byte 10	  -> housekeeping structure ID
			 * bytes 11..12 -> new housekeeping interval.
			 */
			sid = tc_descriptor.p_tc_bytes[10];

			new_interval =
				(((uint16_t) tc_descriptor.p_tc_bytes[11]) << 8) |
				((uint16_t) tc_descriptor.p_tc_bytes[12]);

			// Check SID.
			if (sid == 0)
			{
				// Update interval with the new housekeeping interval.
				interval = new_interval;

				// Clear current interval control.
				interval_control = 0;

				// Generate TM[1,7].
				tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
				tm_descriptor.tm_num_bytes = 0;

				if (tm_descriptor.p_tm_bytes == NULL)
				{
					printf("Error allocating memory for the TM[1,7] telemetry."
							"\n");
					rtems_fatal_error_occurred(1);
				}

				epd_pus_build_tm_1_7
				(
					&tm_descriptor,
					tmtc_channel_get_next_tm_count(),
					tc_packet_header.packet_id,
					tc_packet_header.packet_seq_ctrl
				);

				status = tmtc_channel_send_tm(tm_descriptor);

				if (status != RTEMS_SUCCESSFUL)
				{
					printf("Error sending the TM[1,7] telemetry: %d\n",
							status);
					rtems_fatal_error_occurred(status);
				}

				/*
				 * The TM descriptor has been moved to tm_channel_send_tm().
				 * It cannot be used beyond this point.
				 */
			}
			else
			{
				// Wrong SID.

				// Generate TM[1,8].
				tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
				tm_descriptor.tm_num_bytes = 0;

				if (tm_descriptor.p_tm_bytes == NULL)
				{
					printf("Error allocating memory for the TM[1,8] telemetry."
							"\n");
					rtems_fatal_error_occurred(1);
				}

				epd_pus_build_tm_1_8
				(
					&tm_descriptor,
					tmtc_channel_get_next_tm_count(),
					tc_packet_header.packet_id,
					tc_packet_header.packet_seq_ctrl
				);

				status = tmtc_channel_send_tm(tm_descriptor);

				if (status != RTEMS_SUCCESSFUL)
				{
					printf("Error sending the TM[1,8] telemetry: %d\n",
							status);
					rtems_fatal_error_occurred(status);
				}

				/*
				 * The TM descriptor has been moved to tm_channel_send_tm().
				 * It cannot be used beyond this point.
				 */
			}

			/*
			 * The housekeeping task has finished processing the telecommand,
			 * so the TC memory block can now be released.
			 */
			tmtc_pool_free(tc_descriptor.p_tc_bytes);
		}

		else if (status != RTEMS_UNSATISFIED)
		{
			printf("Error receiving from the housekeeping message queue: %d\n",
					status);
			rtems_fatal_error_occurred(status);
		}

		do_housekeeping();

		// Schedule the next activation from the absolute periodic timeline.
		next_activation_time += ticks_per_second;
		task_delay_until(next_activation_time);
	}
}
