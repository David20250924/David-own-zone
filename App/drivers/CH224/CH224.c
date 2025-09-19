#include "CH224.h"
#include "main.h"



/* 定义 */
#define CH224_CFG1_H LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_7)
#define CH224_CFG1_L LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_7)
#define CH224_CFG3_H LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_4)
#define CH224_CFG3_L LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_4)

/* 备注：硬件CFG2已经被拉低 */

/*******************************************************
* Function name : ch224_init_func
* Description   : 初始化函数
* Parameter     :
* Return        : NULL / 0 success, other fail
**********************************************************/
void ch224_init_func(void)
{    
    LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    
	GPIO_InitStruct.Pin = LL_GPIO_PIN_7|LL_GPIO_PIN_4;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    ch224_set_func(CH224_VOL_12V);
}

/*******************************************************
* Function name : ch224_set_func
* Description   : 配置
* Parameter     :
*   @set        : 配置参数
* Return        : NULL / 0 success, other fail
**********************************************************/
void ch224_set_func(enum ch224_set set)
{
    /* 备注：硬件CFG2已经被拉低 */
    /*
     * CFG1 CFG2 CFG3 VOL
     * 1    -    -    5V
     * 0    0    0    9V
     * 0    0    1    12V
     *
     */

    if(set == CH224_VOL_5V) {
        CH224_CFG1_H;
        CH224_CFG3_L;
        return;
    }

    if(set == CH224_VOL_9V) {
        CH224_CFG1_L;
        CH224_CFG3_L;
        return;
    }

    if(set == CH224_VOL_12V) {
        CH224_CFG1_L;
        CH224_CFG3_H;
        return;
    }
}




