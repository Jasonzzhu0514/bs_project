#ifndef __LOWPOWER_H
#define __LOWPOWER_H

#include "stm32f10x.h"

extern volatile u8 g_rtc_alarm_flag;

void SYSCLK_Config_STOP_WAKEUP(void);
void RTC_Config(void);
void RTC_Alarm_NVIC_Config(void);
void RTC_Alarm_EXTI_Config(void);
void RTC_SetAlarm_AfterSeconds(u32 sec);

void Enter_StopMode(void);

void Peripheral_PowerSave_BeforeStop(void);
void Peripheral_Restore_AfterStop(void);

#endif


