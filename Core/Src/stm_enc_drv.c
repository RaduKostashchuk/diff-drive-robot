#include "stm_enc_drv.h"
#include <stdlib.h>


void stm_enc_drv_init(const void * ctx)
{
	enc_drv_ctx_t * context = (enc_drv_ctx_t *)ctx;
	context->tim->CNT = 0;
}

int32_t stm_enc_drv_get_position(const void * ctx)
{
	enc_drv_ctx_t * context = (enc_drv_ctx_t *)ctx;
	return (int32_t)context->tim->CNT;
}
