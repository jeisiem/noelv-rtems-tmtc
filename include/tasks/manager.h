#ifndef INCLUDE__TASKS__MANAGER_H_
#define INCLUDE__TASKS__MANAGER_H_

#include <rtems.h>

/**
 * \brief Identifier of the manager task.
 */
extern rtems_id manager_task_id;

/**
 * \brief Entry point of the manager task.
 *
 * The manager task is the main task of the application. This task involves
 * receiving the telecommands sent through the communications interface and
 * executing the appropriate operations directly or delegating them to other
 * system tasks. The task will receive the telecommands through the message
 * queue.
 *
 * \param ignored Unused RTEMS task argument.
 */
rtems_task manager_task(rtems_task_argument ignored);

#endif // INCLUDE__TASKS__MANAGER_H_.
