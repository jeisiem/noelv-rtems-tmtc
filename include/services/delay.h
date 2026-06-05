#ifndef INCLUDE__SERVICES__DELAY_H_
#define INCLUDE__SERVICES__DELAY_H_

#include <rtems.h>

/**
 * \brief function that allows absolute delays to be established, that is,
 * delays expressed as a number of ticks from the system boot.
 */
rtems_status_code task_delay_until(rtems_interval ticks_since_boot);

#endif // INCLUDE__SERVICES__DELAY_H_.
