#include "fusb302.h"
#include "fusb302_drv.h"
#include "delay.h"
#include "fusb302_cchandshake.h"
#include "stdbool.h"
#include "fusb302_pd.h"
#include "string.h"
#include "iocontrol.h"
#include "main.h"


#ifdef FUSB302_CCHANDSHAKE_ENABLE

#ifdef PARSE_PD_DATA_ENABLE
uint16_t volatandcurrent[5][2] = {0};
#endif

typedef enum {
    PD_State_Disabled,
    PD_State_HardReset,
    PD_State_Reset,
    PD_State_Idle,
    PD_State_Rx,
    PD_State_AwaitGoodCRC,
    PD_State_Resend,
} PD_State_t;

static bool read( FUSB302_D_Register_t reg, uint8_t * value );
static bool write( FUSB302_D_Register_t reg, uint8_t value );

static bool readAll( void );
static bool readStatus( void );
static bool configure( void );

static void typeC_core( void );

static bool readCCVoltageLevel( uint8_t * bc_lvl );
static bool enableSink( CCHandshake_CC_t cc );
static bool disableSink();


static void pd_core( void );
static void pd_init( void );
static void pd_deinit( void );
static bool pd_hasMessage( void );
static bool pd_getMessage( PD_Message_t * message );
static bool pd_sendMessage( PD_Message_t * message, PD_State_t (*onAcknowledged)( PD_Message_t * message) );
static PD_State_t pd_processMessage( PD_Message_t * message );
static PD_State_t pd_onSourceCapabilities( PD_Message_t * message );
static void pd_createRequest( PD_Message_t * message );
static void pd_hardreset( void );
static void pd_reset( void );
static void pd_flushRxFifo( void );
static void pd_flushTxFifo( void );
static void pd_startTx( void );
static void PD_newMessage( PD_Message_t * message, uint8_t numberOfDataObjects, uint8_t messageId, uint16_t powerRole, uint16_t specRev, uint16_t dataRole, uint16_t commandCode, PD_DataObject_t * dataObjects );
static inline uint8_t pd_nextTxMessageId( void );

FUSB302_D_Registers_st Registers;
CCHandshake_CC_t ConnectedCC;

struct {
    volatile PD_State_t State;
    struct {
        uint8_t MessageId;
        PD_Message_t Message;
        bool HasData;
    } Rx;
    struct {
        uint8_t MessageId;
        PD_Message_t Message;
        PD_State_t (*OnAcknowledged)( PD_Message_t * message );
//		TimerTime_t SentTs;
        uint8_t SendAttempts;
    } Tx;
    struct {
        uint8_t NSourceCapabilities;
        PD_DataObject_t SourceCapabilities[PD_MESSAGE_MAX_OBJECTS];

        uint8_t BestCapIndex;
//		PD_DataObject_t BestCap;
    } Power;

} PD;


#if 1
/************************************************************
*
* Function name	: CCHandshake_core
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
void CCHandshake_core( void )
{
    readStatus(); // 读取状态
    typeC_core();
    pd_core();
}



/************************************************************
*
* Function name	: CCHandshake_deinit
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
void CCHandshake_deinit( void )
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
CCHandshake_CC_t CCHandshake_getOrientation( void )
{
    return ConnectedCC;
}

/************************************************************
*
* Function name	: CCHandshake_init
* Description	: 初始化
* Parameter		:
* Return		:
*
************************************************************/
void CCHandshake_init( void )
{
    ConnectedCC = CCHandshake_CC_None;

    write( FUSB302_D_Register_Reset, FUSB302_D_Reset_SW_RES );

    if (readAll() == false)
    {

    }
    if (configure() == false)
    {

    }

    PD.State = PD_State_Disabled;
}






/************************************************************
*
* Function name	:
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool configure( void )
{
    /* 复位 */
    write( FUSB302_D_Register_Reset, FUSB302_D_Reset_SW_RES );

    /* CONTROL3: */
    read( FUSB302_D_Register_Control3, &Registers.Control3);
    Registers.Control3 |= FUSB302_D_Control3_AUTO_RETRY;
    Registers.Control3 |= 3<<1;
    write( FUSB302_D_Register_Control3, Registers.Control3 );

    /* MASK中断屏蔽 */
    Registers.Mask1 = FUSB302_D_Mask1_ALL;
    Registers.Mask1 &= ~FUSB302_D_Mask1_M_BC_LVL;
    Registers.Mask1 &= ~FUSB302_D_Mask1_M_COLLISION;
    Registers.Mask1 &= ~FUSB302_D_Mask1_M_ALERT;
    Registers.Mask1 &= ~FUSB302_D_Mask1_M_CRC_CHK;
    write( FUSB302_D_Register_Mask1, Registers.Mask1 );

    /* MASKA中断屏蔽 */
    Registers.Maska = FUSB302_D_Maska_ALL;
    Registers.Maska &=~ FUSB302_D_Maska_M_RETRYFAIL;
    Registers.Maska &=~ FUSB302_D_Maska_M_HARDSENT;
    Registers.Maska &=~ FUSB302_D_Maska_M_TXSENT;
    Registers.Maska &=~ FUSB302_D_Maska_M_HARDRST;
    write( FUSB302_D_Register_Maska, Registers.Maska );


    /* MASKB中断屏蔽 */
    Registers.Maskb = FUSB302_D_Maskb_ALL;
    Registers.Maskb &=~ FUSB302_D_Maskb_M_GCRCSENT;
    write( FUSB302_D_Register_Maskb, Registers.Maskb );

    /* 中断使能 */
    read( FUSB302_D_Register_Control1, &Registers.Control1);
    Registers.Control0 &=~ FUSB302_D_Control0_INT_MASK;
    write( FUSB302_D_Register_Control1, Registers.Control1 );

    /* VCONN默认配置 */


    /* 启动GOODCRC自动 */
    read( FUSB302_D_Register_Switches1, &Registers.Switches1);
    Registers.Switches1 |= FUSB302_D_Switches1_AUTO_CRC;
    Registers.Switches1 |= FUSB302_D_Switches1_SPECREV_Rev2_0;
    write( FUSB302_D_Register_Switches1, Registers.Switches1 );

    /* 启动电源 */
    Registers.Power = FUSB302_D_Power_PWR_MASK;
    write( FUSB302_D_Register_Power, Registers.Power );
#if 0
    // enable high current mode
    // if we were using the interrupt pin, also set FUSB302_D_Control0_INT_MASK (don't forget to optionally set TOG_RD_ONLY)
//	Registers.Control0 = (Registers.Control0 & ~FUSB302_D_Control0_HOST_CUR_MASK) | FUSB302_D_Control0_HOST_CUR_HighCurrentMode;

    //	Registers.Control0 &= ~FUSB302_D_Control0_AUTO_PRE; // is 0 by default
//	if (write( FUSB302_D_Register_Control0, Registers.Control0 ) == false) return false;

    // ON SEMI also sets TOC_USRC_EXIT of "undocumented control 4"

    // enable sink polling
//	read( FUSB302_D_Register_Control2 ,&Registers.Control2);
//	Registers.Control2 = FUSB302_D_Control2_MODE_SnkPolling | FUSB302_D_Control2_TOGGLE;
//	if (write( FUSB302_D_Register_Control2 ,Registers.Control2) == false) {
//        return false;
//    }

    /* 自动CRC */
    Registers.Switches1 = FUSB302_D_Switches1_POWERROLE_Sink | FUSB302_D_Switches1_DATAROLE_Sink | FUSB302_D_Switches1_SPECREV_Rev2_0 | FUSB302_D_Switches1_AUTO_CRC;
    if (write( FUSB302_D_Register_Switches1, Registers.Switches1 ) == false) {
        return false;
    }
//	DBG("configure Switches1 %02x\n", Registers.Switches1 );

    /* 自动硬件复位 自动软件复位 自动重试 3次重发 */
    Registers.Control3 |= FUSB302_D_Control3_AUTO_HARDRESET | FUSB302_D_Control3_AUTO_SOFTRESET | FUSB302_D_Control3_AUTO_RETRY | (0xFF & FUSB302_D_Control3_N_RETRIES_MASK);
    if (write( FUSB302_D_Register_Control3, Registers.Control3 ) == false) {
        return false;
    }

    // disable all interrupts
    /* 屏蔽所以中断 */
    Registers.Mask1 = FUSB302_D_Mask1_ALL;
    if (write( FUSB302_D_Register_Mask1, Registers.Mask1 ) == false) {
        return false;
    }
    Registers.Maska = FUSB302_D_Maska_ALL;
    if (write( FUSB302_D_Register_Maska, Registers.Maska ) == false) {
        return false;
    }
    Registers.Maskb = FUSB302_D_Maskb_ALL;
    if (write( FUSB302_D_Register_Maskb, Registers.Maskb ) == false) {
        return false;
    }


    // enable all power except internal oscillator
    /* 开启电源 */
    Registers.Power = FUSB302_D_Power_PWR_MASK;// & ~FUSB302_D_Power_PWR_InternalOscillator;
    if (write( FUSB302_D_Register_Power, Registers.Power ) == false) {
        return false;
    }
#endif
    return true;
}





/************************************************************
*
* Function name	:
* Description	: Tries to detect which cc pin has voltage
*               : WARNING: resets Switches0 register
* Parameter		:
* Return		:
*
************************************************************/
int8_t detectCCPinSink(CCHandshake_CC_t *result )
{
    static uint8_t state = 0;
    static uint8_t count = 0;

    int8_t  ret = 0;
    uint8_t BC_LVL;
//    uint8_t temp = 0;

    switch(state) {
    case 0:
        /* 开启CC1检测:CC1、CC2下拉，CC1检测 */
        Registers.Switches0 = (Registers.Switches0 & ~FUSB302_D_Switches0_MEAS_CC_MASK) | FUSB302_D_Switches0_MEAS_CC1
                              | FUSB302_D_Switches0_PDWN2 | FUSB302_D_Switches0_PDWN1;
        ret = write( FUSB302_D_Register_Switches0, Registers.Switches0 );
        if(ret == false) {
            state = 0;
            *result = CCHandshake_CC_None;
            ret = 1;
            break;
        }
        state = 1;
        count = 0;
        break;
    case 1: // DELAY_MS(250)
        if((++count) >= 25) {
            state = 2;
            count = 0;
        }
        break;
    case 2:
        // get measurement
        if (readCCVoltageLevel( &BC_LVL ) == false)
        {
            state = 0;
            *result = CCHandshake_CC_None;
            ret = 1;
            break;
        }
        if ( BC_LVL > FUSB302_D_Status0_BC_LVL_LessThan200mV )
        {
            state = 0;
            *result = CCHandshake_CC_1;
            ret = 1;
            break;
        }
        // enable measurement on cc2
        Registers.Switches0 = (Registers.Switches0 & ~FUSB302_D_Switches0_MEAS_CC_MASK) | FUSB302_D_Switches0_MEAS_CC2
                              | FUSB302_D_Switches0_PDWN2 | FUSB302_D_Switches0_PDWN1;
        write( FUSB302_D_Register_Switches0, Registers.Switches0 );
        state = 3;
        count = 0;
        break;
    case 3:
        if((++count) >= 10) {
            state = 4;
            count = 0;
        }
        break;
    case 4:
        // get measurement
        if (readCCVoltageLevel( &BC_LVL ) == false)
        {
            state = 0;
            *result = CCHandshake_CC_None;
            ret = 1;
            break;
        }
        if ( BC_LVL > FUSB302_D_Status0_BC_LVL_LessThan200mV )
        {
            state = 0;
            *result = CCHandshake_CC_2;
            ret = 1;
            break;
        }
        state = 0;
        *result = CCHandshake_CC_None;
        ret = 1;
        break;
    default:
        state = 0;
        count = 0;
        break;

    }

    return ret;
}

/************************************************************
*
* Function name	:
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool disableSink()
{
    // disable TXCCx
    Registers.Switches1 &= ~FUSB302_D_Switches1_TXCC_MASK;
    write( FUSB302_D_Register_Switches1, Registers.Switches1 );

    // disable CC
    Registers.Switches0 &= ~FUSB302_D_Switches0_MEAS_CC_MASK;
    write( FUSB302_D_Register_Switches0, Registers.Switches0 );

    return true;
}

/************************************************************
*
* Function name	: enableSink
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool enableSink( CCHandshake_CC_t cc )
{
    if (cc == CCHandshake_CC_None)
    {
        return false;
    }

    // enable meas and txcc
    if (cc == CCHandshake_CC_1)
    {
        Registers.Switches0 = ((Registers.Switches0 & (~FUSB302_D_Switches0_MEAS_CC_MASK)) | FUSB302_D_Switches0_MEAS_CC1);
        Registers.Switches1 = (Registers.Switches1 & ~FUSB302_D_Switches1_TXCC_MASK) | FUSB302_D_Switches1_TXCC1;
    }
    else if (cc == CCHandshake_CC_2)
    {
        Registers.Switches0 = ((Registers.Switches0 & ~FUSB302_D_Switches0_MEAS_CC_MASK) | FUSB302_D_Switches0_MEAS_CC2);
        Registers.Switches1 = (Registers.Switches1 & ~(FUSB302_D_Switches1_TXCC_MASK)) | FUSB302_D_Switches1_TXCC2;
    }

    if (write( FUSB302_D_Register_Switches0, Registers.Switches0 ) == false) return false;
    if (write( FUSB302_D_Register_Switches1, Registers.Switches1 ) == false) return false;


    return true;
}
#endif


#if 1 // PD
static inline void pd_clearTx( void )
{
    memset( (uint8_t*)&PD.Tx.Message, 0, sizeof(PD_Message_t) );
}


static void pd_core( void )
{
    #ifdef PARSE_PD_DATA_ENABLE
    uint8_t index = 0;
    uint16_t cachevol = 0, cachecur = 0;
    #endif

    if (PD.State == PD_State_Disabled)
    {
        return;
    }


//    if ( (Registers.Status1 & FUSB302_D_Status1_RX_EMPTY ) == FUSB302_D_Status1_RX_EMPTY) {

//    }
//    if ( (Registers.Status1 & FUSB302_D_Status1_RX_FULL ) == FUSB302_D_Status1_RX_FULL) {

//    }
//    if ( (Registers.Status1 & FUSB302_D_Status1_TX_EMPTY ) == FUSB302_D_Status1_TX_EMPTY) {

//    }
//    if ( (Registers.Status1 & FUSB302_D_Status1_TX_FULL ) == FUSB302_D_Status1_TX_FULL) {

//    }

//    if ( (Registers.Interrupt & FUSB302_D_Interrupt_I_COLLISION) == FUSB302_D_Interrupt_I_COLLISION )
//    {

//    }
//    if ( (Registers.Interrupt & FUSB302_D_Interrupt_I_ACTIVITY) == FUSB302_D_Interrupt_I_ACTIVITY )
//    {
//        /* 有数据 */
//        PD.State = PD_State_Rx;
//    }
//    if ( (Registers.Interrupt & FUSB302_D_Interrupt_I_CRC_CHK) == FUSB302_D_Interrupt_I_CRC_CHK )
//    {
//        /* 有数据 */
//        PD.State = PD_State_Rx;

//    }
//    if ( (Registers.Interrupt & FUSB302_D_Interrupt_I_ALERT) == FUSB302_D_Interrupt_I_ALERT )
//    {

//    }

//    if ( (Registers.Interrupta & FUSB302_D_Interrupta_I_SOFTFAIL ) == FUSB302_D_Interrupta_I_SOFTFAIL) {

//    }
//    if ( (Registers.Interrupta & FUSB302_D_Interrupta_I_RETRYFAIL ) == FUSB302_D_Interrupta_I_RETRYFAIL) {

//    }
//    if ( (Registers.Interrupta & FUSB302_D_Interrupta_I_HARDSENT ) == FUSB302_D_Interrupta_I_HARDSENT) {

//    }
//    if ( (Registers.Interrupta & FUSB302_D_Interrupta_I_TXSENT ) == FUSB302_D_Interrupta_I_TXSENT) {

//    }
//    if ( (Registers.Interrupta & FUSB302_D_Interrupta_I_SOFTRST ) == FUSB302_D_Interrupta_I_SOFTRST) {

//    }
//    if ( (Registers.Interrupta & FUSB302_D_Interrupta_I_HARDRST  ) == FUSB302_D_Interrupta_I_HARDRST) {

//    }

    if ( (Registers.Interruptb & FUSB302_D_Interruptb_I_GCRCSENT ) == FUSB302_D_Interruptb_I_GCRCSENT) {

        PD.State = PD_State_Rx;
    }



    PD_DataObject_t request = { .Value = 0 };

    switch( PD.State )
    {
    // this is only here to suppress the compiler warning
    case PD_State_Disabled:
    {
        // do nothing
        break;
    }

    case PD_State_HardReset:
    {
        pd_hardreset();

        delay_ms(1);

        PD.State = PD_State_Reset;
        break;
    }

    case PD_State_Reset:
    {

        pd_reset();

        pd_flushRxFifo();
        pd_flushTxFifo();

        // try to get source capabilities
        pd_clearTx();

        PD_newMessage(  &PD.Tx.Message,
                        0,
                        pd_nextTxMessageId(),
                        PD_HeaderWord_PowerRole_Sink,
                        PD_HeaderWord_SpecRev_2_0,
                        PD_HeaderWord_DataRole_Sink,
                        PD_ControlCommand_GetSourceCap,
                        NULL );


        pd_sendMessage( &PD.Tx.Message,
                        NULL );

        PD.Tx.SendAttempts = 0;
        break;
    }

    case PD_State_Idle:
    {

        // if neither empty nor full there is data pending
        if ((Registers.Status1 & FUSB302_D_Status1_TX_EMPTY ) != FUSB302_D_Status1_TX_EMPTY &&
                (Registers.Status1 & FUSB302_D_Status1_TX_FULL ) != FUSB302_D_Status1_TX_FULL )
        {
            
        }

        break;
    }

    case PD_State_Rx:
    {
        /* 获取PD数据 */
        if (pd_getMessage( &PD.Rx.Message ) == false)
        {
            PD.State = PD_State_Idle;
            return;
        }
        
        /* 配置PD数据 */
        PD.State = pd_processMessage( &PD.Rx.Message );
        #ifdef PARSE_PD_DATA_ENABLE
        for(index=0; index<5; index++) {
            *((uint8_t *)&cachecur)    = PD.Rx.Message.DataObjects[index].Bytes[0];        //低位
            *((uint8_t *)&cachecur+1)  = PD.Rx.Message.DataObjects[index].Bytes[1] & 0x03; //高位
            *((uint8_t *)&cachevol  )  = PD.Rx.Message.DataObjects[index].Bytes[1] & 0xFC; //低位
            *((uint8_t *)&cachevol+ 1) = PD.Rx.Message.DataObjects[index].Bytes[2] & 0x0F; //高位
            cachevol >>= 2;
            cachevol *= 5;
            volatandcurrent[index][0] = cachevol;
            volatandcurrent[index][1] = cachecur;

        }
        #endif

        break;
    }


    default:
        PD.State = PD_State_Reset;
    }

//    pd_processMessage();
}



static void pd_hardreset( void )
{
    PD.Tx.MessageId = 2;

//	read(FUSB302_D_Register_Control3);
    Registers.Control3 |= FUSB302_D_Control3_SEND_HARD_RESET;
    write(FUSB302_D_Register_Control3, Registers.Control3);
    Registers.Control3 &= ~FUSB302_D_Control3_SEND_HARD_RESET;
}








//static void pd_setRoles( CCHandshake_PD_Role_t powerRole, CCHandshake_PD_Role_t dataRole )
//{
//	read( FUSB302_D_Register_Switches1 );
//
//	// clear bits
//	Registers.Switches1 &= ~(FUSB302_D_Switches1_POWERROLE | FUSB302_D_Switches1_DATAROLE);
//
//	if (powerRole == CCHandshake_PD_Role_Source)
//	{
//		Registers.Switches1 |= FUSB302_D_Switches1_POWERROLE_Source;
//	}
//	else
//	{
//		Registers.Switches1 |= FUSB302_D_Switches1_POWERROLE_Sink;
//	}
//
//	if (dataRole == CCHandshake_PD_Role_Source)
//	{
//		Registers.Switches1 |= FUSB302_D_Switches1_DATAROLE_Source;
//	}
//	else
//	{
//		Registers.Switches1 |= FUSB302_D_Switches1_DATAROLE_Sink;
//	}
//
//	write( FUSB302_D_Register_Switches1 );
//}
//
//static void pd_setAutoGoodCrc( bool enabled )
//{
//	read( FUSB302_D_Register_Switches1 );
//
//	Registers.Switches1 &= ~FUSB302_D_Switches1_AUTO_CRC;
//
//	if (enabled)
//	{
//		Registers.Switches1 |= FUSB302_D_Switches1_AUTO_CRC;
//	}
//
//	write( FUSB302_D_Register_Switches1 );
//}









static void pd_createRequest( PD_Message_t * message )
{

    // abort if we did not get a valid capability
    if (PD.Power.BestCapIndex == 0)
    {
        return;
    }


    uint32_t caps;
    uint32_t bestPower = 0;
    uint32_t v,p,c;

    // make request

    PD_DataObject_t request = { .Value = 0 };

    caps = PD.Power.SourceCapabilities[ PD.Power.BestCapIndex - 1 ].Value;

    switch( caps & PDO_SrcCap_SupplyType_MASK )
    {
    case PDO_SrcCap_SupplyType_Fixed:
    {

        v = PDO_SrcCap_Fixed_getVoltage_50mV(caps);
        c = PDO_SrcCap_Fixed_getMaxCurrent_10mA(caps);

        if ( 10 * c > PD_REQUEST_MAX_MILLIAMP )
        {
            c = PD_REQUEST_MAX_MILLIAMP / 10;
        }

        request.Value = PDO_Req_Fixed_NoUSBSuspend;
        request.Value |= PDO_Req_Fixed_setObjectPosBits( PD.Power.BestCapIndex );
        request.Value |= PDO_Req_Fixed_setOperatingCurrent_10mABits( c );
        request.Value |= PDO_Req_Fixed_setMaxOpCur_10mABits( c );
        break;
    }
    }


    PD_newMessage( message, 1, pd_nextTxMessageId(), PD_HeaderWord_PowerRole_Sink, PD_HeaderWord_SpecRev_2_0, PD_HeaderWord_DataRole_Sink, PD_DataCommand_Request, &request );
}




static void pd_flushRxFifo( void )
{
//	read( FUSB302_D_Register_Control1 );

    Registers.Control1 |= FUSB302_D_Control1_RX_FLUSH;

    write( FUSB302_D_Register_Control1, Registers.Control1 );

    // clear bit again
    Registers.Control1 &= ~FUSB302_D_Control1_RX_FLUSH;
}



static void pd_flushTxFifo( void )
{
//	read( FUSB302_D_Register_Control0 );

    Registers.Control0 |= FUSB302_D_Control0_TX_FLUSH;

    write( FUSB302_D_Register_Control0, Registers.Control0 );

    // clear bit again
    Registers.Control0 &= ~FUSB302_D_Control0_TX_FLUSH;
}

static bool pd_getMessage( PD_Message_t * message )
{
    uint8_t token;

    do {

        token = 0;

        if (FUSB302_D_Read( FUSB302_D_Register_FIFOs, &token ) == FUSB302_D_ERROR)
        {
            return false;
        }

//		DBG(" %02x \n", addr);

        // discard and abort if not right type
        if ( (token & FUSB302_D_RxFIFOToken_MASK) != FUSB302_D_RxFIFOToken_SOP)
        {
//			return false;
            read( FUSB302_D_Register_Status1, &Registers.Status1 );
            if ((Registers.Status1 & FUSB302_D_Status1_RX_EMPTY) == FUSB302_D_Status1_RX_EMPTY)
            {
                return false;
            }
        }
        else
        {
//			DBG("- %02x\n", token);
            break;
        }

//		read( FUSB302_D_Register_Status1 );

    } while (1);

    uint8_t header[2] = {0,0};

    if (FUS302_D_ReadN( FUSB302_D_Register_FIFOs, &header[0], 2 ) == FUSB302_D_ERROR)
    {

        return false;
    }

    message->Header.Bytes[0] = header[0];
    message->Header.Bytes[1] = header[1];
//	le_to_u16( &message->Header.Word, header );

    PD.Rx.MessageId = PD_HeaderWord_getMessageId( message->Header.Word );
//	PD.Tx.MessageId = PD.Rx.MessageId + 1;

//	DBG("RX tkn %02x hdr %02x%02x\n", token, message->Header.Bytes[0], message->Header.Bytes[1] );

    uint8_t N = PD_HeaderWord_getNumberOfDataObjects( message->Header.Word );

    if (N > 0)
    {
        uint8_t buf[PD_MESSAGE_MAX_OBJECTS * sizeof(PD_DataObject_t)];
        memset( buf, 0, PD_MESSAGE_MAX_OBJECTS * sizeof(PD_DataObject_t) );

        if (FUS302_D_ReadN( FUSB302_D_Register_FIFOs, &buf[0], sizeof(PD_DataObject_t) * N ) == FUSB302_D_ERROR)
//		if (FUS302_D_ReadN( FUSB302_D_Register_FIFOs, &message->DataObjects[0], sizeof(PD_DataObject_t) * N ) == FUSB302_D_ERROR)
        {

            return false;
        }

        for(uint8_t n = 0; n < N; n++)
        {
//			message->DataObjects[n] = buf[n*sizeof(PD_DataObject_t)];
            message->DataObjects[n].Bytes[0] = buf[n*sizeof(PD_DataObject_t)];
            message->DataObjects[n].Bytes[1] = buf[n*sizeof(PD_DataObject_t)+1];
            message->DataObjects[n].Bytes[2] = buf[n*sizeof(PD_DataObject_t)+2];
            message->DataObjects[n].Bytes[3] = buf[n*sizeof(PD_DataObject_t)+3];

//			le_to_u32( &message->DataObjects[n], &buf[n*sizeof(PD_DataObject_t)] );

//			DBG("%08x vs %02x%02x%02x%02x\n",
//					message->DataObjects[n],
//					buf[n*sizeof(PD_DataObject_t)],
//					buf[n*sizeof(PD_DataObject_t)+1],
//					buf[n*sizeof(PD_DataObject_t)+2],
//					buf[n*sizeof(PD_DataObject_t)+3]);
        }


    }


    uint32_t crc32_temp = 0;
    uint8_t crc32[4] = {0,0,0,0};

    if (FUS302_D_ReadN( FUSB302_D_Register_FIFOs, &crc32[0], 4 ) == FUSB302_D_ERROR)
    {
        return false;
    }

    crc32_temp = crc32[3];
    crc32_temp = crc32_temp<<8|crc32[2];
    crc32_temp = crc32_temp<<8|crc32[1];
    crc32_temp = crc32_temp<<8|crc32[0];

    message->Crc32 = crc32_temp;
//	le_to_u32( &message->Crc32, crc32 );

    return true;
}


static bool pd_hasMessage( void )
{
//	read( FUSB302_D_Register_Status1, &Registers.Status1 );

    return (Registers.Status1 & FUSB302_D_Status1_RX_EMPTY) != FUSB302_D_Status1_RX_EMPTY;
}

static void pd_deinit( void )
{

//	LL_GPIO_ResetOutputPin(VCONN_GPIO_Port, VCONN_Pin);//引脚它用
//	DBG("pd_deinit Switches1 %02x\n", Registers.Switches1 );

    PD.State = PD_State_Disabled;

    PD.Tx.MessageId = 2;

    PD.Power.NSourceCapabilities = 0;

    pd_reset();
    pd_flushRxFifo();
    pd_flushTxFifo();

    // disable auto goodCRC
//	read( FUSB302_D_Register_Switches1 );
//	Registers.Switches1 |= FUSB302_D_Switches1_AUTO_CRC;
//	write( FUSB302_D_Register_Switches1, Registers.Switches1 );

    // disable interrupts
//	read( FUSB302_D_Register_Maska );
//    Registers.Maska &= ~FUSB302_D_Maska_M_TXSENT;
//    write( FUSB302_D_Register_Maska, Registers.Maska );

//	read( FUSB302_D_Register_Maskb );
//    Registers.Maskb &= ~FUSB302_D_Maskb_M_GCRCSENT;
//    write( FUSB302_D_Register_Maskb, Registers.Maskb );

//	DBG("pd_deinit Switches1 %02x\n", Registers.Switches1 );
}

static void pd_init( void )
{

    PD.Rx.HasData = false;

    PD.Tx.MessageId = 2;
    PD.State = PD_State_Idle;

    PD.Power.NSourceCapabilities = 0;
    memset( &PD.Power.SourceCapabilities[0], 0, PD_MESSAGE_MAX_OBJECTS * sizeof(PD_DataObject_t) );
    PD.Power.BestCapIndex = 0;

//	LL_GPIO_SetOutputPin(VCONN_GPIO_Port, VCONN_Pin);//引脚它用
//
    // enable auto goodCRC
//	DBG("Switches1 %d\n", Registers.Switches1 );
    read( FUSB302_D_Register_Switches0, &Registers.Switches0);
    read( FUSB302_D_Register_Switches1, &Registers.Switches1);

//	DBG("Switches1 %d\n", Registers.Switches1 );
//	Registers.Switches1 = FUSB302_D_Switches1_SPECREV_Rev2_0 | FUSB302_D_Switches1_AUTO_CRC;
    Registers.Switches1 = (Registers.Switches1 & ~FUSB302_D_Switches1_SPECREV_MASK) | FUSB302_D_Switches1_SPECREV_Rev2_0;
    Registers.Switches1 |= FUSB302_D_Switches1_AUTO_CRC;

//    Registers.Switches1 |= FUSB302_D_Switches1_DATAROLE_Sink | FUSB302_D_Switches1_POWERROLE_Sink;

//	// enable meas and txcc
    if (ConnectedCC == CCHandshake_CC_1)
    {
//        Registers.Switches0 &= ~FUSB302_D_Switches0_VCONN_CC1;
//		Registers.Switches0 |= FUSB302_D_Switches0_VCONN_CC2;
        Registers.Switches1 |= FUSB302_D_Switches1_TXCC1;
    }
    else if (ConnectedCC == CCHandshake_CC_2)
    {
//        Registers.Switches0 &= ~FUSB302_D_Switches0_VCONN_CC2;
//        Registers.Switches0 |= FUSB302_D_Switches0_VCONN_CC1;
        Registers.Switches1 |= FUSB302_D_Switches1_TXCC2;

    }

//	DBG("Switches1 %d\n", Registers.Switches1 );
    write( FUSB302_D_Register_Switches0, Registers.Switches0);
    write( FUSB302_D_Register_Switches1, Registers.Switches1);

//////	DBG("Switches1 %d\n", Registers.Switches1 );

////	read( FUSB302_D_Register_Switches1 ,&Registers.Switches1);
////	DBG("Switches1 %d\n", Registers.Switches1 );

//	read( FUSB302_D_Register_Control0, &Registers.Control0 );
//	Registers.Control0 &= ~FUSB302_D_Control0_AUTO_PRE;
//	write( FUSB302_D_Register_Control0, Registers.Control0 );


    // enable interrupts
//	read( FUSB302_D_Register_Maska, &Registers.Maska);
//	Registers.Maska |= FUSB302_D_Maska_M_TXSENT;
//	write( FUSB302_D_Register_Maska, Registers.Maska );

//	read( FUSB302_D_Register_Maskb, &Registers.Maskb);
//	Registers.Maskb |= FUSB302_D_Maskb_M_GCRCSENT;
//	write( FUSB302_D_Register_Maskb, Registers.Maskb );

    pd_reset();
    pd_flushRxFifo();
    pd_flushTxFifo();

//	DBG("pd_init Switches1 %02x\n", Registers.Switches1 );

}

static void PD_newMessage( PD_Message_t * message, uint8_t numberOfDataObjects, uint8_t messageId, uint16_t powerRole, uint16_t specRev, uint16_t dataRole, uint16_t commandCode, PD_DataObject_t * dataObjects )
{
//	assert( PD_isValidNumberOfDataObjects(numberOfDataObjects) );
//	assert( PD_isValidMessageId(messageId) );
//	assert( PD_isValidPowerRole(powerRole) );
//	assert( PD_isValidSpecRev(specRev) );
//	assert( PD_isValidDataRole(dataRole) );
//	assert( numberOfDataObjects == 0 || dataObjects != NULL );
//	assert( numberOfDataObjects == 0 || PD_isValidDataCommand(commandCode) );
//	assert( numberOfDataObjects > 0 || PD_isValidControlCommand(commandCode) );

    message->Header.Word = PD_HeaderWord_setNumberOfDataObjectsBits(numberOfDataObjects);
    message->Header.Word |= PD_HeaderWord_setMessageIdBits(numberOfDataObjects);
    message->Header.Word |= powerRole | specRev | dataRole | commandCode;

    for(uint8_t i = 0; i < numberOfDataObjects; i++)
    {
        message->DataObjects[i].Value = dataObjects[i].Value;
//		message->DataObjects[i].byte[0] = dataObjects[i].byte[0];
//		message->DataObjects[i].byte[1] = dataObjects[i].byte[1];
//		message->DataObjects[i].byte[2] = dataObjects[i].byte[2];
//		message->DataObjects[i].byte[3] = dataObjects[i].byte[3];
    }
}

static inline uint8_t pd_nextTxMessageId( void )
{
//	uint8_t mid = PD.Rx.MessageId + 1;
    uint8_t mid = PD.Tx.MessageId;

    PD.Tx.MessageId = (PD.Tx.MessageId + 1) % PD_MESSAGE_MAX_MID;

    return mid;
}


static PD_State_t pd_onSourceCapabilities( PD_Message_t * message )
{
//	DBG("sourceCaps\n");

    uint8_t N = PD_HeaderWord_getNumberOfDataObjects( message->Header.Word );

    // a source capabilities message must always have
    if (N == 0)
    {
        return PD_State_Reset;
    }

    PD.Power.NSourceCapabilities = N;
    memcpy( &PD.Power.SourceCapabilities[0], &message->DataObjects[0], N * sizeof(PD_DataObject_t) );

    // if there is only one offer, then that is the default 5V, no need for a request or anything else, because there is nothing else we can do
    if (N == 1)
    {
        return PD_State_Idle;
    }


    // find best offer

//	uint8_t best = 0;
//	PD.Power.BestCap.Value = PD.Power.SourceCapabilities[0].Value;

    PD.Power.BestCapIndex = 0; // note: 0 is an invalid value (according to PD spec)

    uint32_t caps;
    uint32_t bestPower = 0;
    uint32_t v,p,c;

    for (uint8_t i = 0; i < N; i++)
    {
        // criteria for better
//		switch (PD.Power.SourceCapabilities[i].PDO.SupplyType)
        caps = PD.Power.SourceCapabilities[i].Value;
        switch (caps & PDO_SrcCap_SupplyType_MASK)
        {
        case PDO_SrcCap_SupplyType_Battery:
        {
//				DBG("%d battery  %d mV - %d mV  max %d mW\n", i,
//						50 * PDO_SrcCap_Battery_getMinVoltage_50mV(caps),
//						50 * PDO_SrcCap_Battery_getMaxVoltage_50mV(caps),
//						250 * PDO_SrcCap_Battery_getMaxPower_250mW(caps) );
//				DBG("%d battery %d mW %d mV - %d mV\n", i, 250 * PD.Power.SourceCapabilities[i].BPDO.MaxPower, 50 * PD.Power.SourceCapabilities[i].BPDO.MinVoltage, 50 * PD.Power.SourceCapabilities[i].BPDO.MaxVoltage );
            break;
        }
        case PDO_SrcCap_SupplyType_Fixed:
        {
            v = PDO_SrcCap_Fixed_getVoltage_50mV(caps);
            c = PDO_SrcCap_Fixed_getMaxCurrent_10mA(caps);

//				DBG("%d fixed  %d mV max %d mA\n", i, 50 * v, 10 * c );

            p = v * c;
            if ( (50 * v <= PD_REQUEST_MAX_MILLIVOLT) && p > bestPower )
            {
                PD.Power.BestCapIndex = i + 1; // Note: it's count starting by 1
//					PD.Power.Requested.Value = PD.Power.SourceCapabilities[i].Value;

//					bestVolt = v;
//					bestCur = c;
                bestPower = p;
            }

            break;
        }
        case PDO_SrcCap_SupplyType_Variable:
        {
//				DBG("%d variable  %d mV - %d mV  max %d mA\n", i,
//						50 * PDO_SrcCap_Variable_getMinVoltage_50mV(caps),
//						50 * PDO_SrcCap_Variable_getMaxVoltage_50mV(caps),
//						10 * PDO_SrcCap_Variable_getMaxCurrent_10mA(caps) );
            break;
        }
//			case PD_SupplyType_Reserved:
//			{
//				// ignore
//				break;
//			}
        }


    }

    // abort if we did not get a valid capability
    if (PD.Power.BestCapIndex == 0)
    {
        return PD_State_Idle;
    }


    pd_createRequest( &PD.Tx.Message );

//	DelayMs(1000);
    pd_sendMessage( &PD.Tx.Message, NULL );

    PD.Tx.SendAttempts = 0;

//	return PD_State_AwaitGoodCRC;

    return PD_State_Idle;
}


static PD_State_t pd_processMessage( PD_Message_t * message )
{
    uint8_t N = PD_HeaderWord_getNumberOfDataObjects( message->Header.Word );


    if (PD_isControlMessage( message ))
    {

        switch(PD_HeaderWord_getCommandCode(message->Header.Word))
        {
        case PD_ControlCommand_GoodCRC:
        {
            if (PD.Tx.OnAcknowledged != NULL) {
                return PD.Tx.OnAcknowledged( message );
            }
            break;
        }

        case PD_ControlCommand_Accept:
        {

            break;
        }

        case PD_ControlCommand_Reject:
        {

            break;
        }

        case PD_ControlCommand_SoftReset:
        {
            return PD_State_Reset;
        }

        default:
//				DBG("Ignoring control %d\n", PD_HeaderWord_getCommandCode(message->Header.Word));
            break;
        }
    }
    else
    {
        switch(PD_HeaderWord_getCommandCode(message->Header.Word))
        {
        case PD_DataCommand_SourceCapabilities:
        {
//				PD_newMessage( &PD.Tx.Message, 0, pd_nextTxMessageId(), )
            return pd_onSourceCapabilities( message );
//				DBG("sourceCaps\n");
//				break;
        }
        default:
//				DBG("Ignoring data %d\n", PD_HeaderWord_getCommandCode(message->Header.Word));
            break;
        }
    }

    return PD_State_Idle;
}

static void pd_reset( void )
{
//	PD.Tx.MessageId = 0;

//	read(FUSB302_D_Register_Reset);

    Registers.Reset |= FUSB302_D_Reset_PD_RESET;
    write(FUSB302_D_Register_Reset, Registers.Reset);
    Registers.Reset &= ~FUSB302_D_Reset_PD_RESET;
}

static bool pd_sendMessage( PD_Message_t * message, PD_State_t (*onAcknowledged)( PD_Message_t * message) )
{
    uint8_t N = PD_HeaderWord_getNumberOfDataObjects( message->Header.Word );

//	DBG( "---- PD tx\n");

//	DBG("mid = %d prole = %d spec = %d drole = %d cmd = %d\n" ,
//			PD_HeaderWord_getMessageId(message->Header.Word),
//			PD_HeaderWord_getPowerRole(message->Header.Word),
//			PD_HeaderWord_getSpecRev(message->Header.Word),
//			PD_HeaderWord_getDataRole(message->Header.Word),
//			PD_HeaderWord_getCommandCode(message->Header.Word)
//			);

//	DBG("data (%d) ", N);
//	for ( uint8_t n = 0; n < N; n++)
//	{
//		DBG("%08x", message->DataObjects[n].Value);
//	}

//	DBG( "\n----\n" );

    PD.Tx.OnAcknowledged = onAcknowledged;

    uint8_t buf[64];

    memset( (uint8_t*)&buf[0], 0, sizeof(buf) );

    uint8_t i = 0;

    // I don't get it, but the arduino code does it like this
    buf[i++] = FUSB302_D_TxFIFOToken_SOP1;
    buf[i++] = FUSB302_D_TxFIFOToken_SOP1;
    buf[i++] = FUSB302_D_TxFIFOToken_SOP1;
    buf[i++] = FUSB302_D_TxFIFOToken_SOP2;


    // set packet size
    buf[i++] = FUSB302_D_TxFIFOToken_PACKSYM | (2 + N * sizeof(PD_DataObject_t));

//	DBG("%d\n", (2 + N * sizeof(PD_DataObject_t)));

    // immediately followed up by data

    // add header
    buf[i++] = message->Header.Bytes[0];
    buf[i++] = message->Header.Bytes[0];
//    u16_to_le( &buf[i], message->Header.Word );
//	i += 2;

    for (uint8_t n = 0; n < N; n++)
    {
//		u32_to_bigendian( &buf[i], &message->DataObjects[n] );
//		u32_to_le( &buf[i], message->DataObjects[n].Value );
        buf[i++] = message->DataObjects[n].Bytes[0];
        buf[i++] = message->DataObjects[n].Bytes[1];
        buf[i++] = message->DataObjects[n].Bytes[2];
        buf[i++] = message->DataObjects[n].Bytes[3];

//		i += sizeof(PD_DataObject_t);
    }

    // just some
    buf[i++] = FUSB302_D_TxFIFOToken_JAM_CRC;
    buf[i++] = FUSB302_D_TxFIFOToken_EOP;
    buf[i++] = FUSB302_D_TxFIFOToken_TXOFF;

    // command to actually start TX
    buf[i++] = FUSB302_D_TxFIFOToken_TXON;

    if (FUSB302_D_WriteN(FUSB302_D_Register_FIFOs, &buf[0], i ) == FUSB302_D_ERROR)
    {
        return false;
    }


//	pd_startTx();

//	PD.Tx.SentTs = TimerGetCurrentTime();
    PD.State = PD_State_Idle;
//	PD.State = PD_State_AwaitGoodCRC;

    return true;
}

static void pd_startTx( void )
{
//	read( FUSB302_D_Register_Control0 );
    Registers.Control0 |= FUSB302_D_Control0_TX_START;
    write( FUSB302_D_Register_Control0, Registers.Control0 );
    Registers.Control0 &= ~FUSB302_D_Control0_TX_START;
}
#endif

/************************************************************
*
* Function name	:
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool read( FUSB302_D_Register_t reg, uint8_t * value )
{
    uint8_t temp=0;

    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);	//发送写器件指令
    if(IIC_USB_Wait_Ack()) {
        IIC_USB_Stop();
        return false;
    }
    IIC_USB_Send_Byte(reg);   		//发送寄存器地址

    if(IIC_USB_Wait_Ack()) {
        IIC_USB_Stop();
        return false;
    }
    IIC_USB_Start();  	 	   		//重新启动
    IIC_USB_Send_Byte(PD_ADDR+1);	//发送读器件指令

    if(IIC_USB_Wait_Ack()) {
        IIC_USB_Stop();
        return false;
    }
    temp=IIC_USB_Read_Byte(0);		//读取一个字节,不继续再读,发送NAK

    IIC_USB_Stop();					//产生一个停止条件

    *value = temp;

    return true;
}

/************************************************************
*
* Function name	:
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool readAll( void )
{
    if (read(FUSB302_D_Register_DeviceID, &Registers.DeviceID) == false) return false;
    if (read(FUSB302_D_Register_Switches0, &Registers.Switches0 ) == false) return false;
    if (read(FUSB302_D_Register_Switches1, &Registers.Switches1) == false) return false;
    if (read(FUSB302_D_Register_Measure, &Registers.Measure ) == false) return false;
    if (read(FUSB302_D_Register_Slice, &Registers.Slice) == false) return false;
    if (read(FUSB302_D_Register_Control0, &Registers.Control0) == false) return false;
    if (read(FUSB302_D_Register_Control1, &Registers.Control1) == false) return false;
    if (read(FUSB302_D_Register_Control2, &Registers.Control2 ) == false) return false;
    if (read(FUSB302_D_Register_Control3, &Registers.Control3) == false) return false;
    if (read(FUSB302_D_Register_Mask1, &Registers.Mask1) == false) return false;
    if (read(FUSB302_D_Register_Power, &Registers.Power) == false) return false;
//	if (read(FUSB302_D_Register_Reset, &Registers.Reset) == false) return false; // no point in reading this
    if (read(FUSB302_D_Register_OCPreg, &Registers.OCPreg) == false) return false;
    if (read(FUSB302_D_Register_Maska, &Registers.Maska) == false) return false;
    if (read(FUSB302_D_Register_Maskb, &Registers.Maskb) == false) return false;
    if (read(FUSB302_D_Register_Control4, &Registers.Control4) == false) return false;
    if (read(FUSB302_D_Register_Status0a, &Registers.Status0a) == false) return false;
    if (read(FUSB302_D_Register_Status1a, &Registers.Status1a) == false) return false;
    if (read(FUSB302_D_Register_Status0, &Registers.Status0) == false) return false;
    if (read(FUSB302_D_Register_Status1, &Registers.Status1) == false) return false;
    if (read(FUSB302_D_Register_FIFOs, &Registers.FIFOs) == false) return false;
    return true;
}

/************************************************************
*
* Function name	:
* Description	: Tries to get fresh value of measurement (the currently selected cc pin)
* Parameter		:
* Return		:
*
************************************************************/
static bool readCCVoltageLevel( uint8_t * bc_lvl )
{
    if (read(FUSB302_D_Register_Status0, &Registers.Status0) == false)
    {
        return false;
    }

    *bc_lvl = Registers.Status0 & FUSB302_D_Status0_BC_LVL_MASK;

    return true;
}

/************************************************************
*
* Function name	:
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool readStatus( void )
{
    uint8_t buf[5] = {0};
    int8_t  ret = 0;

    ret = FUS302_D_ReadN(FUSB302_D_Register_Interrupta, buf, 5);
    if(ret == 0) {
        Registers.Interrupta = buf[0];
        Registers.Interruptb = buf[1];
        Registers.Status0 = buf[2];
        Registers.Status1 = buf[3];
        Registers.Interrupt = buf[4];
    }

    read(FUSB302_D_Register_Power,&Registers.Power);
    return true;
}

/************************************************************
*
* Function name	: typeC_core
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static void typeC_core( void )
{
    CCHandshake_CC_t detected = 0;
    int8_t ret = 0;

    if (ConnectedCC == CCHandshake_CC_None)
    {
        ret = detectCCPinSink(&detected);
        if(ret != 0) {
            if (detected == CCHandshake_CC_None)
            {
                return;
            }


            if (enableSink( detected ) == false)
            {
                return;
            }

            ConnectedCC = detected;
            pd_init();
        }
    }
    else // check if it's still connected
    {
        /* 充电判断 */


        if ( (Registers.Interrupt & FUSB302_D_Interrupt_I_BC_LVL) != FUSB302_D_Interrupt_I_BC_LVL )
        {
            return;
        }

        uint8_t bc_lvl = 0;
        if (readCCVoltageLevel( &bc_lvl ) == false)
        {
            return;
        }

        if (bc_lvl >= CCHANDSHAKE_REQUIRE_BC_LVL)
        {
            return;
        }

        if ( disableSink() == false )
        {

        }

        pd_deinit();

        ConnectedCC = CCHandshake_CC_None;
        
    }
}


/************************************************************
*
* Function name	:
* Description	:
* Parameter		:
* Return		:
*
************************************************************/
static bool write( FUSB302_D_Register_t reg, uint8_t value )
{
    IIC_USB_Start();
    IIC_USB_Send_Byte(PD_ADDR);     	//发送写器件指令
    if(IIC_USB_Wait_Ack()) {
        IIC_USB_Stop();
        return false;
    }
    IIC_USB_Send_Byte(reg);   			//发送寄存器地址
    if(IIC_USB_Wait_Ack()) {
        IIC_USB_Stop();
        return false;
    }
    IIC_USB_Send_Byte(value);     		//发送值
    IIC_USB_Wait_Ack();
//    if(IIC_USB_Wait_Ack()) {
//        IIC_USB_Stop();
//        return false;
//    }
    IIC_USB_Stop();						//产生一个停止条件

    return true;
}


#endif
