#include "drivers/riscv_uart.h"

struct UART_regs
{
	/**
	 * \brief UART Data Register.
	 */
	volatile uint32_t Data; // 0xFC001000.

	/**
	 * \brief UART Status Register.
	 */
	volatile uint32_t Status; // 0xFC001004.

	/**
	 * \brief UART Control Register.
	 */
	volatile uint32_t Ctrl; // 0xFC001008.

	/**
	 * \brief UART Scaler Register.
	 */
	volatile uint32_t Scaler; // 0xFC00100C.
};

volatile struct UART_regs * const pUART_REGS = (struct UART_regs *)0xFC001000;

#define RISCV_UART_TF_IS_FULL (RISCV_UART_TF & pUART_REGS->Status)

int8_t riscv_putchar(char c)
{
	uint32_t write_timeout = 0;

	// Wait while the transmitter FIFO is full.
	while ((RISCV_UART_TF_IS_FULL) && (write_timeout < 0xAAAAA))
	{
		write_timeout++;
	}

	if (write_timeout < 0xAAAAA)
	{
		pUART_REGS->Data = c;
	}

	// Return nonzero if write_timeout reaches maximum value and 0 otherwise.
	return (write_timeout >= 0xAAAAA);
}

int8_t riscv_print_string(char * str)
{
	int8_t error = 0;
	uint32_t i = 0;

	while (str[i] != '\0' && (!error))
	{
		error = riscv_putchar(str[i]);
		i++;
	}

	// Wait until the TX FIFO is empty.
	do
	{
		// Do nothing.
	}
	while (!riscv_uart_tx_fifo_is_empty());

	/*
	 * Return nonzero if riscv_putchar() write_timeout reaches maximum value
	 * and 0 otherwise.
	 */

	return error;
}

int32_t riscv_getchar(void)
{
	int32_t uart_rx_data;

	if (RISCV_UART_DR & pUART_REGS->Status)
	{
		uart_rx_data = pUART_REGS->Data;
	}
	else
	{
		uart_rx_data = -1;
	}

	return uart_rx_data;
}

int8_t riscv_uart_tx_fifo_is_empty(void)
{
	// Return 0 if the TE status bit is not set, nonzero otherwise.
	return (RISCV_UART_TE & pUART_REGS->Status);
}

void riscv_uart_enable_TX(void)
{
	// Enable the transmitter.
	pUART_REGS->Ctrl |= RISCV_UART_TXE;
}

void riscv_uart_disable_TX(void)
{
	pUART_REGS->Ctrl &= ~RISCV_UART_TXE;
}

void riscv_uart_enable_RX(void)
{
	// Enable the receiver.
	pUART_REGS->Ctrl |= RISCV_UART_RXE;
}

void riscv_uart_disable_RX(void)
{
	pUART_REGS->Ctrl &= ~RISCV_UART_RXE;
}

void riscv_uart_enable_RI(void)
{
	// Enable receiver interrupts when characters are received.
	pUART_REGS->Ctrl |= RISCV_UART_RI;
}

void riscv_uart_disable_RI(void)
{
	pUART_REGS->Ctrl &= ~RISCV_UART_RI;
}
