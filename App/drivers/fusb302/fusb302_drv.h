#ifndef FUSB302_DRV_H_
#define FUSB302_DRV_H_
#include "main.h"

void FUSB302_drv_init_function(void);
		 
void IIC_USB_Start(void);				     // 发送IIC开始信号
void IIC_USB_Stop(void);	  			         // 发送IIC停止信号
void IIC_USB_Send_Byte(uint8_t txd);			 // IIC发送一个字节
uint8_t IIC_USB_Read_Byte(unsigned char ack); // IIC读取一个字节
uint8_t IIC_USB_Wait_Ack(void); 				 // IIC等待ACK信号
void IIC_USB_Ack(void);					     // IIC发送ACK信号
void IIC_USB_NAck(void);				         // IIC不发送ACK信号


int8_t FUS302_D_ReadN(uint8_t addr, uint8_t *data, uint16_t length);
int8_t FUSB302_D_Read(uint8_t addr, uint8_t * data );
int8_t FUSB302_D_WriteN(uint8_t addr, uint8_t * data, uint8_t n);
int8_t FUSB302_D_Write(uint8_t addr, uint8_t data );

#endif
