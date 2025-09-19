#ifndef _FUSB302_PD_H_
#define _FUSB302_PD_H_
#include "main.h"


#define PD_MESSAGE_MAX_OBJECTS 	7
#define PD_MESSAGE_MAX_MID 		7

#define PD_isValidNumberOfDataObjects(__n__) 	( 0 <= (__n__) && (__n__) <= PD_MESSAGE_MAX_OBJECTS )
#define PD_isValidMessageId(__n__) 				( 0 <= (__n__) && (__n__) <= PD_MESSAGE_MAX_MID )

#define PD_HeaderWord_NumberOfDataObjects_MASK 	(0x7000) // 0b0111000000000000
#define PD_HeaderWord_MessageId_MASK			(0x0E00) // 0b0000111000000000
#define PD_HeaderWord_PowerRole_MASK			(0x0100) // 0b0000000100000000
#define PD_HeaderWord_SpecRev_MASK				(0x00C0) // 0b0000000011000000
#define PD_HeaderWord_DataRole_MASK				(0x0020) // 0b0000000000100000
#define PD_HeaderWord_CommandCode_MASK			(0x000F) // 0b0000000000001111

#define PD_HeaderWord_NumberOfDataObjects_OFFSET	12
#define PD_HeaderWord_MessageId_OFFSET				9
#define PD_HeaderWord_PowerRole_OFFSET				8
#define PD_HeaderWord_SpecRev_OFFSET				6
#define PD_HeaderWord_DataRole_OFFSET				5
#define PD_HeaderWord_CommandCode_OFFSET			0

#define PD_HeaderWord_PowerRole_Source			(0x0100) // 0b0000000100000000
#define PD_HeaderWord_PowerRole_Sink			(0x0000) // 0b0000000000000000
#define PD_HeaderWord_SpecRev_1_0				(0x0000) // 0b0000000000000000
#define PD_HeaderWord_SpecRev_2_0				(0x0040) // 0b0000000001000000
#define PD_HeaderWord_DataRole_Source			(0x0020) // 0b0000000000100000
#define PD_HeaderWord_DataRole_Sink				(0x0000) // 0b0000000000000000

#define PD_isValidPowerRole( __r__ ) ( (__r__) == PD_HeaderWord_PowerRole_Source || (__r__) == PD_HeaderWord_PowerRole_Sink )
#define PD_isValidSpecRev( __r__ ) ( (__r__) == PD_HeaderWord_SpecRev_1_0 || (__r__) == PD_HeaderWord_SpecRev_2_0 )
#define PD_isValidDataRole( __r__ ) ( (__r__) == PD_HeaderWord_DataRole_Source || (__r__) == PD_HeaderWord_DataRole_Sink )

#define PD_HeaderWord_getNumberOfDataObjects( __h__ )				( ((__h__) & PD_HeaderWord_NumberOfDataObjects_MASK) >> PD_HeaderWord_NumberOfDataObjects_OFFSET )
#define PD_HeaderWord_getMessageId( __h__ )							( ((__h__) & PD_HeaderWord_MessageId_MASK) >> PD_HeaderWord_MessageId_OFFSET )
#define PD_HeaderWord_getPowerRole( __h__ )							( ((__h__) & PD_HeaderWord_PowerRole_MASK) >> PD_HeaderWord_PowerRole_OFFSET )
#define PD_HeaderWord_getSpecRev( __h__ )							( ((__h__) & PD_HeaderWord_SpecRev_MASK) >> PD_HeaderWord_SpecRev_OFFSET )
#define PD_HeaderWord_getDataRole( __h__ )							( ((__h__) & PD_HeaderWord_DataRole_MASK) >> PD_HeaderWord_DataRole_OFFSET )
#define PD_HeaderWord_getCommandCode( __h__ )						( ((__h__) & PD_HeaderWord_CommandCode_MASK) >> PD_HeaderWord_CommandCode_OFFSET )

#define PD_HeaderWord_setNumberOfDataObjectsBits( __v__ ) 			(  ((__v__) << PD_HeaderWord_NumberOfDataObjects_OFFSET ) & PD_HeaderWord_NumberOfDataObjects_MASK )
#define PD_HeaderWord_setMessageIdBits( __v__ ) 					( ((__v__) << PD_HeaderWord_MessageId_OFFSET ) & PD_HeaderWord_MessageId_MASK )
#define PD_HeaderWord_setPowerRoleBits( __v__ ) 					( ((__v__) << PD_HeaderWord_PowerRole_OFFSET ) & PD_HeaderWord_PowerRole_MASK )
#define PD_HeaderWord_setSpecRevBits( __v__ ) 						( ((__v__) << PD_HeaderWord_SpecRev_OFFSET ) & PD_HeaderWord_SpecRev_MASK )
#define PD_HeaderWord_setDataRoleBits( __v__ ) 						( ((__v__) << PD_HeaderWord_DataRole_OFFSET ) & PD_HeaderWord_DataRole_MASK )
#define PD_HeaderWord_setCommandCodeBits( __v__ ) 					( ((__v__) << PD_HeaderWord_CommandCode_OFFSET ) & PD_HeaderWord_CommandCode_MASK )

typedef enum {
	PD_ControlCommand_GoodCRC			= 1, // 1
	PD_ControlCommand_GotoMin			= 2, // 2
	PD_ControlCommand_Accept			= 3, // 3
	PD_ControlCommand_Reject			= 4, // 4
	PD_ControlCommand_Ping				= 5, // 5
	PD_ControlCommand_PSRDY				= 6, // 6
	PD_ControlCommand_GetSourceCap		= 7, // 7
	PD_ControlCommand_GetSinkCap		= 8, // 8
	PD_ControlCommand_DRSwap			= 9, // 9
	PD_ControlCommand_PRSwap			= 10, // 10
	PD_ControlCommand_VCONNSwap			= 11, // 11
	PD_ControlCommand_Wait				= 12, // 12
	PD_ControlCommand_SoftReset			= 13  // 13
} PD_ControlCommand_t;

#define PD_isValidControlCommand( __c__ ) ( \
		(__c__) == PD_ControlCommand_GoodCRC || \
		(__c__) == PD_ControlCommand_GotoMin || \
		(__c__) == PD_ControlCommand_Accept || \
		(__c__) == PD_ControlCommand_Reject || \
		(__c__) == PD_ControlCommand_Ping || \
		(__c__) == PD_ControlCommand_PSRDY || \
		(__c__) == PD_ControlCommand_GetSourceCap || \
		(__c__) == PD_ControlCommand_GetSinkCap || \
		(__c__) == PD_ControlCommand_DRSwap || \
		(__c__) == PD_ControlCommand_PRSwap || \
		(__c__) == PD_ControlCommand_VCONNSwap || \
		(__c__) == PD_ControlCommand_Wait || \
		(__c__) == PD_ControlCommand_SoftReset \
)

typedef enum {
	PD_DataCommand_SourceCapabilities	= 1, // 1
	PD_DataCommand_Request				= 2, // 2
	PD_DataCommand_BIST					= 3, // 3
	PD_DataCommand_SinkCapabilities		= 4, // 4
} PD_DataCommand_t;

#define PD_isValidDataCommand( __c__ ) ( \
		(__c__) == PD_DataCommand_SourceCapabilities || \
		(__c__) == PD_DataCommand_Request || \
		(__c__) == PD_DataCommand_BIST || \
		(__c__) == PD_DataCommand_SinkCapabilities \
)

#define PD_isValidCommand( __c__ ) (PD_isValidControlCommand(__c__) || PD_isValidDataCommand(__c__))

typedef enum {
	PD_SupplyType_Battery 	= 0,
	PD_SupplyType_Fixed		= 1,
	PD_SupplyType_Variable	= 2,
	PD_SupplyType_Reserved 	= 3
} PD_SupplyType_t;

typedef union {
	uint32_t Value;
	uint8_t Bytes[4];
} PD_DataObject_t;


#define PD_REQUEST_MAX_MILLIVOLT                12000
#define PD_REQUEST_MAX_MILLIAMP                 3000

#define PDO_SrcCap_SupplyType_MASK				(0xC0000000) // 0b11000000000000000000000000000000
#define PDO_SrcCap_SupplyType_Fixed				(0x00000000) // 0b00000000000000000000000000000000
#define PDO_SrcCap_SupplyType_Battery			(0x40000000) // 0b01000000000000000000000000000000
#define PDO_SrcCap_SupplyType_Variable			(0x80000000) // 0b10000000000000000000000000000000
#define PDO_SrcCap_SupplyType_Reserved			(0xC0000000) // 0b11000000000000000000000000000000

#define PDO_SrcCap_Fixed_DualRolePower			(0x20000000) // 0b00100000000000000000000000000000
#define PDO_SrcCap_Fixed_USBSuspendSupport		(0x10000000) // 0b00010000000000000000000000000000
#define PDO_SrcCap_Fixed_UnconstrainedPower		(0x08000000) // 0b00001000000000000000000000000000
#define PDO_SrcCap_Fixed_USBComCapable			(0x04000000) // 0b00000100000000000000000000000000
#define PDO_SrcCap_Fixed_DualRoleData			(0x02000000) // 0b00000010000000000000000000000000
#define PDO_SrcCap_Fixed_Reserved_MASK			(0x01C00000) // 0b00000001110000000000000000000000
#define PDO_SrcCap_Fixed_PeakCurrent_MASK		(0x00300000) // 0b00000000001100000000000000000000
#define PDO_SrcCap_Fixed_Voltage_50mV_MASK		(0x000FFC00) // 0b00000000000011111111110000000000
#define PDO_SrcCap_Fixed_MaxCurrent_10mA_MASK	(0x000003FF) // 0b00000000000000000000001111111111

#define PDO_SrcCap_Fixed_PeakCurrent_EqualIoC	(0x00000000) // 0b00000000000000000000000000000000
#define PDO_SrcCap_Fixed_PeakCurrent_Overload1	(0x00100000) // 0b00000000000100000000000000000000
#define PDO_SrcCap_Fixed_PeakCurrent_Overload2	(0x00200000) // 0b00000000001000000000000000000000
#define PDO_SrcCap_Fixed_PeakCurrent_Overload3	(0x00300000) // 0b00000000001100000000000000000000

#define PDO_SrcCap_Fixed_Voltage_50mV_OFFSET	10
#define PDO_SrcCap_Fixed_MaxCurrent_10mA_OFFSET	0

#define PDO_SrcCap_Fixed_getVoltage_50mV( __v__ ) 		( ( (__v__) & PDO_SrcCap_Fixed_Voltage_50mV_MASK ) >> PDO_SrcCap_Fixed_Voltage_50mV_OFFSET )
#define PDO_SrcCap_Fixed_getMaxCurrent_10mA( __v__ ) 	( ( (__v__) & PDO_SrcCap_Fixed_MaxCurrent_10mA_MASK ) >> PDO_SrcCap_Fixed_MaxCurrent_10mA_OFFSET )

#define PDO_SrcCap_Variable_MaxVoltage_50mV_MASK	(0x3FF00000) // 0b00111111111100000000000000000000
#define PDO_SrcCap_Variable_MinVoltage_50mV_MASK	(0x000FFC00) // 0b00000000000011111111110000000000
#define PDO_SrcCap_Variable_MaxCurrent_10mA_MASK	(0x000003FF) // 0b00000000000000000000001111111111

#define PDO_SrcCap_Variable_MaxVoltage_50mV_OFFSET	20
#define PDO_SrcCap_Variable_MinVoltage_50mV_OFFSET 	10
#define PDO_SrcCap_Variable_MaxCurrent_10mA_OFFSET	0

#define PDO_SrcCap_Variable_getMaxVoltage_50mV( __v__ ) ( ( (__v__) & PDO_SrcCap_Variable_MaxVoltage_50mV_MASK ) >> PDO_SrcCap_Variable_MaxVoltage_50mV_OFFSET )
#define PDO_SrcCap_Variable_getMinVoltage_50mV( __v__ ) ( ( (__v__) & PDO_SrcCap_Variable_MinVoltage_50mV_MASK ) >> PDO_SrcCap_Variable_MinVoltage_50mV_OFFSET )
#define PDO_SrcCap_Variable_getMaxCurrent_10mA( __v__ ) ( (__v__) & PDO_SrcCap_Variable_MaxCurrent_10mA_MASK )

#define PDO_SrcCap_Battery_MaxVoltage_50mV_MASK		(0x3FF00000) // 0b00111111111100000000000000000000
#define PDO_SrcCap_Battery_MinVoltage_50mV_MASK		(0x000FFC00) // 0b00000000000011111111110000000000
#define PDO_SrcCap_Battery_MaxPower_250mW_MASK		(0x000003FF) // 0b00000000000000000000001111111111

#define PDO_SrcCap_Battery_MaxVoltage_50mV_OFFSET	20
#define PDO_SrcCap_Battery_MinVoltage_50mV_OFFSET 	10
#define PDO_SrcCap_Battery_MaxPower_250mW_OFFSET	0

#define PDO_SrcCap_Battery_getMaxVoltage_50mV( __v__ ) ( ( (__v__) & PDO_SrcCap_Battery_MaxVoltage_50mV_MASK ) >> PDO_SrcCap_Battery_MaxVoltage_50mV_OFFSET )
#define PDO_SrcCap_Battery_getMinVoltage_50mV( __v__ ) ( ( (__v__) & PDO_SrcCap_Battery_MinVoltage_50mV_MASK ) >> PDO_SrcCap_Battery_MinVoltage_50mV_OFFSET )
#define PDO_SrcCap_Battery_getMaxPower_250mW( __v__ ) ( (__v__) & PDO_SrcCap_Battery_MaxPower_250mW_MASK )


#define PDO_Req_Fixed_Reserved_MASK					(0x80F00000) // 0b10000000111100000000000000000000
#define PDO_Req_Fixed_ObjectPos_MASK				(0x70000000) // 0b01110000000000000000000000000000
#define PDO_Req_Fixed_GiveBack						(0x08000000) // 0b00001000000000000000000000000000
#define PDO_Req_Fixed_CapabilityMismatch			(0x04000000) // 0b00000100000000000000000000000000
#define PDO_Req_Fixed_USBComCapable					(0x02000000) // 0b00000010000000000000000000000000
#define PDO_Req_Fixed_NoUSBSuspend					(0x01000000) // 0b00000001000000000000000000000000
#define PDO_Req_Fixed_OperatingCurrent_10mA_MASK	(0x000FFC00) // 0b00000000000011111111110000000000
#define PDO_Req_Fixed_MaxOpCur_10mA_MASK			(0x000003FF) // 0b00000000000000000000001111111111

#define PDO_Req_Fixed_ObjectPos_OFFSET				28
#define PDO_Req_Fixed_OperatingCurrent_10mA_OFFSET	10
#define PDO_Req_Fixed_MaxOpCur_10mA_OFFSET			0

#define PDO_Req_Fixed_setObjectPosBits( __v__ ) 			( ( (__v__) << PDO_Req_Fixed_ObjectPos_OFFSET ) & PDO_Req_Fixed_ObjectPos_MASK )
#define PDO_Req_Fixed_setOperatingCurrent_10mABits(__v__)	( ( (__v__) << PDO_Req_Fixed_OperatingCurrent_10mA_OFFSET ) & PDO_Req_Fixed_OperatingCurrent_10mA_MASK )
#define PDO_Req_Fixed_setMaxOpCur_10mABits(__v__)			( (__v__) & PDO_Req_Fixed_MaxOpCur_10mA_MASK )


typedef struct {
	uint16_t  Address;
	union {
		uint16_t Word;
		uint8_t Bytes[2];
	} Header;
	PD_DataObject_t DataObjects[PD_MESSAGE_MAX_OBJECTS];
	uint32_t Crc32;
}  PD_Message_t;

#define PD_isControlMessage( __msg__ ) 		( PD_HeaderWord_getNumberOfDataObjects((__msg__)->Header.Word) == 0 )
#define PD_isDataMessage( __msg__ ) 		( PD_HeaderWord_getNumberOfDataObjects((__msg__)->Header.Word) > 0 )


#endif
