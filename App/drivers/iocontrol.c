#include "iocontrol.h"

/* 系统电源IO */
#define POWER_OUT_H LL_GPIO_SetOutputPin(POWER_OUT_GPIO_Port, POWER_OUT_Pin)
#define POWER_OUT_L LL_GPIO_ResetOutputPin(POWER_OUT_GPIO_Port, POWER_OUT_Pin)
/* rk3399开机键 */
#define POWER_KEY_H LL_GPIO_SetOutputPin(POWER_KEY_GPIO_Port, POWER_KEY_Pin)
#define POWER_KEY_L LL_GPIO_ResetOutputPin(POWER_KEY_GPIO_Port, POWER_KEY_Pin)
/* LED */
#define LED_H LL_GPIO_SetOutputPin(LED_GPIO_Port, LED_Pin)
#define LED_L LL_GPIO_ResetOutputPin(LED_GPIO_Port, LED_Pin)

void mcu_on(void)
{
    POWER_OUT_H;
}

void mcu_off(void)
{
    POWER_OUT_L;
}

void arm_on(void)
{
    POWER_KEY_H;
}

void arm_off(void)
{
    POWER_KEY_L;
}

void led_on(void)
{
    LED_H;
}

void led_off(void)
{
    LED_L;
}
