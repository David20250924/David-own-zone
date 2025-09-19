#ifndef BQ25703_DRV_H_
#define BQ25703_DRV_H_
#include "main.h"

void bq25703_drv_init_function(void);
		 
void IIC_BQ_Start(void);				     // 发送IIC开始信号
void IIC_BQ_Stop(void);	  			         // 发送IIC停止信号
void IIC_BQ_Send_Byte(uint8_t txd);			 // IIC发送一个字节
uint8_t IIC_BQ_Read_Byte(unsigned char ack); // IIC读取一个字节
uint8_t IIC_BQ_Wait_Ack(void); 				 // IIC等待ACK信号
void IIC_BQ_Ack(void);					     // IIC发送ACK信号
void IIC_BQ_NAck(void);				         // IIC不发送ACK信号

#endif
