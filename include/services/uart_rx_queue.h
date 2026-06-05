#ifndef INCLUDE__SERVICES__UART_RX_QUEUE_H_
#define INCLUDE__SERVICES__UART_RX_QUEUE_H_

#include "basic_types.h"

/**
 * \brief Initializes the UART RX queue. This function has to be called from
 * the driver's initialization function.
 */
void init_uart_rx_queue(void);

/**
 * \brief Checks whether the UART RX queue is full.
 *
 * \return 1 if the queue is full, 0 otherwise.
 */
uint8_t uart_rx_queue_is_full(void);

/**
 * \brief Checks whether the UART RX queue is empty.
 *
 * \return 1 if the queue is empty, 0 otherwise.
 */
uint8_t uart_rx_queue_is_empty(void);

/**
 * \brief Extracts the first character from the queue.
 *
 * \param output reference to the structure into which the character
 *		will be stored.
 *
 * \return 1 if there was an error during extraction (if the queue was
 *		empty), 0 if the extraction was successful.
 */
uint8_t uart_rx_queue_extract_char(uint8_t * output);

/**
 * \brief Inserts a character descriptor at the end of the queue.
 *
 * \param input character to be stored.
 *
 * \return 1 if there was an error during insertion (if the queue was
 *		full), 0 if the insertion was successful.
 */
uint8_t uart_rx_queue_insert_char(uint8_t input);

#endif // INCLUDE__SERVICES__UART_RX_QUEUE_H_.
