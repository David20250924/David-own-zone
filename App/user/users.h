#ifndef __USERS_H
#define __USERS_H
#include "main.h"

extern uint32_t sys_tick;

uint32_t get_systick(void);
uint32_t get_past_tick(uint32_t last_tick);

#endif
