#ifndef __CROS_EC_BQ25703_H
#define __CROS_EC_BQ25703_H
#include "main.h"

enum ec_error_list {
	/* Success - no error */
	EC_SUCCESS = 0,
	/* Unknown error */
	EC_ERROR_UNKNOWN = 1,
	/* Function not implemented yet */
	EC_ERROR_UNIMPLEMENTED = 2,
	/* Overflow error; too much input provided. */
	EC_ERROR_OVERFLOW = 3,
	/* Timeout */
	EC_ERROR_TIMEOUT = 4,
	/* Invalid argument */
	EC_ERROR_INVAL = 5,
	/* Already in use, or not ready yet */
	EC_ERROR_BUSY = 6,
	/* Access denied */
	EC_ERROR_ACCESS_DENIED = 7,
	/* Failed because component does not have power */
	EC_ERROR_NOT_POWERED = 8,
	/* Failed because component is not calibrated */
	EC_ERROR_NOT_CALIBRATED = 9,
	/* Failed because CRC error */
	EC_ERROR_CRC = 10,
	/* Invalid console command param (PARAMn means parameter n is bad) */
	EC_ERROR_PARAM1 = 11,
	EC_ERROR_PARAM2 = 12,
	EC_ERROR_PARAM3 = 13,
	EC_ERROR_PARAM4 = 14,
	EC_ERROR_PARAM5 = 15,
	EC_ERROR_PARAM6 = 16,
	EC_ERROR_PARAM7 = 17,
	EC_ERROR_PARAM8 = 18,
	EC_ERROR_PARAM9 = 19,
	/* Wrong number of params */
	EC_ERROR_PARAM_COUNT = 20,
	/* Interrupt event not handled */
	EC_ERROR_NOT_HANDLED = 21,
	/* Data has not changed */
	EC_ERROR_UNCHANGED = 22,
	/* Memory allocation */
	EC_ERROR_MEMORY_ALLOCATION = 23,
	/* Invalid to configure in the current module mode/stage */
	EC_ERROR_INVALID_CONFIG = 24,
	/* something wrong in a HW */
	EC_ERROR_HW_INTERNAL = 25,

	/* Verified boot errors */
	EC_ERROR_VBOOT_SIGNATURE = 0x1000, /* 4096 */
	EC_ERROR_VBOOT_SIG_MAGIC = 0x1001,
	EC_ERROR_VBOOT_SIG_SIZE = 0x1002,
	EC_ERROR_VBOOT_SIG_ALGORITHM = 0x1003,
	EC_ERROR_VBOOT_HASH_ALGORITHM = 0x1004,
	EC_ERROR_VBOOT_SIG_OFFSET = 0x1005,
	EC_ERROR_VBOOT_DATA_SIZE = 0x1006,

	/* Verified boot key errors */
	EC_ERROR_VBOOT_KEY = 0x1100,
	EC_ERROR_VBOOT_KEY_MAGIC = 0x1101,
	EC_ERROR_VBOOT_KEY_SIZE = 0x1102,

	/* Verified boot data errors */
	EC_ERROR_VBOOT_DATA = 0x1200,
	EC_ERROR_VBOOT_DATA_VERIFY = 0x1201,

	/* Module-internal error codes may use this range.   */
	EC_ERROR_INTERNAL_FIRST = 0x10000,
	EC_ERROR_INTERNAL_LAST =  0x1FFFF
};

struct charger_info {
	const char *name;
	uint16_t voltage_max;
	uint16_t voltage_min;
	uint16_t voltage_step;
	uint16_t current_max;
	uint16_t current_min;
	uint16_t current_step;
	uint16_t input_current_max;
	uint16_t input_current_min;
	uint16_t input_current_step;
};

/* I2C Interface */
#define BQ25703_I2C_ADDR1 0xD6

/*
 * BC1.2 minimum voltage threshold for BQ25703.
 * BC1.2 charging port output voltage range is 4.75V to 5.25V,
 * BQ25703 Input Voltage Accuracy is -2% to +2% (-95mV to +95mV)
 * 4750mV - 95mV => 4655mV - 3200 (offset reg 0x0A) => 1455mv
 * 1455mv & 0x1FC0 = 1408 (data for register 0x0A)
 */
#define BQ25703_BC12_MIN_VOLTAGE_MV	1408

/* Registers */

/* ChargeOption0 Register */
#define BQ25703_REG_CHARGE_OPTION_0		0x00
#define BQ25703_CHARGE_OPTION_0_LOW_POWER_MODE	(1 << 15)
#define BQ25703_CHARGE_OPTION_0_EN_LEARN	(1 << 5)
#define BQ25703_CHARGE_OPTION_0_CHRG_INHIBIT	(1 << 0)

#define BQ25703_REG_CHARGE_OPTINO_1		0x01
#define PSYS_RATIO_20					(1<<2)

#define BQ25703_REG_CHARGE_CURRENT		0x02 // 充电电流寄存器
#define BQ25703_REG_MAX_CHARGE_VOLTAGE  0x04 // 最大充电电压

#define BQ25703_REG_OTGVOLTAGE 0x06 // OTG放电电压
#define BQ25703_REG_OTGCURRENT 0x08 // OTG放电电流

#define BQ25703_REG_CHARGE_OPTION_1		0x30

/* ChargeOption2 Register */
#define BQ25703_REG_CHARGE_OPTION_2		0x32
#define BQ25703_CHARGE_OPTION_2_EN_EXTILIM	(1 << 7)

/* ChargeOption3 Register */
#define BQ25703_REG_CHARGE_OPTION_3		0x34
#define BQ25703_CHARGE_OPTION_3_EN_ICO_MODE	(1 << 11)

#define BQ25703_REG_PROCHOT_OPTION_0		0x36
#define BQ25703_REG_PROCHOT_OPTION_1		0x38

/* ADCOption Register */
#define BQ25703_REG_ADC_OPTION			0x3A
#define BQ25703_ADC_OPTION_ADC_START		(1 << 14)
#define BQ25703_ADC_OPTION_EN_ADC_IIN		(1 << 4)

/* ChargeStatus Register */
#define BQ25703_REG_CHARGER_STATUS		0x20
#define BQ25703_CHARGE_STATUS_ICO_DONE		(1 << 14)

#define BQ25703_REG_PROCHOT_STATUS		0x22
#define BQ25703_REG_IIN_DPM			0x25
#define BQ25703_REG_ADC_PSYS			0x26
#define BQ25703_REG_ADC_VBUS			0x27
#define BQ25703_REG_ADC_IBAT			0x28
#define BQ25703_REG_ADC_CMPIN			0x2A

/* REG 0b */
#define BQ25703_REG_0B 0x0b

/* ADCIIN Register */
#define BQ25703_REG_ADC_IIN			    0x2B
#define BQ25703_ADC_IIN_STEP_MA			50

#define BQ25703_REG_ADC_VSYS_VBAT		0x2C
#define BQ25703_REG_OTG_VOLTAGE			0x06
#define BQ25703_REG_OTG_CURRENT			0x08
#define BQ25703_REG_INPUT_VOLTAGE		0x0A
#define BQ25703_REG_MIN_SYSTEM_VOLTAGE  0x0C
#define BQ25703_REG_IIN_HOST			0x0E//0X0F
#define BQ25703_REG_MANUFACTURER_ID		0x2E
#define BQ25703_REG_DEVICE_ADDRESS		0x2F

int charger_set_mode(int mode);
int charger_manufacturer_id(int *id);
int charger_get_current(int *current);
int charger_set_current(int current);
int charger_get_voltage(int *voltage);
int charger_set_voltage(int voltage);
int charger_discharge_on_ac(int enable);
int charger_get_input_current(int *input_current);
int charger_get_status(int *status);
int charger_get_option(int *option);
int charger_set_option(int option);
int charger_set_input_current(int input_current);
int charger_post_init(void);
void BQ25703_Init(void);

void bq25703_set_rsns_rsr(uint8_t res);
int charge_get_charging_status(int *status);
int charger_set_otg_current_voltage(int output_current, int output_voltage);
int charger_enable_otg_power(int enabled);
int get_otg_power_status(void);

#endif /* __CROS_EC_BQ25703_H */
