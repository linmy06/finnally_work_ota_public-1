//1、app
#include "work.h"   //任务2： 
#include "report.h"   //任务1

//2、pro
#include "log.h"
//3、Midd
#include "FreeRTOS.h"
#include "task.h"   //任务的头文件

//4、Modules
#include "drv_config.h"  //驱动配置
//5、Bsp
#include "bsp_power.h"
#include "bsp_gpio.h"

//c
#include <stdio.h>  //printf的


//1、循环读取 “当前设置工作状态”，后面分模式处理
//2. 在“睡眠模式”： 给 任务1 发送任务通知值(上报数据和工作模式)，
// 在等待到任务1的任务通知值(上报完成)，延迟30s后 给“任务1”发送任务通知值(进入睡眠模式)，等待任务1执行进入睡眠模式的操作 

//3、在“定时模式”： 若出发定时喂狗(到定时周期)，给“任务1”发送任务通知值(上报数据和工作模式)，喂狗



//(工作模式的上报)
// 任务2：根据工作模式（"休眠"模式或者"定时"模式）决定执行逻辑：传递"测量的数据"、"状态"上报指令，
//        休眠模式:等待30s传递 “进入休眠指令”
//        定时模式：等待 "rtc芯片" 的wkup信号来周期的传递数据、状态上报至零

void work_task(void *arg)
{
    // 获取任务1的句柄
    TaskHandle_t report_handle = xTaskGetHandle("Report Task");  //获取 "任务1"的句柄
    is_rtc_wkup();  //判断是否要RTC唤醒， 触发后将标志位重置 （是否触发"外部看门狗"）
    //分模式设置  “睡眠”模式 /  “定时”模式    
    while(1)
    {   
        //读取当前设置的工作模式 ：读取在Flash中的标志位(application的main.c中有设置flash) 
        WorkMode_t workmode = drv_read_workmode();  //读取 “当前的工作模式” —— 配置信息在 Flash中
        
        //1、“睡眠” 模式 —— 要有设置工作模式的JSON报文 才会触发
        if(workmode.mode == SleepReport)  //1：枚举值
        {
            //任务1的句柄不为空  —— 任务1存在 
            if(report_handle != NULL)  //任务1的句柄 "不存在"
            {
                //发送 “任务通知数据” —— 给任务1  // 数据 和 工作状态  
                //参数： 发送给的任务句柄，发送的"任务通知值" ，通知方式“按位或” (枚举是按位的数值)        
                BaseType_t ret = xTaskNotify(report_handle,ReportWorkStatus | ReportData,eSetBits);
                if(ret != pdPASS) //若“任务通知发送  "不成功"
                {
                    //打印错误信息   
                    printf("Error. Failed to send notify to report task.\r\n");
                }

                //等待任务1的发布完成的 任务通知  —— 接收任务1的 任务通知
                //阻塞 等待 “任务通知值”  //参数： 收到数据后清零，阻塞等待时间
                unsigned int notify = ulTaskNotifyTake(pdTRUE,portMAX_DELAY); //阻塞等待“任务通知值”
                if(notify == ReportFinished)  //收到“数据发布完成”的通知 —— 任务1给的
                {
                    //等待30s后 进入睡眠模式
                    vTaskDelay(30000);   
                    //发布 进入睡眠模式的“任务通知值”  —— 给 “任务1” 发送“进入休眠模式”的 任务通知值
                    //参数： 发送给的任务句柄(任务1)，发送的任务通知值，通知方式：按位或
                    ret = xTaskNotify(report_handle,EnterSleep,eSetBits);
                    if( ret != pdPASS)
                    {
                        //打印错误信息
                        printf("Error. Failed to send notify to report task.\r\n");
                    }
                }
            }
        }
        //2、“定时”模式 —— 触发RTC时：上报一次"通道侧脸数据"和"工作的状态"
        else if(workmode.mode == TimerReport)  //0：枚举值
        {
            //等待 RTC的自动触发唤醒 
            if(is_rtc_wkup() == need_feed_dog)  //需要喂狗(RTC触发唤醒 —— 2h触发一次)
            {
                /****************“喂狗前”继续 发送 “测量数据” 和 “工作状态”***********************/
                //给 任务1发送任务通知  —— 给任务1
                BaseType_t ret =xTaskNotify(report_handle,ReportData | ReportWorkStatus,eSetBits);
                if(ret != pdPASS)
                {
                    //打印错误信息
                    printf("Error. Failed to send notify to report task.\r\n");
                }
            }
        }
        /**************************************************************/
        //喂狗 - 2h触发一次
        watchdog_feed();

        //添加一个 delay 让本任务进入阻塞状态，以便 本任务优先级相同或 让优先级比本任务低的有 机会“执行调度”
        vTaskDelay(1);       //任务让步 —— 避免和 “任务3” 互相影响 
    }
}



//创建设置工作模式的任务  
//优先级 ： 1 在rtos的优先级最低 
void create_work_task(void) 
{
    //创建任务2： 优先级最低
    BaseType_t ret = xTaskCreate(work_task,"Work Task",128,NULL,1,NULL);
    if(ret != pdPASS)
    {
        //记录错误的信息
        LogRecord(LOG_DEBUG,"Error. Failed to Create Work Task.\r\n");
    }
}
