#ifndef _TIMER_H
#define _TIMER_H
#include "stm32f10x.h"                  // Device header
#include "stdio.h"	 	 

void TIM3_Int_Init(u16 arr,u16 psc);
void TIM3_SetARR(u16 period);
#endif

