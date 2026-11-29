#include <stdint.h>
#include "encoder.h"

void encoder_init(enc_t * encoder)
{
	encoder->functions->init(encoder->context);
}

int32_t encoder_get_position(enc_t * encoder)
{
	return encoder->functions->get_position(encoder->context);
}
