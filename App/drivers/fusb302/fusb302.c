#include "fusb302.h"
#include "fusb302_drv.h"
#include "string.h"
#include "conf.h"
#ifdef FUSB302_CCHANDSHAKE_ENABLE
#include "fusb302_cchandshake.h"
#endif
#ifdef FUSB302_CORE_ENABLE
#include "fusb302_core.h"
#endif
#ifdef FUSB302_TEST_ENABLE
#include "fusb302_test.h"
#endif


/************************************************************
*
* Function name	: Fusb302_Init
* Description	: 芯片初始化
* Parameter		:
* Return		:
*
************************************************************/
void Fusb302_Init(void)
{
//    IIC_Init_Check_USB302();
//    FUSB302_drv_init_function(); // 初始化
    #ifdef FUSB302_CORE_ENABLE
    FUSB302_drv_init_function(); // 初始化
    #endif
    #ifdef FUSB302_CCHANDSHAKE_ENABLE
    CCHandshake_init();
    #endif
    #ifdef FUSB302_TEST_ENABLE
    fusb302_init_function();
    #endif
//    
    
//    setReg(FUSB302_REG_RESET,     0x01); // 复位芯片
//    setReg(FUSB302_REG_POWER,     0x0F); // 开启全部电源
//    setReg(FUSB302_REG_CONTORL1,  0x04); // 自清除位来刷新接收的FIFO的内容
////  setReg(FUSB302_REG_SWITCHES0, 0x0B); // CC1上的设备下拉；CC2上的设备下拉；使用测量块来监视或测量电压CC2
//    setReg(FUSB302_REG_SWITCHES0, 0x07); // CC1上的设备下拉；CC2上的设备下拉；使用测量块来监视或测量电压CC1
////  setReg(FUSB302_REG_SWITCHES1, 0x26); // 启用CC2引脚上的BMC传输驱动;AUTO_CRC;GoodCRC确认包：2.0
//    setReg(FUSB302_REG_SWITCHES1, 0x25); // 启用CC1引脚上的BMC传输驱动;AUTO_CRC;GoodCRC确认包：2.0
    
    /* 初始化 */
    
//	sendPacket(0, 2, 0, 1, 0, 0x7, NULL);
//  while ( getReg(0x41) & 0x20 ) {
//    delay_ms(1);
//  }
//  receivePacket();
//  while ( getReg(0x41) & 0x20 ) {
//    delay_ms(1);
//  }
//  receivePacket();
//	reg = getReg(0X41);

//	delay_ms(1000);
//	temp_buf[0] = 0x64;
//  temp_buf[1] = 0x90;
//  temp_buf[2] = 0x01;
//  temp_buf[3] = 0x20;
//  sendPacket(1, 3, 0, 1, 0, 0x2, temp_buf);
//	delay_ms(1000);
//	while ( getReg(0x41) & 0x20)
//	{
//    delay_ms(1);
//  }
//  receivePacket();
//  while ( getReg(0x41) & 0x20)
//	{
//    delay_ms(1);
//  }
//  receivePacket();

//  readAllRegs();
}

#if 0

uint8_t tx_buf[80];
uint8_t rx_buf[80];
uint8_t temp_buf[80];


static void setReg(uint8_t addr, uint8_t value)
{
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);     	//发送写器件指令
    if(IIC_USB_Wait_Ack()) return;
    IIC_USB_Send_Byte(addr);   			//发送寄存器地址
    if(IIC_USB_Wait_Ack()) return;
    IIC_USB_Send_Byte(value);     		//发送值
    if(IIC_USB_Wait_Ack()) return;
    IIC_USB_Stop();						//产生一个停止条件
}



static uint8_t getReg(uint8_t addr)
{
    uint8_t temp=0;
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);	//发送写器件指令
    temp=IIC_USB_Wait_Ack();
    IIC_USB_Send_Byte(addr);   		//发送寄存器地址

    temp=IIC_USB_Wait_Ack();
    IIC_USB_Start();  	 	   		//重新启动
    IIC_USB_Send_Byte(PD_ADDR+1);	//发送读器件指令

    temp=IIC_USB_Wait_Ack();
    temp=IIC_USB_Read_Byte(0);		//读取一个字节,不继续再读,发送NAK

    IIC_USB_Stop();					//产生一个停止条件
    return temp;				//返回读到的值
}

static void sendBytes(uint8_t *data, uint16_t length)
{
    if (length > 0)
    {
        IIC_USB_Send_Byte(PD_ADDR);
        IIC_USB_Wait_Ack();
        IIC_USB_Send_Byte(0x43);
        IIC_USB_Wait_Ack();
        for (uint16_t i=0; i<length; i++)
        {
            IIC_USB_Send_Byte(data[i]);
            IIC_USB_Wait_Ack();
        }
        IIC_USB_Stop();					//产生一个停止条件
    }
}


#if 1

void receiveBytes(uint8_t *data, uint16_t length)
{
    if (length > 0)
    {
        IIC_USB_Start();
        IIC_USB_Send_Byte(PD_ADDR);
        IIC_USB_Wait_Ack();
        IIC_USB_Send_Byte(0x43);
        IIC_USB_Wait_Ack();
        IIC_USB_Start();
        IIC_USB_Send_Byte(PD_ADDR+1);
        IIC_USB_Wait_Ack();

        for (uint16_t i=0; i<length; i++)
        {
            data[i] = IIC_USB_Read_Byte(1);
        }
    }
}

int8_t receivePacket(void)
{
    uint8_t num_data_objects;
    uint8_t message_id;
    uint8_t port_power_role;
    uint8_t spec_rev;
    uint8_t port_data_role;
    uint8_t message_type;

    receiveBytes(rx_buf, 1);
    if (rx_buf[0] != 0xE0) {
        // implement other features later
        return -1;
    }

    receiveBytes(rx_buf, 2);

    num_data_objects = ((rx_buf[1] & 0x70) >> 4);
    message_id       = ((rx_buf[1] & 0x0E) >> 1);
    port_power_role  = (rx_buf[1] & 0x01);
    spec_rev         = ((rx_buf[0] & 0xC0) >> 6);
    port_data_role   = ((rx_buf[0] & 0x10) >> 5);
    message_type     = (rx_buf[0] & 0x0F);

    receiveBytes(rx_buf, (num_data_objects*4));
    // each data object is 32 bits
    // CRC-32
    receiveBytes(rx_buf, 4);

    return 0;
}
#endif
void sendPacket(
    uint8_t num_data_objects,
    uint8_t message_id,
    uint8_t port_power_role,
    uint8_t spec_rev,
    uint8_t port_data_role,
    uint8_t message_type,
    uint8_t *data_objects )
{

    uint8_t temp;
    tx_buf[0]  = 0x12; // SOP, see USB-PD2.0 page 108
    tx_buf[1]  = 0x12;
    tx_buf[2]  = 0x12;
    tx_buf[3]  = 0x13;
    tx_buf[4]  = (0x80 | (2 + (4*(num_data_objects & 0x1F))));
    tx_buf[5]  = (message_type & 0x0F);
    tx_buf[5] |= ((port_data_role & 0x01) << 5);
    tx_buf[5] |= ((spec_rev & 0x03) << 6);
    tx_buf[6]  = (port_power_role & 0x01);
    tx_buf[6] |= ((message_id & 0x07) << 1);
    tx_buf[6] |= ((num_data_objects & 0x07) << 4);


    temp = 7;
    for(uint8_t i=0; i<num_data_objects; i++) {
        tx_buf[temp]   = data_objects[(4*i)];
        tx_buf[temp+1] = data_objects[(4*i)+1];
        tx_buf[temp+2] = data_objects[(4*i)+2];
        tx_buf[temp+3] = data_objects[(4*i)+3];
        temp += 4;
    }

    tx_buf[temp] = 0xFF; // CRC
    tx_buf[temp+1] = 0x14; // EOP
    tx_buf[temp+2] = 0xFE; // TXOFF

    temp = getReg(0x06);
    sendBytes(tx_buf, (10+(4*(num_data_objects & 0x1F))) );
    setReg(0x06, (temp | (0x01))); // Flip on TX_START
    
}
#endif

