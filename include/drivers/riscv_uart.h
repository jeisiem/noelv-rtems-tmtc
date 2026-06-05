#ifndef RISCV_UART_H_
#define RISCV_UART_H_

#include "basic_types.h"

#define ESC 27
#define UART_IRQ 3

/**
 * \brief Writes one character through the UART transmitter.
 *
 * \param c character to transmit.
 *
 * \return 0 if the character was written, nonzero otherwise.
 */
int8_t riscv_putchar(char c);

/**
 * \brief Writes a null-terminated string through the UART transmitter.
 *
 * \param str pointer to the string to transmit.
 *
 * \return 0 if the string was written, nonzero otherwise.
 */
int8_t riscv_print_string(char * str);

/**
 * \brief Reads one character from the UART receiver.
 *
 * \return received character, or -1 if no character is available.
 */
int32_t riscv_getchar(void);

/**
 * \brief Checks whether the UART transmitter FIFO is empty.
 *
 * \return 0 if the transmitter FIFO is not empty, nonzero otherwise.
 */
int8_t riscv_uart_tx_fifo_is_empty(void);

/**
 * \brief Enables the UART transmitter.
 */
void riscv_uart_enable_TX(void);

/**
 * \brief Disables the UART transmitter.
 */
void riscv_uart_disable_TX(void);

/**
 * \brief Enables the UART receiver.
 */
void riscv_uart_enable_RX(void);

/**
 * \brief Disables the UART receiver.
 */
void riscv_uart_disable_RX(void);

/**
 * \brief Enables the UART receiver interrupt.
 */
void riscv_uart_enable_RI(void);

/**
 * \brief Disables the UART receiver interrupt.
 */
void riscv_uart_disable_RI(void);

// UART STATUS REGISTER MASKS.
#define RISCV_UART_DR 0x00000001 // Data ready.
#define RISCV_UART_TE 0x00000004 // Transmitter FIFO empty.
#define RISCV_UART_TF 0x00000200 // Transmitter FIFO full.

// UART CONTROL REGISTER MASKS.
#define RISCV_UART_LB 0x00000080 // Loop Back.
#define RISCV_UART_RI 0x00000004 // Receiver interrupt enable.
#define RISCV_UART_RXE 0x00000001 // Receiver enable.
#define RISCV_UART_TXE 0x00000002 // Transmitter enable.

#endif // RISCV_UART_H_.
