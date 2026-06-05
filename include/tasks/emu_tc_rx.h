#ifndef INCLUDE__TASKS__EMU_TC_RX_H_
#define INCLUDE__TASKS__EMU_TC_RX_H_

#include <rtems.h>

/**
 * \brief Identifier of the TC reception task.
 */
extern rtems_id emu_tc_rx_task_id;

/**
 * \brief Entry point of the TC reception task.
 *
 * This task emulates the reception of six telecommands with fixed content and
 * send them through the message queue. To do so, it must allocate a block of
 * memory from the pool to store the telecommand's bytes.
 *
 * After queuing them in the message queue, the task will delete itself from
 * the system to enable the execution of the manager and housekeeping tasks.
 *
 * \param ignored Unused RTEMS task argument.
 */
rtems_task emu_tc_rx_task(rtems_task_argument ignored);

#endif // INCLUDE__TASKS__EMU_TC_RX_H_.
