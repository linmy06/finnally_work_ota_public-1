//1、app
#include "report.h"   //发布的任务1
#include "listen.h"   //检测的任务 3
//2、pro
#include "mqtt.h" 
#include "log.h"   //日志
//3、Midd
#include "FreeRTOS.h"  //Freertos 
#include "task.h"   //任务的头文件

//5、Bsp
#include "bsp_power.h"  //控制电源的引脚 —— 低功耗
#include "bsp_gpio.h"

//c
#include <stdio.h>  //printf的C头文件


//1. 设备上电时：等待接收 任务3(“Online”)的任务通知值 (上报数据 和 工作状态) 
//2、 更具任务2发送过来的任务通知值 - 设置工作的模式


 // 任务1：等待其他任务(任务2) 传递 "cmd指令"来 "上报数据" 、"工作状态" 或者 "进入休眠模式"
void report_task(void *param)
{
    while(1)
    {
        //阻塞等待“任务通知”   （获取） ——  有“阻塞等待” 因此没有最后加任务让步 vtaskDelay(1);  
        //参数： 收到通知是否清零：pdTRUE(需要)，“阻塞”等待时间
        //返回值： 等到了：> 0 数值为通知的次数   , =0 未接收到  
        unsigned int command = ulTaskNotifyTake(pdTRUE,portMAX_DELAY);  //接收任务2 发送过来的 “任务通知数值”
        
        //1、上报设置的“工作状态”   
        if(command & ReportWorkStatus)  //不为1
        {
            //“设备”发送设置的工作状态
            publish_workstatus();   //JSON字符串
        }
        //2、上报“测量的数据”
        if(command & ReportData)
        {
            //“设备”上报测量的数据
            publish_data();   //JSON字符串
            /*************发送数据完成后给任务2发送发送完成的任务通知*********/
            TaskHandle_t work_handle = xTaskGetHandle("Work Task");  //获取 任务2的句柄 —— 任务2的句柄
            if(work_handle != NULL)   //有任务2的句柄  —— 任务2存在
            {
                //向任务2 发送“任务通知数据”   （发送）   —— 告诉任务2数据发送完成
                //参数：通知的任务句柄，发送的任务通知数据，通知的方式：“覆写”      
                BaseType_t ret = xTaskNotify(work_handle,ReportFinished,eSetValueWithOverwrite);
                if(ret != pdPASS)   //若：发送失败
                {
                    printf("Error. Failed to send notify to work task.\r\n");
                }
            }
        }
        //3、进入睡眠模式：停止2H的数据测量上报等
        else if(command & EnterSleep)
        {
            //发布 设备的下线信息  —— 下线的JSON报文
            publish_connect_action("offline");  //下线 JSON报文信息
            //删除 listen任务 (任务3)
            TaskHandle_t listen = xTaskGetHandle("Listen Task");
            vTaskDelete(listen);   //删除任务3 ：数据的监听，接收订阅话题1，2的报文并解析执行     

            /*******进入低功耗********/
            //关闭电源
            power_3V3_disable(); 
            power_12V_disable(); 

            //进入“停止”模式  —— "低功耗" 最常用
             //只有外部的RTC —— 触发RTC唤醒才会执行下面的代码
            enter_stop_mode();    //rx8111ce_set_wkup 函数动态设置RTC的“触发周期”

            /*******唤醒****/
            power_3V3_enable();
            power_12V_enable();
            //重新创建任务3   
            create_listen_task();  //创建后跳转到任务3   
        }
    }
}



//  @brief //创建任务1 ： 上报数据 —— 优先级最高 （最大优先级 - 1）
 //  //优先级： 最大任务优先级(configMAX_PRIORITIES) - 1

void create_report_task(void)
{
    //创建任务1   ，内存 10K ： 1024字节 = 1KB  ：// FreeRTOS 内存管理方式4：数字 × 4 = 实际字节数
    //参数：任务入口函数，任务名，任务的栈大小，传递的参数，任务句柄
    BaseType_t ret = xTaskCreate(report_task,"Report Task",2560, NULL,configMAX_PRIORITIES - 1 ,NULL);
    if(ret != pdPASS)   
    {
        //存储错误的日志信息 
        LogRecord(LOG_DEBUG,"Error. Failed to Create Report Task.\r\n");
    }
}
