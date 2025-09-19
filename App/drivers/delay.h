#ifndef __DELAY_H
#define __DELAY_H
#include "main.h"

void delay_init(uint32_t SYSTICK_CLK_FRE);
void delay_ms(uint16_t nms);
void delay_us(uint8_t nus);

#endif
