#include "drv_iic.h"
#include "delay.h"

#define IIC_DELAY(us) delay_us(us)
#define SDA_PIN  SDA_Pin
#define SDA_PORT SDA_GPIO_Port
#define SCL_PIN  SCL_Pin
#define SCL_PORT SCL_GPIO_Port

/* IO方向设置 */
static void iic_sda_set_out_function(void);
static void iic_sda_set_in_function(void);
#define SDA_IN()  iic_sda_set_in_function()
#define SDA_OUT() iic_sda_set_out_function()

/* IO操作 */
#define SCL_OUT_H LL_GPIO_SetOutputPin(SCL_PORT, SCL_PIN)
#define SCL_OUT_L LL_GPIO_ResetOutputPin(SCL_PORT, SCL_PIN)
#define SDA_OUT_H LL_GPIO_SetOutputPin(SDA_PORT, SDA_PIN)
#define SDA_OUT_L LL_GPIO_ResetOutputPin(SDA_PORT, SDA_PIN)
#define READ_SDA  LL_GPIO_IsInputPinSet(SDA_PORT, SDA_PIN)

/************************************************************
* Function name	: iic_sda_set_out_function
* Description	: 设置SDA为输出模式
* Parameter		:
* Return		:
************************************************************/
static void iic_sda_set_out_function(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	GPIO_InitStruct.Pin = SDA_PIN;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	LL_GPIO_Init(SDA_PORT, &GPIO_InitStruct);
}

/************************************************************
* Function name	: iic_sda_set_in_function
* Description	: 设置SDA为输入模式
* Parameter		:
* Return		:
************************************************************/
static void iic_sda_set_in_function(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	GPIO_InitStruct.Pin = SDA_PIN;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
	LL_GPIO_Init(SDA_PORT, &GPIO_InitStruct);
}

/************************************************************
*
* Function name	: IIC_Bus_Init
* Description	: 初始化
* Parameter		:
* Return		:
*
************************************************************/
void IIC_Bus_Init(void)
{
	SDA_OUT();
	SDA_OUT_H;
	SCL_OUT_H;
}

//产生IIC起始信号
void IIC_Bus_Start(void)
{
	SDA_OUT();	//sda线输出
	SDA_OUT_H;
	SCL_OUT_H;
	IIC_DELAY(4);
	SDA_OUT_L;	//START:when CLK is high,DATA change form high to low
	IIC_DELAY(4);
	SCL_OUT_L;	//钳住I2C总线，准备发送或接收数据
}

//产生IIC停止信号
void IIC_Bus_Stop(void)
{
	SDA_OUT();//sda线输出
	SCL_OUT_L;
	SDA_OUT_L;//STOP:when CLK is high DATA change form low to high
	IIC_DELAY(4);
	SCL_OUT_H;
	SDA_OUT_H;//发送I2C总线结束信号
	IIC_DELAY(4);
}

//等待应答信号到来
//返回值:	1,接收应答失败
//		 	0,接收应答成功
uint8_t IIC_Bus_Wait_Ack(void)
{
	uint8_t ucErrTime = 0;
	
	SDA_IN();	//SDA设置为输入
	SDA_OUT_H;
	IIC_DELAY(1);
	SCL_OUT_H;
	IIC_DELAY(1);
    while(READ_SDA)
    {
		ucErrTime++;
		if(ucErrTime > 250)
		{
			IIC_Bus_Stop();
			return 1;
		}
    }
	SCL_OUT_L;//时钟输出0
	return 0;
}

//产生ACK应答
void IIC_Bus_Ack(void)
{
	SCL_OUT_L;
	SDA_OUT();
	SDA_OUT_L;
	IIC_DELAY(2);
	SCL_OUT_H;
	IIC_DELAY(2);
	SCL_OUT_L;
}

//不产生ACK应答
void IIC_Bus_NAck(void)
{
	SCL_OUT_L;
	SDA_OUT();
	SDA_OUT_H;
	IIC_DELAY(2);
	SCL_OUT_H;
	IIC_DELAY(2);
	SCL_OUT_L;
}

//IIC发送一个字节
//返回从机有无应答
//1,有应答
//0,无应答
void IIC_Bus_Send_Byte(uint8_t txd)
{
	uint8_t t = 0;
	
	SDA_OUT();
	SCL_OUT_L;//拉低时钟开始数据传输
	for(t = 0; t < 8; t++)
	{
		if((txd & 0x80)>>7)
		{
			SDA_OUT_H;
		}
		else
		{
			SDA_OUT_L;
		}
		txd <<= 1;
		IIC_DELAY(2);//对TEA5767这三个延时都是必须的
		SCL_OUT_H;
		IIC_DELAY(2);
		SCL_OUT_L;
		IIC_DELAY(2);
	}
}

//读1个字节,ack=1时,发送ACK,ack=0,发送nACK
uint8_t IIC_Bus_Read_Byte(unsigned char ack)
{
	unsigned char i = 0, receive = 0;
	
	SDA_IN();//SDA设置为输入
	for(i = 0; i < 8; i++)
	{
		SCL_OUT_L;
		IIC_DELAY(2);
		SCL_OUT_H;
		receive <<= 1;
		if(READ_SDA)
			receive++;
		IIC_DELAY(1);
	}
	if(!ack)
		IIC_Bus_NAck();//发送nACK
	else
		IIC_Bus_Ack(); //发送ACK
	return receive;
}
