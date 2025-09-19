#include "max17049.h"
#include "drv_iic.h"
#include "delay.h"
#include "stdio.h"
#include "stdbool.h"
#include "conf.h"

/** Private macros -----------------------------------------------------------*/
#define ENABLE_MAX17048_DEBUG   0/**< 启动打印调试*/

/** Private variables --------------------------------------------------------*/
uint16_t Battery_Soc = 0;/**< 电池电量百分比*/
uint16_t Battery_Voltage = 0;/**< 电池电压*/
float Battery_Voltage_float = 0;
static uint8_t Send_Val_Buf[2];
static uint8_t Reg_Val_Buf[2];
/** Private function prototypes ----------------------------------------------*/
#if ENABLE_MAX17048_DEBUG
static void Display_Alarm_Info(uint8_t Alarm_Value);
#endif
static void I2C_State_Reset(void);
static void Power_On_Reset(void);
static uint16_t Read_Vcell_Update(uint32_t Block_Time);
static uint16_t Read_Soc_Update(uint32_t Block_Time);
/** Private user code --------------------------------------------------------*/
/** Private application code -------------------------------------------------*/
/*******************************************************************************
*
*       Static code
*
********************************************************************************
*/
/**
  ******************************************************************
  * @brief   I2C 异常状态恢复
  * @param   [in]None.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-09
  ******************************************************************
  */
static inline void I2C_State_Reset(void)
{
	IIC_Bus_Init();
	delay_ms(1);
}

//0成功
uint8_t spi_transmit(uint8_t dev_addr, uint8_t *data, uint8_t size)
{
	IIC_Bus_Start();
	IIC_Bus_Send_Byte(dev_addr);
	if(IIC_Bus_Wait_Ack())
		return 1;
	for(uint8_t i = 0; i < size; i++)
	{
		IIC_Bus_Send_Byte(*data);
		if(IIC_Bus_Wait_Ack())
			return 1;
		data++;
	}
	IIC_Bus_Stop();
	return 0;
}

//0成功
uint8_t spi_receive(uint8_t dev_addr, uint8_t *data, uint8_t size)
{
	IIC_Bus_Start();
	IIC_Bus_Send_Byte(dev_addr);
	if(IIC_Bus_Wait_Ack())
		return 1;
	for(uint8_t i = 0; i < size; i++)
	{
		if(i != size - 1)
		{
			*data = IIC_Bus_Read_Byte(1);
			data++;
		}
		else
		{
			*data = IIC_Bus_Read_Byte(0);
		}
	}
	IIC_Bus_Stop();
	return 0;
}

/************************************************************
* Function name	: spi_transmit
* Description	: 发送
* Parameter		: 
* @dev_addr : 设备地址
* @data : 待发送数据
* @size : 发送长度
* Return		: 0成功
************************************************************/
uint8_t max17049_spi_transmit(uint8_t dev_addr, uint8_t *data, uint8_t size)
{
	uint8_t ret = 0;
	
	ret = spi_transmit(dev_addr, data, size);
	Voltameter_Port_I2C_MasterTxCpltCallback();
	return ret;
}

/************************************************************
* Function name	: spi_receive
* Description	: 接收
* Parameter		: 
*   @dev_addr : 设备地址
* @data : 待接收数据
* @size : 接收长度
* Return		: 0成功
************************************************************/
uint8_t max17049_spi_receive(uint8_t dev_addr, uint8_t *data, uint8_t size)
{
	uint8_t ret = 0;
	
	ret = spi_receive(dev_addr, data, size);
	Voltameter_Port_I2C_MasterRxCpltCallback();
	return ret;
}

/**
  ******************************************************************
  * @brief   MAX17048 报警信息打印
  * @param   [in]None.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-08
  ******************************************************************
  */
#if ENABLE_MAX17048_DEBUG
static void Display_Alarm_Info(uint8_t Alarm_Value)
{
  if(Alarm_Value & REG_BIT0)
  {
    printf("POWER ON IC NO CONFIG.\r\n");
  }
  if(Alarm_Value & REG_BIT1)
  {
    printf("VCELL HIGH THAN ALRT.VALRTMAX.\r\n");
  }
  if(Alarm_Value & REG_BIT2)
  {
    printf("VCELL LOW THAN ALRT.VALRTMIN.\r\n");
  }
  if(Alarm_Value & REG_BIT3)
  {
    printf("VOLTAGE RESET.\r\n");
  }
  if(Alarm_Value & REG_BIT4)
  {
    printf("SOC LOW THAN CONFIG.ATHD.\r\n");
  }
  if(Alarm_Value & REG_BIT5)
  {
    printf("SOC CHANGE VALUE ARRIVE %%1.\r\n");
  }
  if(Alarm_Value & REG_BIT6)
  {
    printf("ENABLE VOLTAGE RESET ALARM.\r\n");
  }
}
#endif
/**
  ******************************************************************
  * @brief   MAX17048 上电复位
  * @param   [in]None.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-08
  ******************************************************************
  */
static void Power_On_Reset(void)
{
  /*复位上电*/
  uint8_t WriteData[3] = {REG_CMD, 0x54, 0x00};
  max17049_spi_transmit(DEV_ADDR_WRITE, WriteData, 3);
  
  /*Wait*/
  delay_ms(100);
  
  /*快速启动*/
  WriteData[0] = REG_MODE;
  WriteData[1] = 0x00;
  WriteData[2] |= REG_BIT6;

  /*使能休眠模式*/
  WriteData[2] |= REG_BIT5;
  max17049_spi_transmit(DEV_ADDR_WRITE, WriteData, 3);
}

/**
  ******************************************************************
  * @brief   清除MAX17048 报警状态
  * @param   [in]None.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
static void Alarm_State_Reset(void)
{
  uint8_t RegData = 0;
  uint8_t RecData[2] = {0};
  uint8_t SendData[3] = {0};
  
  /*读取报警状态信息*/
  RegData = REG_STATUS;
  max17049_spi_transmit(DEV_ADDR_WRITE, &RegData, 1);
  max17049_spi_receive(DEV_ADDR_READ, RecData, 2);
#if ENABLE_MAX17048_DEBUG  
  printf("Status REG:%02X:VAL:%02X%02X.\r\n", RegData, RecData[0], RecData[1]);
  Display_Alarm_Info(RecData[0]);
#endif
  /*清除报警信息*/
  SendData[0] = RegData;
  SendData[1] = (RecData[0]&(~0x7F));
  SendData[2] = RecData[1];
  max17049_spi_transmit(DEV_ADDR_WRITE, SendData, 3);
#if ENABLE_MAX17048_DEBUG  
  printf("Set Status REG:%02X:VAL:%02X%02X.\r\n", RegData, SendData[1], SendData[2]);
#endif
#if ENABLE_MAX17048_DEBUG  
  max17049_spi_transmit(DEV_ADDR_WRITE, &RegData, 1);
  max17049_spi_receive(DEV_ADDR_READ, RecData, 2);
  printf("After Status REG:%02X:VAL:%02X%02X.\r\n", RegData, RecData[0], RecData[1]);
#endif
  
  /*读取配置信息*/
  RegData = REG_CONFIG;
  max17049_spi_transmit(DEV_ADDR_WRITE, &RegData, 1);
  max17049_spi_receive(DEV_ADDR_READ, RecData, 2);
#if ENABLE_MAX17048_DEBUG  
  printf("Config REG:%02X:VAL:%02X%02X.\r\n", RegData, RecData[0], RecData[1]);
#endif
  /*设置报警阈值 BIT0-4 可设范围1-32% 设置10%则32-10*/
  RecData[1] = ((RecData[1]&0xE0)|(32-10));
  /*清除报警状态位 BIT5*/
  RecData[1] &= (~REG_BIT5);
  SendData[0] = RegData;
  SendData[1] = RecData[0];
  SendData[2] = RecData[1];
  max17049_spi_transmit(DEV_ADDR_WRITE, SendData, 3);
#if ENABLE_MAX17048_DEBUG  
  printf("Set Config REG:%02X:VAL:%02X%02X.\r\n", RegData, SendData[1], SendData[2]);
#endif
#if ENABLE_MAX17048_DEBUG  
  max17049_spi_transmit(DEV_ADDR_WRITE, &RegData, 1);
  max17049_spi_receive(DEV_ADDR_READ, RecData, 2);
  printf("After Config REG:%02X:VAL:%02X%02X.\r\n", RegData, RecData[0], RecData[1]);
#endif

  /*读取版本信息*/
#if ENABLE_MAX17048_DEBUG
  RegData = REG_VERSION;
  max17049_spi_transmit(DEV_ADDR_WRITE, &RegData, 1);
  max17049_spi_receive(DEV_ADDR_READ, RecData, 2);
  printf("Version REG:%02X:VAL:%02X%02X.\r\n", RegData, RecData[0], RecData[1]);
#endif
}

/**
  ******************************************************************
  * @brief   读取MAX17048 Vcell电压数值 78.125uV/Vcell
  * @param   [in]Block_Time 阻塞读取时间
  * @return  电量数据
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
static uint16_t Read_Vcell_Update(uint32_t Block_Time)
{
  Send_Val_Buf[0] = REG_V_CELL;
  if(Block_Time == 0)
  {
    if(MAX17049_IIC_OK != max17049_spi_transmit(DEV_ADDR_WRITE, Send_Val_Buf, 1))
    {
      return Battery_Voltage;
    }
  }
  else if(Block_Time > 0)
  {
    if(MAX17049_IIC_OK != max17049_spi_transmit(DEV_ADDR_WRITE, Send_Val_Buf, 1))
    {
      return Battery_Voltage;
    }
    if(MAX17049_IIC_OK != max17049_spi_receive(DEV_ADDR_READ, Reg_Val_Buf, 2))
    {
      return Battery_Voltage;
    }
    
    Battery_Voltage = (Reg_Val_Buf[0]<<8)+Reg_Val_Buf[1];
    Battery_Voltage = (uint16_t)(((double)Battery_Voltage * 78.125)/1000000);
    return Battery_Voltage;
  }
  return Battery_Voltage;
}

/**
  ******************************************************************
  * @brief   读取MAX17048 SOC(Battery state of charge)电量数值 1%/256
  * @param   [in]Block_Time 阻塞读取时间
  * @return  电量数据
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
static uint16_t Read_Soc_Update(uint32_t Block_Time)
{
  Send_Val_Buf[0] = REG_SOC;
  if(Block_Time == 0)
  {
    if(MAX17049_IIC_OK != max17049_spi_transmit(DEV_ADDR_WRITE, Send_Val_Buf, 1))
    {
      return Battery_Soc;
    }
  }
  else if(Block_Time > 0)
  {
    if(MAX17049_IIC_OK != max17049_spi_transmit(DEV_ADDR_WRITE, Send_Val_Buf, 1))
    {
      I2C_State_Reset();
      return Battery_Soc;
    }
    if(MAX17049_IIC_OK != max17049_spi_receive(DEV_ADDR_READ, Reg_Val_Buf, 2))
    {
      return Battery_Soc;
    }
    uint16_t Battery_Soc_Temp = (Reg_Val_Buf[0]<<8) + Reg_Val_Buf[1];
    Battery_Soc_Temp /= 256;
    Battery_Soc = Battery_Soc_Temp > 100?100:Battery_Soc_Temp;
    return Battery_Soc;
  }
  return Battery_Soc;
}

/** Public application code --------------------------------------------------*/
/*******************************************************************************
*
*       Public code
*
********************************************************************************
*/
/**
  ******************************************************************
  * @brief   I2C发送完成回调
  * @param   [in]None.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
void Voltameter_Port_I2C_MasterTxCpltCallback(void)
{
	/*TODO:READ*/
	spi_receive(DEV_ADDR_READ, Reg_Val_Buf, 2);
	Voltameter_Port_I2C_MasterRxCpltCallback();
}

/**
  ******************************************************************
  * @brief   I2C接收完成回调
  * @param   [in]None.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
void Voltameter_Port_I2C_MasterRxCpltCallback(void)
{
  /*TODO:UPDATE VAL*/
  if(Send_Val_Buf[0] == REG_V_CELL)
  {
    uint16_t Battery_Voltage_Temp = (Reg_Val_Buf[0]<<8)+Reg_Val_Buf[1];
	Battery_Voltage_float = (((double)Battery_Voltage_Temp * 78.125)/1000000) * 2.0f;
    Battery_Voltage_Temp = (uint16_t)(((double)Battery_Voltage_Temp * 78.125)/1000000);
    Battery_Voltage = Battery_Voltage_Temp;
  }
  else if(Send_Val_Buf[0] == REG_SOC)
  {
    uint16_t Battery_Soc_Temp = (Reg_Val_Buf[0]<<8) + Reg_Val_Buf[1];
    Battery_Soc_Temp /= 256;
    Battery_Soc = Battery_Soc_Temp > 100?100:Battery_Soc_Temp;
  }
}

/**
  ******************************************************************
  * @brief   获取电池电量及电压信息
  * @param   [in]None
  * @return  电量数据
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
uint16_t Voltameter_Port_Get_Battery_Electric_Quantity(void)
{
  Read_Soc_Update(10);
  Read_Vcell_Update(0);
  return Battery_Soc;
}

#if (HANDWARE_CH224 == 0)
/**
  ******************************************************************
  * @brief   获取电池充电状态
  * @param   [in]None
  * @return  1 为充电状态
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
uint8_t Voltameter_Port_Get_Battery_Charge_State(void)
{
  if(LL_GPIO_IsInputPinSet(TYPEC_INT_GPIO_Port, TYPEC_INT_Pin) == 0)
  {
    return 1;
  }
  else
  {
    return 0;
  }
}
#endif
/**
  ******************************************************************
  * @brief   MAX17048 休眠设置
  * @param   [in]Sleep_En 睡眠使能.
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-07-07
  ******************************************************************
  */
void Voltameter_Port_OnOff_Sleep(bool Sleep_En)
{ 
  uint8_t RegData = 0;
  uint8_t RecData[2] = {0};
  uint8_t SendData[3] = {0};

  /*读取配置信息*/
  RegData = REG_CONFIG;
  max17049_spi_transmit(DEV_ADDR_WRITE, &RegData, 1);
  max17049_spi_receive(DEV_ADDR_READ, RecData, 2);
#if ENABLE_MAX17048_DEBUG  
  printf("Config REG:%02X:VAL:%02X%02X.\r\n", RegData, RecData[0], RecData[1]);
#endif

  SendData[1] = RegData;
  SendData[1] = RecData[0];
  SendData[2] = RecData[1];

  if(Sleep_En == true)
  {
    /*进入休眠 config.sleep = 1*/
    SendData[1] |= REG_BIT7;
  }
  else
  {
    /*退出休眠 config.sleep = 0*/
    SendData[1] &= ~REG_BIT7;
  }

  max17049_spi_transmit(DEV_ADDR_WRITE, SendData, 3);
}

/**
  ******************************************************************
  * @brief   电池监控接口初始化
  * @param   [in]None
  * @return  None.
  * @author  aron566
  * @version V1.0
  * @date    2021-03-04
  ******************************************************************
  */
void Voltameter_Port_Init(void)
{
  /*上电复位MAX17048*/
  Power_On_Reset();
  
  /*报警复位*/
  Alarm_State_Reset();
}
