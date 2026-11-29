#ifndef STM_ENC_DRV_H
#define STM_ENC_DRV_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "tim.h"

typedef struct
{
	TIM_TypeDef * tim;
} enc_drv_ctx_t;

void stm_enc_drv_init(const void * ctx);
int32_t stm_enc_drv_get_position(const void * ctx);

#ifdef __cplusplus
}
#endif

#endif  /* STM_ENC_DRV_H */
