/********************************************************************************
* @File name  : BQ25703_drv.c
* @Description: 驱动文件
* @Author     : zl
*  Version Date        Modification Description
*  1.0     0415
********************************************************************************/
#include "BQ25703_DRV.h"
#include "BQ25703.h"
#include "drv_iic.h"

/************************************************************
*
* Function name	: bq25703_drv_init_function
* Description	: 驱动初始化函数
* Parameter		: 
* Return		: 
*	
************************************************************/
void bq25703_drv_init_function(void)
{
	
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
void IIC_BQ_Start(void)
{
	IIC_Bus_Start();
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
void IIC_BQ_Stop(void)
{
	IIC_Bus_Stop();
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
void IIC_BQ_Send_Byte(uint8_t txd)
{
	IIC_Bus_Send_Byte(txd);
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
uint8_t IIC_BQ_Read_Byte(unsigned char ack)
{
	return IIC_Bus_Read_Byte(ack);
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
uint8_t IIC_BQ_Wait_Ack(void)
{
	return IIC_Bus_Wait_Ack();
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
void IIC_BQ_Ack(void)
{
	IIC_Bus_Ack();
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
void IIC_BQ_NAck(void)
{
	IIC_Bus_NAck();
}
