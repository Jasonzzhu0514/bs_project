#include "lowpower.h"
#include "stm32f10x_rtc.h"
#include "stm32f10x_bkp.h"
#include "stm32f10x_pwr.h"
#include "stm32f10x_exti.h"
#include "misc.h"
#include "stm32f10x_flash.h"
#include "stm32f10x_rcc.h"
#include "usart2.h"
#include "usart3.h"
#include "timer4.h"
#include "OLED.h"
//#include "lora_app.h"

volatile u8 g_rtc_alarm_flag = 0;

/**
  * @brief  STOP唤醒后恢复系统时钟到72MHz
  */
void SYSCLK_Config_STOP_WAKEUP(void)
{
    ErrorStatus HSEStartUpStatus;

    RCC_DeInit();

    RCC_HSEConfig(RCC_HSE_ON);
    HSEStartUpStatus = RCC_WaitForHSEStartUp();

    if(HSEStartUpStatus == SUCCESS)
    {
        FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
        FLASH_SetLatency(FLASH_Latency_2);

        RCC_HCLKConfig(RCC_SYSCLK_Div1);
        RCC_PCLK1Config(RCC_HCLK_Div2);
        RCC_PCLK2Config(RCC_HCLK_Div1);

        RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);
        RCC_PLLCmd(ENABLE);

        while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);

        while(RCC_GetSYSCLKSource() != 0x08);
    }
    else
    {
        RCC_HSICmd(ENABLE);
        while(RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);

        RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);
        while(RCC_GetSYSCLKSource() != 0x00);
    }

    SysTick_Config(SystemCoreClock / 1000);
}

/**
  * @brief  RTC初始化（使用LSI）
  */
void RTC_Config(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    /* ===== 调试阶段：每次都强制重新初始化 RTC ===== */
    BKP_DeInit();

    /* 开LSI */
    RCC_LSICmd(ENABLE);
    while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);

    /* 选择RTC时钟源为LSI */
    RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);

    /* 使能RTC时钟 */
    RCC_RTCCLKCmd(ENABLE);

    /* 等待RTC寄存器同步 */
    RTC_WaitForSynchro();

    /* 进入配置模式 */
    RTC_EnterConfigMode();

    /* LSI约40kHz，分频到1Hz */
    RTC_SetPrescaler(40000 - 1);

    /* 清零计数器 */
    RTC_SetCounter(0);

    /* 退出配置模式 */
    RTC_ExitConfigMode();

    /* 等待写完成 */
    RTC_WaitForLastTask();

    /* 写标记 */
    BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);

    printf("RTC init done\r\n");
}

/**
  * @brief  RTC Alarm 的 EXTI 配置
  */
void RTC_Alarm_EXTI_Config(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;

    EXTI_ClearITPendingBit(EXTI_Line17);

    EXTI_InitStructure.EXTI_Line = EXTI_Line17;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
}

/**
  * @brief  RTC Alarm 的 NVIC 配置
  */
void RTC_Alarm_NVIC_Config(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel = RTCAlarm_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  设置 sec 秒后 RTC Alarm 唤醒
  */
void RTC_SetAlarm_AfterSeconds(u32 sec)
{
    u32 now;

    RTC_WaitForLastTask();

    now = RTC_GetCounter();

    RTC_SetAlarm(now + sec);
    RTC_WaitForLastTask();

    RTC_ClearFlag(RTC_FLAG_ALR);
    RTC_WaitForLastTask();

    RTC_ITConfig(RTC_IT_ALR, ENABLE);
    RTC_WaitForLastTask();
}

/**
  * @brief  睡前关闭不必要外设
  */
void Peripheral_PowerSave_BeforeStop(void)
{
    /* 关闭TIM4 */
    TIM_Cmd(TIM4, DISABLE);
    TIM_ITConfig(TIM4, TIM_IT_Update, DISABLE);

    /* 如有需要，可关闭串口 */
    USART_Cmd(USART2, DISABLE);
//    USART_Cmd(USART3, DISABLE);

    /* OLED关显示 */
    OLED_Clear();
    // OLED_DisplayOff();

    /* LoRa进入休眠或待机 */
    // LoRa_Sleep();
}

/**
  * @brief  STOP唤醒后恢复外设
  */
void Peripheral_Restore_AfterStop(void)
{
    /* 唤醒后串口、定时器重新开启 */
    // USART_Cmd(USART2, ENABLE);
    // USART_Cmd(USART3, ENABLE);

    /* 如果STOP后串口异常，建议直接重新初始化 */
    usart2_init(4800);
    usart3_init(4800);

    /* TIM4重新初始化 */
    tim4_init();

    /* OLED开启 */
    // OLED_DisplayOn();

    /* LoRa唤醒 */
    // LoRa_Wakeup();
}

/**
  * @brief  进入STOP模式
  */
void Enter_StopMode(void)
{
    /* 关闭SysTick，避免误唤醒 */
    SysTick->CTRL &= ~(SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk);

    PWR_ClearFlag(PWR_FLAG_WU);

    PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);

    /* 醒来先开回SysTick */
    SysTick->CTRL |= (SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk);
}

