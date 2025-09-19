#ifndef _CH224_H_
#define _CH224_H_
#include "stdio.h"

/* 参数定义 */
enum ch224_set{
    CH224_VOL_5V,
    CH224_VOL_9V,
    CH224_VOL_12V,
//    CH224_VOL_15V,
//    CH224_VOL_20V,
};


/* 函数声明 */
void ch224_init_func(void);

/* 电压设置 */
void ch224_set_func(enum ch224_set set);

#endif
