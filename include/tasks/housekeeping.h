#ifndef INCLUDE__TASKS__HOUSEKEEPING_H_
#define INCLUDE__TASKS__HOUSEKEEPING_H_

#include <rtems.h>

/**
 * \brief Initializes the housekeeping service.
 *
 * This function sets the initial value of the pseudo-random seed used to
 * emulate the sampling of mission parameter values. It must be called only
 * once, at the beginning of the housekeeping task execution.
 */
void init_housekeeping(void);

/**
 * \brief Performs one housekeeping cycle.
 *
 * This function executes the main operation of the housekeeping task for one
 * activation. First, it emulates the collection of mission parameter values
 * and stores the sampled values into the System Data Pool. Then, it generates
 * the corresponding housekeeping telemetry packet with the current parameter
 * values.
 */
void do_housekeeping(void);

/**
 * \brief Entry point of the housekeeping task.
 *
 * This task performs a periodic sampling of a set of mission parameter values,
 * such as the battery voltage, the temperature of the different components, or
 * the status of various mission-specific sensors. These parameter values are
 * stored in a centralized repository known as the System Data Pool (SDP), a
 * common design pattern in satellite on-board software. The sampling period is
 * itself a mission parameter.
 *
 * In addition, the housekeeping task is responsible for periodically
 * generating housekeeping telemetry packets with the current values of the
 * parameters stored in the System Data Pool.
 *
 * \param ignored Unused RTEMS task argument.
 */
rtems_task housekeeping_task(rtems_task_argument ignored);

/**
 * \brief Identifier of the housekeeping task's message queue.
 *
 * Communication between manager and housekeeping tasks is done through a
 * dedicated message queue.
 */
extern rtems_id hk_message_queue_id;

#endif // INCLUDE__TASKS__HOUSEKEEPING_H_.
