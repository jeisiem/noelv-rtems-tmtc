#include "services/serialize.h"

/*
 * Clarification:
 * For example, for a word with the value 0x45F01C20:
 * The processor architecture is little-endian, and the word is stored in
 * memory (starting at a given address) as: 20 1C F0 45.
 * Telemetry and telecommand packet architectures are big-endian, and the word
 * is stored in memory (starting at a given address) as: 45 F0 1C 20.
 *
 * Serialization: converting data into a sequence of bytes with a specific
 * format.
 * Deserialization: converting serialized data (converted to a specific
 * format) back to its original form.
 */


uint16_t deserialize_uint16(uint8_t data_bytes[])
{
	// Reconstruct a 16-bit word from two bytes in big-endian order.
	uint16_t var;

	var = data_bytes[0];
	var = var << 8;
	var = var | data_bytes[1];

	return var;
}

uint32_t deserialize_uint32(uint8_t data_bytes[])
{
	// Reconstruct a 32-bit word from four bytes in big-endian order.
	uint32_t var;

	var = data_bytes[0];
	var = var << 8;
	var = var | data_bytes[1];
	var = var << 8;
	var = var | data_bytes[2];
	var = var << 8;
	var = var | data_bytes[3];

	return var;
}

void serialize_uint16(uint16_t var, uint8_t data_bytes[])
{
	/*
	 * Clarification:
	 * The function expects two parameters:
	 * - The first is a copy of a variable (passed by value).
	 * - The second is the address of a variable (passed by reference,
	 * because when the parameter is an array, it is always passed by
	 * reference).
	 *
	 * When the parameter corresponding to uint8_t data_bytes[] is passed, the
	 * function interprets it as the address where an array begins, and it
	 * overwrites its bytes 0 (at that starting address) and 1 (at the next
	 * address).
	 *
	 * What the function does is decompose var into its MSB and LSB,
	 * and arrange them in big-endian format, that is, MSB first, LSB second.
	 */

	data_bytes[0] = (var & 0xFF00) >> 8;
	data_bytes[1] = (var & 0x00FF);
}

void serialize_uint32(uint32_t var, uint8_t data_bytes[])
{
	// Decompose a 32-bit word into four bytes in big-endian order.
	data_bytes[0] = (var & 0xFF000000) >> 24;
	data_bytes[1] = (var & 0x00FF0000) >> 16;
	data_bytes[2] = (var & 0x0000FF00) >> 8;
	data_bytes[3] = (var & 0x000000FF);
}
