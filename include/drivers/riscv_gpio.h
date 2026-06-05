#ifndef INCLUDE__DRIVERS__RISCV_GPIO_H_
#define INCLUDE__DRIVERS__RISCV_GPIO_H_

#include <stdint.h>

/**
 * \brief Initializes the GPIO controller.
 */
void gpio_init(void);

/**
 * \brief Reads the state of a GPIO switch.
 *
 * \param sw Number of the switch to read. Valid values are 0..3.
 *
 * \return 1 if the switch is on, 0 otherwise.
 */
uint8_t read_switch(uint8_t sw);

/**
 * \brief Sets the state of a GPIO LED.
 *
 * \param led Number of the LED to modify. Valid values are 0..3.
 * \param value 0 to switch the LED off, any other value to switch it on.
 */
void write_led(uint8_t led, uint8_t value);

#endif // INCLUDE__DRIVERS__RISCV_GPIO_H_.
