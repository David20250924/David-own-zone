#ifndef __DRV_IIC_H
#define __DRV_IIC_H
#include "main.h"

void IIC_Bus_Init(void);		 
void IIC_Bus_Start(void);						// 发送IIC开始信号
void IIC_Bus_Stop(void);						// 发送IIC停止信号
void IIC_Bus_Send_Byte(uint8_t txd);			// IIC发送一个字节
uint8_t IIC_Bus_Read_Byte(unsigned char ack);	// IIC读取一个字节
uint8_t IIC_Bus_Wait_Ack(void);					// IIC等待ACK信号
void IIC_Bus_Ack(void);							// IIC发送ACK信号
void IIC_Bus_NAck(void);						// IIC不发送ACK信号

#endif
