#include "services/sdp.h"

/**
 * \brief Array storing the current values of all system parameters.
 */
static uint8_t sdp_parameters[SDP_NUM_PARAMETERS];

void sdp_init(void)
{
	for (int i = 0; i < SDP_NUM_PARAMETERS; i++)
	{
		sdp_parameters[i] = 0;
	}
}

void sdp_set_parameter(uint8_t index, uint8_t value)
{
	if (index < SDP_NUM_PARAMETERS)
	{
		sdp_parameters[index] = value;
	}
}

uint8_t sdp_get_parameter(uint8_t index)
{
	if (index < SDP_NUM_PARAMETERS)
	{
		return sdp_parameters[index];
	}

	return 0;
}
