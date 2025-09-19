#ifndef _FUSB302_CORE_H_
#define _FUSB302_CORE_H_
#include "bsp.h"

#ifdef FUSB302_CORE_ENABLE
typedef struct
{
    uint8_t PDC_INF[4];
} PD_Source_Capabilities_TypeDef;

typedef struct 
{
    uint8_t USB302_Handshake; 
} usb302_control_t;

/* 函数声明-外部调用 */
uint8_t IIC_Init_Check_USB302(void);
void usb302_control_core_function(void);

#endif

#endif
