#ifndef _WDG_H
#define _WDG_H

#ifdef  __cplusplus
extern  "C" {
#endif


#include "stm32f10x_wwdg.h"
#include "stm32f10x_iwdg.h"

#define CFG_IWDG_EN		              1//          // 配置独立看门狗使能 
#define CFG_WWDG_EN		              0          // 配置窗口看门狗使能 

#define IWDG_TIMEOUT                2500       // ms 范围1000-3276

extern void sysIWdgInit(void);
extern void sysWWdgInit(void);

#ifdef  __cplusplus
}
#endif

#endif

