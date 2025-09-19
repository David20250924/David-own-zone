#ifndef __CONF_H
#define __CONF_H

#define FUSB302_CCHANDSHAKE_ENABLE

#define CURRENT_MAX 1500//充电电流

#define MAH_MAX (2600)
#define MAH_A_H (1416.2)
#define MAH_B_H (0-9052.2)
#define MAH_A_L (951.25)
#define MAH_B_L (0-5803.1)

#define WATCH_EANBLE 1
#define DEV_MOD 0//0手持 1台式
#define LED_5V 1//0使能 1失能
#define HANDWARE_CH224 1 // 0-使用pd芯片 1-使用诱导芯片

#endif
