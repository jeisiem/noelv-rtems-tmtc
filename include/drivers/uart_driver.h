#ifndef INCLUDE__DRIVERS__UART_DRIVER_H_
#define INCLUDE__DRIVERS__UART_DRIVER_H_

#include <rtems.h>

/**
 * \brief Initialize primitive of the UART driver.
 *
 * RTEMS will execute the initialize functions of all the drivers before the
 * beginning of the execution of the Init task.
 *
 * \param major the major number corresponding to the device driver.
 * \param dummy Ignored.
 * \param arg Ignored.
 * \return RTEMS_SUCCESSFUL if the initialization was completed successfully
 *		or RTEMS_INTERNAL_ERROR otherwise.
 */
rtems_device_driver riscv_uart_driver_initialize
(
	rtems_device_major_number major,
	rtems_device_minor_number dummy,
	void *arg
);

/**
 * \brief Open primitive of the UART driver.
 *
 * This routine will activate the data transfer of the device, calling the
 * corresponding low-level functions.
 *
 * \param major the major number corresponding to the device driver.
 * \param minor the minor number corresponding to the device. It shall always
 *		be zero.
 * \param arg Ignored.
 * \return RTEMS_SUCCESSFUL if the minor number is 0, RTEMS_INVALID_NAME
 *		otherwise.
 */
rtems_device_driver riscv_uart_driver_open
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
);

/**
 * \brief Read primitive of the UART driver.
 *
 * This primitive will always be executed in the context of a task. RTEMS will
 * access this routine when a task performs a read() system call using as a
 * descriptor, the identifier provided by a previous call to the open()
 * primitive.
 *
 * \param major the major number corresponding to the device driver.
 * \param minor the minor number corresponding to the device. It shall always
 *		be zero.
 * \param arg pointer to a rtems_libio_rw_args_t structure that will store
 *		the input and output parameters of the operation.
 * \return RTEMS_SUCCESSFUL in all cases.
 */
rtems_device_driver riscv_uart_driver_read
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
);

/**
 * \brief Write primitive of the UART driver.
 *
 * The sending of data is done by polling. In this case, the routine is
 * responsible for sequentially writing all characters to the UART.
 *
 * \param major the major number corresponding to the device driver.
 * \param minor the minor number corresponding to the device. It shall always
 *		be zero.
 * \param arg pointer to a structure of type rtems_libio_rw_args_t whose
 *		content will be automatically filled by the RTEMS
 *		device-independent software layer. This content will be derived
 *		from the parameters provided by the task to the write() system
 *		call.
 * \return RTEMS_SUCCESSFUL if the data were correctly written or
 *		RTEMS_IO_ERROR otherwise.
 */
rtems_device_driver riscv_uart_driver_write
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
);

/**
 * \brief Close primitive of the UART driver.
 *
 * \param major the major number corresponding to the device driver.
 * \param minor the minor number corresponding to the device. It shall always
 *		be zero.
 * \param arg Ignored.
 * \return RTEMS_SUCCESSFUL in all cases.
 */
rtems_device_driver riscv_uart_driver_close
(
	rtems_device_major_number major,
	rtems_device_minor_number minor,
	void *arg
);

#endif // INCLUDE__DRIVERS__UART_DRIVER_H_.
