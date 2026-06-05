#ifndef INCLUDE__CRC_H_
#define INCLUDE__CRC_H_

#include "basic_types.h"

/**
 * \brief Cyclic redundancy check function.
 *
 * \param data vector that stores the data bytes used to calculate the CRC.
 * \param nbytes number of bytes used to calculate the CRC.
 *
 * \return calculated CRC-16 value.
 */
uint16_t cal_crc_16(uint8_t data[], uint16_t nbytes);

#endif // INCLUDE__CRC_H_.
