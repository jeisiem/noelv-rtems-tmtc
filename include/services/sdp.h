#ifndef INCLUDE__SERVICES__SDP_H_
#define INCLUDE__SERVICES__SDP_H_

#include "basic_types.h"

/**
 * \brief Number of parameters stored in the System Data Pool.
 */
#define SDP_NUM_PARAMETERS 16

/**
 * \brief Initializes the System Data Pool.
 */
void sdp_init(void);

/**
 * \brief Stores a parameter value in the System Data Pool.
 *
 * \param index the index of the parameter [0..SDP_NUM_PARAMETERS-1].
 * \param value the value to store.
 */
void sdp_set_parameter(uint8_t index, uint8_t value);

/**
 * \brief Retrieves a parameter value from the System Data Pool.
 *
 * \param index the index of the parameter [0..SDP_NUM_PARAMETERS-1].
 *
 * \return the current value of the parameter, or 0 if the index is out of
 * 		range.
 */
uint8_t sdp_get_parameter(uint8_t index);

#endif // INCLUDE__SERVICES__SDP_H_.
