#ifndef __USART_H
#define __USART_H
#include "main.h"
#include "ringbuf.h"

#define UART2_RX_MAX_BUFF 32

extern struct rt_ringbuffer uart2_rxcb;

void uart2_send_str(uint8_t *str, uint16_t len);
void uart2_init(void);

#endif
