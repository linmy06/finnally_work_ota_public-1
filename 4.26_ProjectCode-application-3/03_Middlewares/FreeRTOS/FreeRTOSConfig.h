/* USER CODE BEGIN Header */
/*
 * FreeRTOS Kernel V10.3.1
 * Copyright (C) 2017 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * http://www.FreeRTOS.org
 * http://aws.amazon.com/freertos
 *
 * 1 tab == 4 spaces!
 */
/* USER CODE END Header */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * Application specific definitions.
 *
 * These definitions should be adjusted for your particular hardware and
 * application requirements.
 *
 * These parameters and more are described within the 'configuration' section of the
 * FreeRTOS API documentation available on the FreeRTOS.org web site.
 *
 * See http://www.freertos.org/a00110.html
 *----------------------------------------------------------*/

/* USER CODE BEGIN Includes */
/* Section where include file can be added */
/* USER CODE END Includes */

/* Ensure definitions are only used by the compiler, and not by the assembler. */
#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
  #include <stdint.h>
  extern uint32_t SystemCoreClock;
#endif



#define configUSE_PREEMPTION                     1   //启用： 任务的"抢占式调度"   
#define configSUPPORT_STATIC_ALLOCATION          0  
#define configSUPPORT_DYNAMIC_ALLOCATION         1   //动态任务创建
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0

#define configCPU_CLOCK_HZ                       ( SystemCoreClock )  //CPU的"时钟频率"
#define configTICK_RATE_HZ                       ((TickType_t)1000)   //系统时钟频率(嘀嗒定时器)
#define configMAX_PRIORITIES                     ( 56 )     //最大的任务优先级数
#define configMINIMAL_STACK_SIZE                 ((uint16_t)128)   //任务最小栈大小
#define configTOTAL_HEAP_SIZE                    ((size_t)0xA000)     //Freertos的堆大小 ：1024字节=1KB // FreeRTOS 内存管理方式4：数字 × 4 = 实际字节数
#define configMAX_TASK_NAME_LEN                  ( 16 )          //任务名的最大长度
#define configUSE_TRACE_FACILITY                 1     
#define configUSE_16_BIT_TICKS                   0
/*************同步与互斥机制的配置**********/
#define configUSE_MUTEXES                        1    //开启 "互斥锁"
#define configQUEUE_REGISTRY_SIZE                8    //"队列"的大小
#define configUSE_RECURSIVE_MUTEXES              1    //开启 "递归互斥锁"
#define configUSE_COUNTING_SEMAPHORES            1    //开启 "计数信号量"
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0   

/* Co-routine definitions. */
#define configUSE_CO_ROUTINES                    0
#define configMAX_CO_ROUTINE_PRIORITIES          ( 2 )

/* Software timer definitions. */

/*************软件定时器的配置*******************/
#define configUSE_TIMERS                         1    //开启 "软件定时器"
#define configTIMER_TASK_PRIORITY                ( 2 )   //"软件定时器" 服务函数的优先级
#define configTIMER_QUEUE_LENGTH                 10    //  "软件定时器" 队列长度
#define configTIMER_TASK_STACK_DEPTH             256   //软件定时器任务栈的大小


/* Set the following definitions to 1 to include the API function, or zero
to exclude the API function. */
/***********************Freertos的 API函数是否开启**********************************/
#define INCLUDE_vTaskPrioritySet            1         //设置任务优先级
#define INCLUDE_uxTaskPriorityGet           1         //获取任务优先级
#define INCLUDE_vTaskDelete                 1         //删除任务
#define INCLUDE_vTaskCleanUpResources       0         
#define INCLUDE_vTaskSuspend                1         //挂起任务
#define INCLUDE_vTaskDelayUntil             1         //绝对延时
#define INCLUDE_vTaskDelay                  1         //阻塞延时
#define INCLUDE_xTaskGetSchedulerState      1         //获取任务调度器状态
#define INCLUDE_xTimerPendFunctionCall      1         
#define INCLUDE_xQueueGetMutexHolder        1        //获取互斥锁的持有者
#define INCLUDE_uxTaskGetStackHighWaterMark 1         //获取任务栈使用情况
#define INCLUDE_xTaskGetCurrentTaskHandle   1         //获取当前任务句柄
#define INCLUDE_eTaskGetState               1       //获取当前任务状态
#define INCLUDE_xTaskGetHandle              1         //获取任务句柄


#define USE_FreeRTOS_HEAP_4    //内存管理方式为   ———— 内存管理方式4 (最常用)  //内存管理方式4


#ifdef __NVIC_PRIO_BITS
 /* __BVIC_PRIO_BITS will be specified when CMSIS is being used. */
 #define configPRIO_BITS         __NVIC_PRIO_BITS
#else
 #define configPRIO_BITS         4         
#endif


#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY   15  //设置的最低中断优先级


#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5 //可调用 Freertos的 最高中断优先级 


#define configKERNEL_INTERRUPT_PRIORITY 		( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

#define configMAX_SYSCALL_INTERRUPT_PRIORITY 	( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )


#define configASSERT( x ) if ((x) == 0) {taskDISABLE_INTERRUPTS(); for( ;; );}


#define vPortSVCHandler    SVC_Handler
#define xPortPendSVHandler PendSV_Handler




#define xPortSysTickHandler SysTick_Handler

//#define USE_CUSTOM_SYSTICK_HANDLER_IMPLEMENTATION 0


#endif /* FREERTOS_CONFIG_H */
