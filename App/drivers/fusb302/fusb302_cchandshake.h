#ifndef FUSB302_CCHANDSHAKE_H_
#define FUSB302_CCHANDSHAKE_H_
#include "main.h"
#include "conf.h"
#include "stdbool.h"

#ifdef FUSB302_CCHANDSHAKE_ENABLE

#define CCHANDSHAKE_REQUIRE_BC_LVL FUSB302_D_Status0_BC_LVL_200mV_to_660mV

#define ONSEMI_LIBRARY false
#define CCHANDSHAKE_AUTONOMOUS false
#define PARSE_PD_DATA_ENABLE  // ½âÎöPDÊý¾Ý
    
typedef enum {
	CCHandshake_CC_None = 0,
	CCHandshake_CC_1 = 1,
	CCHandshake_CC_2 = 2
} CCHandshake_CC_t;

typedef enum {
	CCHandshake_PD_Role_Source,
	CCHandshake_PD_Role_Sink
} CCHandshake_PD_Role_t;


int8_t detectCCPinSink(CCHandshake_CC_t *result);

void CCHandshake_init( void );
void CCHandshake_deinit( void );
void CCHandshake_core( void );

extern CCHandshake_CC_t ConnectedCC;
#endif

#endif
