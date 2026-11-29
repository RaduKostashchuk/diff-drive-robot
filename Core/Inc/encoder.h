#ifndef INC_ENCODER_H
#define INC_ENCODER_H

#include <stdint.h>

typedef struct
{
	void (*init)(const void *ctx);
	int32_t (*get_position)(const void *ctx);
} enc_func_t;

typedef struct
{
	const enc_func_t * functions;
	const void * context;
} enc_t;

int32_t encoder_get_position(enc_t * encoder);
void encoder_init(enc_t * encoder);

#endif /* INC_ENCODER_H */
