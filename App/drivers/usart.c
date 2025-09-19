#include "usart.h"
#include "stdio.h"
#include "ringbuf.h"

uint8_t uart2_rx_buf[UART2_RX_MAX_BUFF] = {0};	//循环队列使用
struct rt_ringbuffer uart2_rxcb = {0};			//定义一个循环队列句柄

/******************************/
/* 加入以下代码,支持printf函数 */
#if 1
#pragma import(__use_no_semihosting)
//标准库需要的支持函数
struct __FILE
{
	int handle;
};

FILE __stdout;
//定义_sys_exit()以避免使用半主机模式
void _sys_exit(int x)
{
	x = x;
}
//重定义fputc函数
int fputc(int ch, FILE *f)
{
	USART2->TDR = (uint8_t)ch;
	while((USART2->ISR & 0x40)==0);//循环发送,直到发送完毕
	return ch;
}
#endif
/******************************/

void uart2_send_char(uint8_t ch)
{
	USART2->TDR = (uint8_t)ch;
	while((USART2->ISR & 0x40) == 0);//循环发送,直到发送完毕
}

void uart2_send_str(uint8_t *str, uint16_t len)
{
	uint16_t index = 0;
	
	for(index = 0; index < len; index++)
	{
		uart2_send_char(*str);
		str++;
	}
    while((USART2->ISR & 0x40) == 0);//循环发送,直到发送完毕
}

/********************************************************************************
* Function name	: uart2_init
* Description	:
* Parameter		:
* return :
********************************************************************************/
void uart2_init(void)
{
	rt_ringbuffer_init(&uart2_rxcb, uart2_rx_buf, UART2_RX_MAX_BUFF);	/* 初始化串口接收 ringbuffer  */
}

/**
  * @brief This function handles USART2 global interrupt / USART2 wake-up interrupt through EXTI line 26.
  */
void USART2_IRQHandler(void)
{
	uint8_t data = 0;
	
	if(LL_USART_IsActiveFlag_RXNE(USART2) == SET)
	{
		data = LL_USART_ReceiveData8(USART2);
		rt_ringbuffer_putchar(&uart2_rxcb, data);
	}
}
