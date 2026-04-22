#include "stm32f10x.h"
#include "string.h"
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "LED.h"
#include "lora_app.h"
#include "usart3.h"
#include <stdlib.h>

float srh, st, ph;
int ec, et, eh;

u8 oled_page = 0;
u8 last_page = 1;
u16 page_cnt = 0;

int main(void)
{
/***************模块初始化***************/
	Serial_Init();		//串口1初始化
	printf("Start initialization \r\n");
	OLED_Init();		//OLED初始化

	LED_Init();			//LED初始化
	
	while(LoRa_Init())  //初始化ATK-LORA-01模块
	{
		OLED_ShowString(1, 1, "LoRa Error!");
		printf("LoRa Error \r\n");
		Delay_ms(2000);
	}
	
	OLED_ShowString(1, 1, "LoRa Ready");
	
	printf("Initialization successful \r\n");
/****************************************/
	Delay_ms(3000);
	
	printf("LoRa Receiver Start\r\n");
	while (1)
	{

/****************lora************************/
		if(USART3_RX_STA & (1<<15))
		{
			LED1_Turn();
			u16 len = USART3_RX_STA & 0x7FFF;

			USART3_RX_BUF[len] = '\0'; // 转字符串

			printf("Recv Raw: %s\r\n", USART3_RX_BUF);

			// ⭐解析数据
			if(sscanf((char*)USART3_RX_BUF,
								"SRH:%f,ST:%f,EC:%d,PH:%f,ET:%d,EH:%d",
								&srh, &st, &ec, &ph, &et, &eh) == 6)
			{
					printf("解析成功:\r\n");
					printf("土壤湿度: %.1f%%\r\n", srh);
					printf("土壤温度: %.1fC\r\n", st);
					printf("电导率: %d us/cm\r\n", ec);
					printf("pH: %.1f\r\n", ph);
					printf("环境温度: %dC\r\n", et);
					printf("环境湿度: %d%%\r\n", eh);
			}
			else
			{
					printf("解析失败!\r\n");
			}

			USART3_RX_STA = 0; // ⭐清空，准备下一帧
		}
/****************lora************************/

/****************oled************************/
        page_cnt++;
        if(page_cnt >= 3)
        {
            page_cnt = 0;
            oled_page = !oled_page;
        }

        if(oled_page != last_page)
        {
            OLED_Clear();
            last_page = oled_page;
        }

        if(oled_page == 0)
        {
					// ===== Soil =====
					OLED_ShowString(1,1,"LoRa Receiving");
					OLED_ShowString(2,1,"Soli Data");

					OLED_ShowString(3,1,"TEMP:");
					OLED_ShowFloat(3,6,st,2,1);

					OLED_ShowString(3,11,"EC:");
					OLED_ShowNum(3,14,ec,2);
				
					OLED_ShowString(4,1,"RH:");
					OLED_ShowFloat(4,4,srh,2,1);

					OLED_ShowString(4,11,"pH:");
					OLED_ShowFloat(4,14,ph,1,1);
        }
        else
        {
					// ===== Env =====
					OLED_ShowString(1,1,"LoRa Receiving");
					OLED_ShowString(2,1,"Environment Data");

					OLED_ShowString(3,1,"Temp:");
					OLED_ShowNum(3,6,et,2);

					OLED_ShowString(4,1,"RH:");
					OLED_ShowNum(4,4,eh,2);
        }
/****************oled************************/
		Delay_ms(1000);
	}
}



