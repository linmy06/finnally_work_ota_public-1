//5、BSP
#include "bsp_power.h"  //功耗
#include "bsp_system.h"  //时钟

//HAL
#include "main.h"

/**
 * @brief 进入"睡眠"模式
 * 
 */
void enter_sleep_mode()
{
    //1、关闭“非唤醒”的中断，特别是嘀嗒定时器
    HAL_SuspendTick(); //关闭嘀嗒定时器的中断

    HAL_NVIC_DisableIRQ(EXTI1_IRQn); //关闭外部中断1:RTC
    HAL_NVIC_DisableIRQ(I2C2_EV_IRQn);  //参数为 I2C2的事件中断
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    HAL_NVIC_DisableIRQ(USART3_IRQn);

    //2、调用HAL库函数 进入 “睡眠”模式   //参数：主电源调节器，WFI中断进入方式
    HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON,PWR_SLEEPENTRY_WFI);

    //3、唤醒后，恢复原理关闭的中断
    HAL_ResumeTick();  //恢复嘀嗒定时器

    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_EnableIRQ(I2C2_EV_IRQn);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
}



/**
 * @brief 进入 “停止”模式
 * 
 */
void enter_stop_mode()
{
    //1、清除非唤醒 的中断
    HAL_NVIC_DisableIRQ(EXTI1_IRQn); //RTC的
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU); //清除唤醒标志 (不是必须的)

    //2、调用HAL库函数进入 stop模式  //参数：低功耗电压调节器，进入模式方式：中断
    HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON,PWR_STOPENTRY_WFI);
    //3、唤醒后重新配置 系统的时钟
    system_init();   //重新初始化时钟源 (必须)
    //4、恢复原来关闭的 非唤醒中断
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}


void enter_standby_mode()
{
    //1、关闭非唤醒的中断
    HAL_NVIC_DisableIRQ(EXTI1_IRQn);
    //2、检查是否从 standby恢复运行的，如果是就清除SB标志位
    if(__HAL_PWR_GET_FLAG(PWR_FLAG_SB) != RESET)
    {
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);  //清除标志
     }
    //3、先关闭 standby的 唤醒源
    HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1); //关闭唤醒引脚
    //4、清除 WU位 
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
    //5、配置 standby的 唤醒源
     HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);
    //6、调用HAL库函数 进入 “待机”模式
     HAL_PWR_EnterSTANDBYMode();
    //7、唤醒后 重新配置时钟源和 恢复关闭的中断
     system_init();  //重新配置时钟源
     HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}

