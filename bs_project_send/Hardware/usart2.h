#ifndef __USART2_H
#define __USART2_H
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Serial.h"
#include "LED.h"
#include <stdio.h>
#include <stdarg.h>

void usart2_init(u32 bp);

void Send_Byte(uint8_t data);
u16 Rece_Byte(void);
void Data_Echo(void);

#endif

