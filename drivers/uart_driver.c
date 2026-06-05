#include <bsp/irq.h>
#include <rtems.h>
#include <rtems/libio.h>

#include "drivers/riscv_uart.h"
#include "drivers/uart_driver.h"
#include "services/uart_rx_queue.h"

#define UART_RX_IRQ_NUMBER 0x1
static rtems_id uart_rx_sem;

static void riscv_uart_driver_isr(void * dummy);

rtems_device_driver riscv_uart_driver_initialize
(
	rtems_device_major_number major,
	rtems_device_minor_number dummy,
	void *arg
)
{
	rtems_status_code status;

	// Avoid unused parameter warnings.
	(void) dummy;
	(void) arg;

	/*
	 * Install the service routine for the UART receive interrupt. This
	 * routine will be executed whenever one or more characters arrive via the
	 * UART. The UART interrupt number in the case of the board is 1.
	 */
	status = rtems_interrupt_handler_install
	(
		RISCV_INTERRUPT_VECTOR_EXTERNAL(UART_RX_IRQ_NUMBER),
		"uart0",
		RTEMS_INTERRUPT_UNIQUE,
		riscv_uart_driver_isr,
		NULL
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		return RTEMS_INTERNAL_ERROR;
	}

	/*
	 * Register the name "uart0" into the system. This register will allow
	 * the application to associate the pair formed by the major number passed
	 * as a parameter and the minor number 0 to the character string "uart0".
	 * In this way, the application software can refer to the UART using that
	 * name.
	 */
	status = rtems_io_register_name("uart0", major, 0);

	if (status != RTEMS_SUCCESSFUL)
	{
		return RTEMS_INTERNAL_ERROR;
	}

	/*
	 * Create the binary semaphore that will be used to synchronize the
	 * execution of the receiving task. If the receiving task wants to read
	 * more characters than there are currently stored in the queue, it will
	 * block on this semaphore, waiting until the reception of the remaining
	 * characters is completed. The semaphore will have an initial count of 0,
	 * which causes that if a task requires any character before any reception
	 * has occurred, it will be blocked, waiting for new characters to arrive
	 * through the UART. As described later, the interrupt service routine
	 * will release the semaphore after receiving new characters.
	 */
	status = rtems_semaphore_create
	(
		rtems_build_name('U', 'R', 'X', 'S'), // Name.
		0, // Initial count.
		RTEMS_SIMPLE_BINARY_SEMAPHORE, // Attribute set.
		0, // Priority ceiling.
		&uart_rx_sem // Identifier.
	);

	if (status != RTEMS_SUCCESSFUL)
	{
		return RTEMS_INTERNAL_ERROR;
	}

	/*
	 * This function is responsible for initializing the structure used to
	 * store and manage the queue. It is necessary to call this function ONLY
	 * ONCE at the beginning of the program and BEFORE performing any other
	 * operation on the queue.
	 */
	init_uart_rx_queue();

	return RTEMS_SUCCESSFUL;
}

rtems_device_driver riscv_uart_driver_open
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
)
{
	// Avoid unused parameter warnings.
	(void) major;
	(void) arg;

	if (minor != 0)
	{
		return RTEMS_INVALID_NAME;
	}

	riscv_uart_enable_RX();
	riscv_uart_enable_TX();
	riscv_uart_enable_RI();

	return RTEMS_SUCCESSFUL;
}

rtems_device_driver riscv_uart_driver_read
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
)
{
	rtems_libio_rw_args_t * rw_args = (rtems_libio_rw_args_t *) arg;
	rtems_interrupt_level oldLevel;
	rtems_status_code status;

	uint32_t count = 0;
	uint8_t * buf = (uint8_t *) rw_args->buffer;

	// Avoid unused parameter warnings.
	(void) major;
	(void) minor;

	// Protect access to the software FIFO.
	rtems_interrupt_disable(oldLevel);

	do
	{
		// Read from the software FIFO.
		if (uart_rx_queue_extract_char(&buf[count]) != 0)
		{
			/*
			 * The procedure executes a loop by which it extracts from the
			 * character queue the number of characters indicated in the count
			 * field of the input structure. If the character queue is empty
			 * and the task wants to read more characters, it blocks itself
			 * until new data is received.
			 */
			rtems_interrupt_enable(oldLevel);

			status = rtems_semaphore_obtain
			(
					uart_rx_sem,
					RTEMS_WAIT,
					RTEMS_NO_TIMEOUT
			);

			if (status != RTEMS_SUCCESSFUL)
			{
				return status;
			}

			// Protect access to the software FIFO again.
			rtems_interrupt_disable(oldLevel);

			continue;
		}

		// Character extracted from the queue.
		count = count + 1;

	} while (count < rw_args->count);

	rtems_interrupt_enable(oldLevel);

	rw_args->bytes_moved = count;

	return RTEMS_SUCCESSFUL;
}

static void riscv_uart_driver_isr(void * dummy)
{
	int32_t value;

	// Avoid unused parameter warnings.
	(void) dummy;

	/*
	 * Executes a loop that reads the characters from the hardware reception
	 * FIFO until it is empty. Each of the characters read will be inserted
	 * into the software character queue. If the queue is full, the received
	 * character will be discarded.
	 */
	while ((value = riscv_getchar()) != -1)
	{
		if (uart_rx_queue_is_full())
		{
			break;
		}

		// Insert the received character into the software FIFO.
		uart_rx_queue_insert_char((uint8_t) value);
	}

	/*
	 * Once all the characters are received, the interrupt service routine must
	 * wake up any potential task that might be waiting on the semaphore for
	 * the arrival of the new characters.
	 */
	rtems_semaphore_release(uart_rx_sem);
}

rtems_device_driver riscv_uart_driver_write
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
)
{
	rtems_libio_rw_args_t * rw_args = (rtems_libio_rw_args_t *) arg;
	uint8_t * buf = (uint8_t *) rw_args->buffer;

	// Avoid unused parameter warnings.
	(void) major;
	(void) minor;

	/*
	 * The writing routine will make successive calls to the riscv_putchar()
	 * function until all the data is sent.
	 */
	for (uint32_t i = 0; i < rw_args->count; i++)
	{
		if (riscv_putchar(buf[i]) != 0)
		{
			return RTEMS_IO_ERROR;
		}
	}

	while (!riscv_uart_tx_fifo_is_empty())
	{
	}

	rw_args->bytes_moved = rw_args->count;

	return RTEMS_SUCCESSFUL;
}

rtems_device_driver riscv_uart_driver_close
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
)
{
	// Avoid unused parameter warnings.
	(void) major;
	(void) minor;
	(void) arg;

	riscv_uart_disable_RI();
	riscv_uart_disable_RX();
	riscv_uart_disable_TX();

	return RTEMS_SUCCESSFUL;
}
