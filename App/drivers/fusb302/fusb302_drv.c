#include "FUSB302_DRV.h"
#include "FUSB302.h"
#include "drv_iic.h"
#include "stdlib.h"

/************************************************************
*
* Function name	: FUSB302_drv_init_function
* Description	: 驱动初始化函数
* Parameter		: 
* Return		: 
*	
************************************************************/
void FUSB302_drv_init_function(void)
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
void IIC_USB_Start(void)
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
void IIC_USB_Stop(void)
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
void IIC_USB_Send_Byte(uint8_t txd)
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
uint8_t IIC_USB_Read_Byte(unsigned char ack)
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
uint8_t IIC_USB_Wait_Ack(void)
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
void IIC_USB_Ack(void)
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
void IIC_USB_NAck(void)
{
    IIC_Bus_NAck();
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
int8_t FUS302_D_ReadN(uint8_t addr, uint8_t *data, uint16_t length)
{
    uint16_t i = 0;
    uint8_t ret = 0;
    
    if (length > 0)
    {
        IIC_USB_Start();
        IIC_USB_Send_Byte(PD_ADDR);
        ret = IIC_USB_Wait_Ack();
        if(ret != 0) {
            IIC_USB_Stop();
            return -1;
        }
        IIC_USB_Send_Byte(addr);
        ret = IIC_USB_Wait_Ack();
        if(ret != 0) {
            IIC_USB_Stop();
            return -1;
        }
        IIC_USB_Start();
        IIC_USB_Send_Byte(PD_ADDR+1);
        ret = IIC_USB_Wait_Ack();
        if(ret != 0) {
            IIC_USB_Stop();
            return -1;
        }
        
        i=0;
        for (i=0; i<length-1; i++)
        {
            data[i] = IIC_USB_Read_Byte(1);
        }
        
        data[i] = IIC_USB_Read_Byte(0);
        
        IIC_USB_Stop();
    } else {
        return -1;
    }
    
    return 0;
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
int8_t FUSB302_D_Read(uint8_t addr, uint8_t * data )
{
    uint8_t ret = 0;
    
    
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    IIC_USB_Send_Byte(addr);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR+1);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }

    *data = IIC_USB_Read_Byte(0);
    
    IIC_USB_Stop();
    
    return 0;
}

/************************************************************
*
* Function name	: FUSB302_D_Write
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
int8_t FUSB302_D_Write(uint8_t addr, uint8_t data )
{
    uint8_t ret =0;
    
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    IIC_USB_Send_Byte(addr);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    
    IIC_USB_Send_Byte(data);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    IIC_USB_Stop();					//产生一个停止条件
	
    return 0;
}

/************************************************************
*
* Function name	: 
* Description	: 
* Parameter		: 
* Return		: 
*	
************************************************************/
int8_t FUSB302_D_WriteN(uint8_t addr, uint8_t * data, uint8_t n)
{
    uint16_t i = 0;
    uint8_t ret =0;
    
    if(data == NULL || n == 0) {
        return -1;
    }
    
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    IIC_USB_Send_Byte(addr);
    ret = IIC_USB_Wait_Ack();
    if(ret != 0) {
        IIC_USB_Stop();
        return -1;
    }
    for (i=0; i<n; i++)
    {
        IIC_USB_Send_Byte(data[i]);
        ret = IIC_USB_Wait_Ack();
        if(ret != 0) {
            IIC_USB_Stop();
            return -1;
        }
    }
    IIC_USB_Stop();					//产生一个停止条件
	
    return 0;
}
