#ifndef INCLUDE__SERVICES__TMTC_POOL_H_
#define INCLUDE__SERVICES__TMTC_POOL_H_

#include <rtems.h>

#include "basic_types.h"

/**
 * \brief Initializes the TM/TC pool internal static structures.
 *
 * \return RTEMS_SUCCESSFUL if all pool structures were initialized correctly
 *		or an error code otherwise.
 */
rtems_status_code tmtc_pool_init(void);

/**
 * \brief Allocates a new memory block of 256 8-bit unsigned integers from the
 * memory pool.
 *
 * \return The address of the allocated block or NULL if there were no free
 * blocks in the pool at the time of the request.
 */
uint8_t * tmtc_pool_alloc(void);

/**
 * \brief Frees a previously allocated block of the memory pool.
 *
 * \param p_block the initial memory address of the block to be deallocated,
 *		that is, the address of the block obtained at the time of the
 *		reservation through the tmtc_pool_alloc() function.
 */
void tmtc_pool_free(uint8_t * p_block);

#endif // INCLUDE__SERVICES__TMTC_POOL_H_.
