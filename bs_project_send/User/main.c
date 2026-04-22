#include "stm32f10x.h"
#include "string.h"
#include "stdio.h"
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "LED.h"
#include "dht11.h"
#include "lora_app.h"
#include "usart3.h"
#include "usart2.h"
#include "timer4.h"
#include <stdlib.h>

u8 temp;
u8 humi;

u8 oled_page = 0;
u8 last_page = 1;
u16 page_cnt = 0;

char buf[20];
extern char USART_data[20];
extern int USART_Ready;
char lora_msg[100];

int main(void)
{	
	/***************模块初始化***************/
	Serial_Init();		//串口1初始化
	printf("Start initialization \r\n");
	OLED_Init();		//OLED初始化
	LED_Init();			//LED初始化

	usart2_init(4800);	//串口2初始化
	tim4_init();		//定时器4初始化

	while(DHT11_Init())
	{
			printf("DHT11 Error \r\n");
			Delay_ms(2000);
	}
	while(LoRa_Init())  //初始化ATK-LORA-01模块
	{
			OLED_ShowString(1, 1, "LoRa Error!");
			printf("LoRa Error \r\n");
			Delay_ms(2000);
	}

	OLED_ShowString(1, 1, "LoRa Ready");
	printf("Initialization successful \r\n");
	/****************************************/
	
	printf("LoRa Send Start\r\n");
	while (1)
	{
			/************* 每轮循环先清零 *************/
			uint16_t raw_hid = 0;
			int16_t  raw_tem = 0;
			uint16_t raw_cdt = 0;
			uint16_t raw_ph  = 0;

			u8 soil_valid = 0;
			u8 dht_valid  = 0;

			temp = 0;
			humi = 0;
			memset(lora_msg, 0, sizeof(lora_msg));

			/***************** soil *****************/
			if(USART_Ready == 0)
			{
					raw_hid = ((uint8_t)USART_data[3] << 8) | (uint8_t)USART_data[4];
					raw_tem = (int16_t)(((uint8_t)USART_data[5] << 8) | (uint8_t)USART_data[6]);
					raw_cdt = ((uint8_t)USART_data[7] << 8) | (uint8_t)USART_data[8];
					raw_ph  = ((uint8_t)USART_data[9] << 8) | (uint8_t)USART_data[10];

					soil_valid = 1;

					printf("Soil_RH: %.1f%%\r\n", raw_hid / 10.0f);
					printf("Soil_TEMP: %.1fC\r\n", raw_tem / 10.0f);
					printf("Soil_EC: %d us/cm\r\n", raw_cdt);
					printf("Soil_pH: %.1f\r\n", raw_ph / 10.0f);

			}
			else
			{
					printf("Soil read error\r\n");
			}
			/***************** soil *****************/


			/***************** dht11 *****************/
			if (DHT11_Read_Data(&temp, &humi) == 0)
			{
					dht_valid = 1;
					printf("Env_TEMP:%d\r\n", temp);
					printf("Env_RH:%d\r\n", humi);
			}
			else
			{
					temp = 0;
					humi = 0;
					printf("DHT11 read error\r\n");
			}
			/***************** dht11 *****************/


			/***************** lora *****************/
			sprintf(lora_msg,
							"SRH:%.1f,ST:%.1f,EC:%d,PH:%.1f,ET:%d,EH:%d\r\n",
							soil_valid ? (raw_hid / 10.0f) : 0.0f,
							soil_valid ? (raw_tem / 10.0f) : 0.0f,
							soil_valid ? raw_cdt : 0,
							soil_valid ? (raw_ph / 10.0f) : 0.0f,
							dht_valid ? temp : 0,
							dht_valid ? humi : 0);

			printf("LoRa Send: %s", lora_msg);
			LoRa_SendData(lora_msg);
			/***************** lora *****************/


			/***************** oled *****************/
			/******** x秒自动翻页 ********/
			page_cnt++;
			if(page_cnt >= 3)
			{
					page_cnt = 0;
					oled_page = !oled_page;
			}

			/******** 翻页才清屏 ********/
			if(oled_page != last_page)
			{
					OLED_Clear();
					last_page = oled_page;
			}

			/******** OLED显示 ********/
			if(oled_page == 0)
			{
					// ===== Soil =====
					OLED_ShowString(1,1,"LoRa Sending");
					OLED_ShowString(2,1,"Soil Data");

					OLED_ShowString(3,1,"TEMP:");
					OLED_ShowFloat(3,6,soil_valid ? (raw_tem / 10.0f) : 0.0f, 2, 1);

					OLED_ShowString(3,11,"EC:");
					OLED_ShowNum(3,14,soil_valid ? raw_cdt : 0, 2);
			
					OLED_ShowString(4,1,"RH:");
					OLED_ShowFloat(4,4,soil_valid ? (raw_hid / 10.0f) : 0.0f, 2, 1);

					OLED_ShowString(4,11,"pH:");
					OLED_ShowFloat(4,14,soil_valid ? (raw_ph / 10.0f) : 0.0f, 1, 1);
			}
			else
			{
					// ===== Env =====
					OLED_ShowString(1,1,"LoRa Sending");
					OLED_ShowString(2,1,"Environment");

					OLED_ShowString(3,1,"Temp:");
					OLED_ShowNum(3,6,dht_valid ? temp : 0,2);

					OLED_ShowString(4,1,"RH:");
					OLED_ShowNum(4,4,dht_valid ? humi : 0,2);
			}
			/***************** oled *****************/

			Delay_ms(1000);
	}
}

