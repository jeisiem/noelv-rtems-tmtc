#ifndef INCLUDE__SERVICES__TMTC_CHANNEL_H_
#define INCLUDE__SERVICES__TMTC_CHANNEL_H_

#include <rtems.h>

#include "services/tm_descriptor.h"

/**
 * \brief Identifier of the TC message queue.
 */
extern rtems_id tc_message_queue_id;

/**
 * \brief Identifier of the TC reception task.
 */
extern rtems_id tc_rx_task_id;

/**
 * \brief Initializes the TM/TC channel.
 *
 * \return RTEMS_SUCCESSFUL if the channel was initialized correctly or an
 *		 error otherwise.
 */
rtems_status_code tmtc_channel_init(void);

/**
 * \brief Obtains the next value of the sequence counter.
 *
 * Each telemetry packet contains, in its header, a value corresponding to its
 * sequence number. This number will be incremented with each new packet. In
 * order to control the generation of this number, the telemetry channel
 * implements this function that returns, with each call, a new sequence
 * number.
 *
 * \return the next value of the TM counter.
 */
uint16_t tmtc_channel_get_next_tm_count(void);

/**
 * \brief Sends a telemetry through the channel.
 *
 * This function will receive the descriptor of a telemetry packet to be sent
 * as a single parameter. The function must send the frame header, i.e., the
 * 0xBEBABEEF syncword and the number of bytes to be transmitted, followed by
 * the bytes that make up the telemetry packet.
 *
 * \param descriptor the descriptor with the telemetry packet to send.
 *
 * \return RTEMS_SUCCESSFUL if the packet was transmitted successfully or
 *		RTEMS_IO_ERROR otherwise.
 */
rtems_status_code tmtc_channel_send_tm(tm_descriptor_t descriptor);

/**
 * \brief Entry point of the TC reception task.
 *
 * \param ignored Unused RTEMS task argument.
 */
rtems_task tc_rx_task(rtems_task_argument ignored);

#endif // INCLUDE__SERVICES__TMTC_CHANNEL_H_.
