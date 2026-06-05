#include <rtems.h>
#include <stdio.h>

#include "services/tmtc_pool.h"

/**
 * \brief Maximum size of each memory block, in bytes.
 */
#define TMTC_MAX_LENGTH 256

/**
 * \brief Maximum number of blocks available for reservation.
 */
#define TMTC_POOL_MAX_NOE 20

/**
 * \brief Identifier of the pool mutex.
 */
static rtems_id tmtc_pool_mutex_id;

/**
 * \brief A memory pool for managing blocks of 256 unsigned 8-bit integers.
 *
 * This structure keeps track of the available free blocks and provides an
 * array of pre-allocated blocks for usage. The program will define a single
 * static global variable of this type to represent the memory pool.
 */
struct tmtc_pool
{
	/**
	 * \brief First array containing an 8-bit unsigned integer for each of the
	 * blocks in the memory pool.
	 *
	 * It indicates whether the corresponding block is free or reserved. An
	 * integer value of 1 indicates that the block is free, and a value of 0
	 * indicates that it is occupied.
	 */
	uint8_t free_blocks[TMTC_POOL_MAX_NOE];

	/**
	 * \brief Second bidimensional array that represents the entire memory
	 * pool, that is, the TMTC_POOL_MAX_NOE blocks of TMTC_MAX_LENGTH unsigned
	 * 8-bit integers.
	 */
	uint8_t blocks[TMTC_POOL_MAX_NOE][TMTC_MAX_LENGTH];
};

/**
 * \brief The one and only instance of the pool.
 */
static struct tmtc_pool the_tmtc_pool;

rtems_status_code tmtc_pool_init(void)
{
	rtems_status_code status;

	for (uint8_t i = 0; i < TMTC_POOL_MAX_NOE; i++)
	{
		the_tmtc_pool.free_blocks[i] = 1;
	}

	/*
	 * More than two tasks may access the memory pool concurrently. Therefore,
	 * to avoid priority inversion issues, the mutex semaphore that manages the
	 * mutually exclusive access to the memory pool structure shall implement
	 * the priority ceiling protocol.
	 */

	// Create the semaphore.
	status = rtems_semaphore_create
	(
		rtems_build_name('P', 'L', 'M', 'X'), // Name.
		1, // Initial count.
		RTEMS_BINARY_SEMAPHORE | RTEMS_PRIORITY |
		RTEMS_PRIORITY_CEILING, // Attribute set.
		5, // Priority ceiling.
		&tmtc_pool_mutex_id // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error creating the TM/TC pool mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	return status;
}

uint8_t * tmtc_pool_alloc(void)
{
	uint8_t * ret = NULL;
	rtems_status_code status;

	// P() operation.
	status = rtems_semaphore_obtain
	(
		tmtc_pool_mutex_id, // Identifier.
		RTEMS_WAIT, // The task blocks if another task owns the semaphore.
		RTEMS_NO_TIMEOUT // The task blocks indefinitely for the release.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error obtaining the TM/TC pool mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	/*
	 * Perform a linear search through the blocks in the memory pool until
	 * finding the first free block. Once found, the address of the block
	 * will be stored in ret and returned to the task and the block will
	 * be marked as in use.
	 */
	for (uint8_t i = 0; i < TMTC_POOL_MAX_NOE; i++)
	{
		if (the_tmtc_pool.free_blocks[i] == 1)
		{
			the_tmtc_pool.free_blocks[i] = 0;
			ret = the_tmtc_pool.blocks[i];
			break;
		}
	}

	// V() operation.
	status = rtems_semaphore_release(tmtc_pool_mutex_id);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error releasing the TM/TC pool mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	return ret;
}

void tmtc_pool_free(uint8_t * p_block)
{
	uint32_t index, alignment;
	rtems_status_code status;

	// P() operation.
	status = rtems_semaphore_obtain
	(
		tmtc_pool_mutex_id, // Identifier.
		RTEMS_WAIT, // The task blocks if another task owns the semaphore.
		RTEMS_NO_TIMEOUT // The task blocks indefinitely for the release.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error obtaining the TM/TC pool mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}

	// Obtain the index of the block within the array.
	index = (p_block - the_tmtc_pool.blocks[0]) / TMTC_MAX_LENGTH;
	alignment = (p_block - the_tmtc_pool.blocks[0]) % TMTC_MAX_LENGTH;

	/*
	 * Check that the index is within the limits of the memory pool and that
	 * the address is aligned to the beginning of a block.
	 */
	if (index < TMTC_POOL_MAX_NOE && alignment == 0)
	{
		the_tmtc_pool.free_blocks[index] = 1; // Mark the block as free.
	}
	else
	{
		printf("Error freeing the TM/TC pool block. The address is invalid.\n");
		rtems_shutdown_executive(1); // Block address is not aligned.
	}

	// V() operation.
	status = rtems_semaphore_release(tmtc_pool_mutex_id);

	if (status != RTEMS_SUCCESSFUL)
	{
		printf("Error releasing the TM/TC pool mutex: %d\n", status);
		rtems_fatal_error_occurred(status);
	}
}
