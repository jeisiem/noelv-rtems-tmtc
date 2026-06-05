#include <rtems.h>
#include <stdio.h>

#include "services/ccsds_pus_format.h"
#include "services/crc.h"
#include "services/epd_pus_tmtc.h"
#include "services/tc_descriptor.h"
#include "services/tm_descriptor.h"
#include "services/tmtc_channel.h"
#include "services/tmtc_pool.h"
#include "tasks/housekeeping.h"
#include "tasks/manager.h"

rtems_id manager_task_id;

/**
 * \brief Validates a telecommand and generates the corresponding acceptance
 *		or rejection telemetry.
 *
 * The function does not release the telecommand descriptor. Ownership remains
 * in the caller regardless of whether the telecommand is accepted or rejected.
 *
 * \param tc_descriptor pointer to the telecommand descriptor to validate.
 *
 * \return 1 if the telecommand is accepted, 0 otherwise.
 */
uint8_t accept_tc(tc_descriptor_t * tc_descriptor)
{
	uint8_t ret = 1;
	rtems_status_code status;

	struct ccsds_pus_tmtc_packet_header tc_packet_header;
	struct ccsds_pus_tc_df_header tc_df_header;
	uint16_t tc_packet_err_ctrl;

	// Deserialize primary fields.
	ccsds_pus_tc_get_fields
	(
		tc_descriptor->p_tc_bytes,
		&tc_packet_header,
		&tc_df_header,
		&tc_packet_err_ctrl
	);

	/*
	 * Calculate CRC with nbytes - 2, since the vector also stores the Packet
	 * Error Control field.
	 */
	uint16_t crc_value = cal_crc_16(tc_descriptor->p_tc_bytes,
			tc_descriptor->tc_num_bytes - 2);

	// Generate the corresponding acceptance or rejection telemetry packet.

	/*
	 * Compare the value of the calculated CRC with the Packet Error Control
	 * field of the telecommand.
	 */
	if (crc_value != tc_packet_err_ctrl)
	{
		// Generate TM[1,2] - Reject Incorrect CRC.

		tm_descriptor_t tm_descriptor;

		tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
		tm_descriptor.tm_num_bytes = 0;

		if (tm_descriptor.p_tm_bytes == NULL)
		{
			printf("Error allocating memory for the TM[1,2] CRC error "
					"telemetry.\n");
			rtems_fatal_error_occurred(1);
		}

		epd_pus_build_tm_1_2_crc_error
		(
			&tm_descriptor,
			tmtc_channel_get_next_tm_count(),
			tc_packet_header.packet_id,
			tc_packet_header.packet_seq_ctrl,
			tc_packet_err_ctrl,
			crc_value
		);

		status = tmtc_channel_send_tm(tm_descriptor);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error sending the TM[1,2] CRC error telemetry.\n");
			rtems_fatal_error_occurred(status);
		}

		// The TM descriptor should not be used beyond this point.

		ret = 0;
	}

	if (ret == 1)
	{
		// If this point is reached, the TC CRC is valid.

		tm_descriptor_t tm_descriptor;

		switch (tc_df_header.type)
		{
			case 17:

				// Check if the TC is TC[17,1]. Otherwise, send TM[1,2].
				if (tc_df_header.subtype != 1)
				{
					// Generate TM[1,2] - Reject Illegal subtype.

					tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
					tm_descriptor.tm_num_bytes = 0;

					if (tm_descriptor.p_tm_bytes == NULL)
					{
						printf("Error allocating memory for the TM[1,2] illegal"
								" subtype telemetry.\n");
						rtems_fatal_error_occurred(1);
					}

					epd_pus_build_tm_1_2_illegal_subtype
					(
						&tm_descriptor,
						tmtc_channel_get_next_tm_count(),
						tc_packet_header.packet_id,
						tc_packet_header.packet_seq_ctrl
					);

					status = tmtc_channel_send_tm(tm_descriptor);

					if (status != RTEMS_SUCCESSFUL)
					{
						printf("Error sending the TM[1,2] illegal subtype "
								"telemetry.\n");
						rtems_fatal_error_occurred(status);
					}

					// The TM descriptor should not be used beyond this point.

					ret = 0;
				}

				break;

			case 3:

				// Check if the TC is TC[3,31]. Otherwise, send TM[1,2].
				if (tc_df_header.subtype != 31)
				{
					// Generate TM[1,2] - Reject Illegal subtype.

					tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
					tm_descriptor.tm_num_bytes = 0;

					if (tm_descriptor.p_tm_bytes == NULL)
					{
						printf("Error allocating memory for the TM[1,2] illegal "
								"subtype telemetry.\n");
						rtems_fatal_error_occurred(1);
					}

					epd_pus_build_tm_1_2_illegal_subtype
					(
						&tm_descriptor,
						tmtc_channel_get_next_tm_count(),
						tc_packet_header.packet_id,
						tc_packet_header.packet_seq_ctrl
					);

					status = tmtc_channel_send_tm(tm_descriptor);

					if (status != RTEMS_SUCCESSFUL)
					{
						printf("Error sending the TM[1,2] illegal subtype "
								"telemetry.\n");
						rtems_fatal_error_occurred(status);
					}

					// The TM descriptor should not be used beyond this point.

					ret = 0;
				}

				break;

			default:

				// Generate TM[1,2] - Reject Illegal type.

				tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
				tm_descriptor.tm_num_bytes = 0;

				if (tm_descriptor.p_tm_bytes == NULL)
				{
					printf("Error allocating memory for the TM[1,2] illegal "
							"type telemetry.\n");
					rtems_fatal_error_occurred(1);
				}

				epd_pus_build_tm_1_2_illegal_type
				(
					&tm_descriptor,
					tmtc_channel_get_next_tm_count(),
					tc_packet_header.packet_id,
					tc_packet_header.packet_seq_ctrl
				);

				status = tmtc_channel_send_tm(tm_descriptor);

				if (status != RTEMS_SUCCESSFUL)
				{
					printf("Error sending the TM[1,2] illegal type telemetry."
							"\n");
					rtems_fatal_error_occurred(status);
				}

				// The TM descriptor should not be used beyond this point.

				ret = 0;

				break;
		}
	}

	// Generate acceptance telemetry if no rejection condition was found.
	if (ret == 1)
	{
		// If this point is reached, the TC was not rejected.

		tm_descriptor_t tm_descriptor;

		// Generate TM[1,1] - Accept.

		tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
		tm_descriptor.tm_num_bytes = 0;

		if (tm_descriptor.p_tm_bytes == NULL)
		{
			printf("Error allocating memory for the TM[1,1] acceptance "
					"telemetry.\n");
			rtems_fatal_error_occurred(1);
		}

		epd_pus_build_tm_1_1
		(
			&tm_descriptor,
			tmtc_channel_get_next_tm_count(),
			tc_packet_header.packet_id,
			tc_packet_header.packet_seq_ctrl
		);

		status = tmtc_channel_send_tm(tm_descriptor);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error sending the TM[1,1] acceptance telemetry.\n");
			rtems_fatal_error_occurred(status);
		}

		// The TM descriptor should not be used beyond this point.
	}

	return ret;
}

rtems_task manager_task(rtems_task_argument ignored)
{
	// Avoid unused parameter warnings.
	(void) ignored;

	while (1)
	{
		rtems_status_code status;
		tc_descriptor_t tc_descriptor;
		size_t size;

		// Receive the next TC descriptor from the queue.
		status = rtems_message_queue_receive
		(
			tc_message_queue_id, // Message queue identifier.
			&tc_descriptor, // Memory address where to copy the message.
			&size, // Address where the size in bytes of the message is stored.
			RTEMS_WAIT, // The task blocks and waits if the queue is empty.
			RTEMS_NO_TIMEOUT // The task blocks and waits indefinitely.
		);

		if (status != RTEMS_SUCCESSFUL)
		{
			printf("Error receiving the TC descriptor from the TC message "
					"queue: %d\n", status);
			rtems_fatal_error_occurred(status);
		}

		if (size != sizeof(tc_descriptor_t))
		{
			printf("Error receiving the TC descriptor. Invalid descriptor "
					"size.\n");
			rtems_fatal_error_occurred(1);
		}

		// Check whether the TC shall be accepted.
		uint8_t tc_accepted = accept_tc(&tc_descriptor);

		if (tc_accepted == 1)
		{
			// The TC has been accepted.

			struct ccsds_pus_tmtc_packet_header tc_packet_header;
			struct ccsds_pus_tc_df_header tc_df_header;
			uint16_t tc_packet_err_ctrl;

			ccsds_pus_tc_get_fields
			(
				tc_descriptor.p_tc_bytes,
				&tc_packet_header,
				&tc_df_header,
				&tc_packet_err_ctrl
			);

			if (tc_df_header.type == 3 && tc_df_header.subtype == 31)
			{
				// Deliver the TC to the housekeeping task.
				status = rtems_message_queue_send
				(
					hk_message_queue_id, // Message queue identifier.
					&tc_descriptor, // Address of the message to be copied.
					sizeof(tc_descriptor_t) // Size of the message.
				);

				if (status != RTEMS_SUCCESSFUL)
				{
					printf("Error sending the TC descriptor to the housekeeping "
							"task.\n");

					/*
					 * The message has not been sent, so the manager task still
					 * owns the memory block.
					 */
					tmtc_pool_free(tc_descriptor.p_tc_bytes);

					rtems_fatal_error_occurred(status);
				}

				/*
				 * The descriptor has been moved to the housekeeping task.
				 * It cannot be used beyond this point.
				 */
			}
			else
			{
				// Generate TM[17,2].

				tm_descriptor_t tm_descriptor;

				tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
				tm_descriptor.tm_num_bytes = 0;

				if (tm_descriptor.p_tm_bytes == NULL)
				{
					printf("Error allocating memory for the TM[17,2] "
							"telemetry.\n");
					rtems_fatal_error_occurred(1);
				}

				epd_pus_build_tm_17_2(&tm_descriptor,
						tmtc_channel_get_next_tm_count());

				status = tmtc_channel_send_tm(tm_descriptor);

				if (status != RTEMS_SUCCESSFUL)
				{
					printf("Error sending the TM[17,2] telemetry.\n");
					rtems_fatal_error_occurred(status);
				}

				// The TM descriptor should not be used beyond this point.

				// Generate TM[1,7].

				tm_descriptor.p_tm_bytes = tmtc_pool_alloc();
				tm_descriptor.tm_num_bytes = 0;

				if (tm_descriptor.p_tm_bytes == NULL)
				{
					printf("Error allocating memory for the TM[1,7] "
							"telemetry.\n");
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
					printf("Error sending the TM[1,7] telemetry.\n");
					rtems_fatal_error_occurred(status);
				}

				// The TM descriptor should not be used beyond this point.

				/*
				 * The TC[17,1] has been directly executed by the manager task,
				 * so the TC memory block can now be released.
				 */
				tmtc_pool_free(tc_descriptor.p_tc_bytes);
			}
		}
		else
		{
			/*
			 * The TC was not accepted, so nothing further has to be done.
			 * The rejection telemetry has already been generated by
			 * accept_tc().
			 */
			tmtc_pool_free(tc_descriptor.p_tc_bytes);
		}
	}
}
