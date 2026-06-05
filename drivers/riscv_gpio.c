#include "drivers/riscv_gpio.h"

/**
 * \brief GPIO pin masks.
 *
 * Switches SW[0..3] are connected to GPIO inputs [0..3].
 * LEDs LED[0..3] are connected to GPIO outputs [16..19].
 */
#define GPIO_LED0_MASK (1 << 16)
#define GPIO_LED1_MASK (1 << 17)
#define GPIO_LED2_MASK (1 << 18)
#define GPIO_LED3_MASK (1 << 19)

#define GPIO_SW0_MASK  (1 << 0)
#define GPIO_SW1_MASK  (1 << 1)
#define GPIO_SW2_MASK  (1 << 2)
#define GPIO_SW3_MASK  (1 << 3)

/**
 * \brief Memory-mapped GPIO register layout.
 *
 * This structure represents the register map of the GPIO peripheral. Each
 * field corresponds to a hardware register located at a fixed offset from the
 * GPIO base address.
 */
struct GPIO_regs
{
	/**
	 * \brief GPIO Data Register.
	 *
	 * It allows input values to be obtained through one or more interface
	 * ports.
	 */
	volatile uint32_t Data; // 0xFC001000.

	/**
	 * \brief GPIO Output Register.
	 *
	 * It allows output values to be generated through one or more interface
	 * ports.
	 */
	volatile uint32_t Output; // 0xFC001004.

	/**
	 * \brief GPIO Direction Register.
	 *
	 * It allows ports to be configured as inputs or outputs. A value of 1 in a
	 * bit corresponding to a port configures it as an output, while a value of
	 * 0 configures it as an input.
	 */
	volatile uint32_t Direction; // 0xFC001008.
};

/**
 * \brief Mapping of the GPIO's registers.
 */
volatile struct GPIO_regs * const pGPIO_REGS = (struct GPIO_regs *)0xFC083000;

void gpio_init(void)
{
	/*
	 * Set up the LEDs as outputs and the switches as inputs by modifying the
	 * Direction register.
	 */
	// Set the bits corresponding to the LEDs.
	pGPIO_REGS->Direction = pGPIO_REGS->Direction | (GPIO_LED0_MASK |
			GPIO_LED1_MASK | GPIO_LED2_MASK | GPIO_LED3_MASK);

	// Clear the bits corresponding to the switches.
	pGPIO_REGS->Direction = pGPIO_REGS->Direction & ~(GPIO_SW0_MASK |
			GPIO_SW1_MASK | GPIO_SW2_MASK | GPIO_SW3_MASK);
}

uint8_t read_switch(uint8_t sw)
{
	uint8_t ret = 0;

	// Check input parameter.
	if (sw < 4)
	{
		// The input parameter is valid.
		uint32_t data = pGPIO_REGS->Data;

		// Check if the switch is ON or OFF.
		ret = (data & (1 << sw)) != 0;
	}

	return ret;
}

void write_led(uint8_t led, uint8_t value)
{
	// Check input parameter.
	if (led < 4)
	{
		uint32_t bit = led + 16;

		if (value == 0)
		{
			// Turn it off.
			uint32_t output = pGPIO_REGS->Output;
			output = output & ~(1 << bit);
			pGPIO_REGS->Output = output;
		}
		else
		{
			// Turn it on.
			uint32_t output = pGPIO_REGS->Output;
			output = output | (1 << bit);
			pGPIO_REGS->Output = output;
		}
	}
}
