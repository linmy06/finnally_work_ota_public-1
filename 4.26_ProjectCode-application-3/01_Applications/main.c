//HAL
#include "main.h"

//1、app
#include "report.h"
#include "work.h"
#include "listen.h"

//2、protocols
#include "log.h"  //log的消息打印
#include "mqtt.h"  //mqtt的连接 

//3、Middlewares
// Freertos
#include "FreeRTOS.h"
#include "task.h"
//CJSON
#include "cJSON.h"
//Fatfs —— 文件操作系统
#include "ff.h"    

//4、Modules
#include "drv_config.h"
#include "drv_net.h"  //4G模块
#include "drv_rs485.h"  //RS485 模块
#include "drv_vm501.h"  //VM501 振弦采集仪
#include "drv_rx8111ce.h"   //外部的RTC模块

//5、BSP
#include "bsp_gpio.h"
#include "bsp_adc.h"   
#include "bsp_i2c.h"
#include "bsp_uart.h"
#include "bsp_sw_i2c.h"
#include "bsp_flash.h"
#include "bsp_power.h"   //低功耗控制
#include "bsp_system.h"  //时钟源
#include "bsp_sd.h"    //sd卡
//C

#include <stdio.h>  //C语言： printf的头文件
#include <string.h>  //strlen的头文件


//定义的版本号  
#ifdef USER_APPLICATION 
#define     VERSION     "app-vibration-collector-v1.1"  //“应用”程序
#endif 

//备份程序
#ifdef USER_BACKUP
#define     VERSION     "backup-vibration-collector-v1.0" 
#endif 




/*********************函数声明部分********************/
void SystemClock_Config(void);  //配置时钟函数
 void Error_Handler(void);    //错误执行函数 —— 死等
/****************************************************/

static FATFS fs;  //“文件操作系统” —— “文件操作系统” 的对象 


// 任务1：等待其他任务 传递 "cmd指令"来 "上报数据" 、 "状态" 或者 "进入休眠模式"

// 任务2：根据工作模式（"休眠"模式或者"定时"模式）决定执行逻辑：传递"数据"、"状态"上报指令，
//        休眠模式:等待30s传递进入休眠指令
//        定时模式：等待 "rtc芯片" 的wkup信号来周期的传递数据、状态上报至零

// 任务3：定时查询4G模组和服务器的 "连接状态" ，侦听服务器 "下发的数据","解析" 数据,并且 "执行" 控制指令

/**********************************************************************************************/

int main(void)
{

  /***************初始化BSP层************************/
  system_init(); //配置HAL和系统时钟源

  generate_crc32_table();  //软件生成 -  CRC的校验表         
  
  unsigned int FristRun_flag = drv_read_first_run();    
  if(FristRun_flag != 0x99) //未初始化过
  {
    char types[MAX_CHANNEL_COUNT] = {0};  //通道配置类型 - 清空
    drv_save_channel_type(types); //保存通道类型的设置
    drv_save_first_run();    //保存初始化完成标志    
}

  //1、MQTT通信的工作模式
  WorkMode_t work = drv_read_workmode();  //读取工作模式
  if(work.mode != 0 && work.mode != 1 ) //模式的标志位不对 - 没有设置过
  {
    work.mode = TimerReport; //标志位 设置为： 定时模式
    work.period = 300;  //周期：5分钟

    drv_save_workmode(work);  //保存模式的设置
  }
  rx8111ce_set_wkup(work.period);  //RTC的定时时间 —— 保存设置

  //是否 调试信息上传
  unsigned int debug_flag = drv_read_debug();  //读取当前的调试标志位
  if(debug_flag != 0 && debug_flag != 1) //未初始化过
  {
    drv_save_debug(0);  // ‘关闭’ 调试上传
  }

  //固件的版本信息
  char version[64]  = {0};     
  drv_read_version(version);  // 版本号的格式：项目名+v+b版本序号，振弦：vibration-collector-v_1_θ（1.0版本)
  //查找 字符串 “vibration-collector-v”
  if(strstr(version,"vibration-collector-v") == 0) //没有查找到
  {
    drv_save_version(VERSION);  //保存初始的版本：打印当前的"固件版本"
  }


  //电源部分
  power_12v_gpio_init();   //12V输出
  power_3V3_gpio_init();   //3.3V输出
  //状态灯
  led_4g_status_init();   //4G状态灯      //这个有问题？:.c 文件的函数名写错了。。
  led_485_status_init();  //485状态灯
  //看门狗
  watchdog_wake_init();   //看门狗检测复位
  watchdog_done_init();   //喂狗引脚
  //ADC
  power_input_adc_init();  //ADC 初始化 // 之前一直进硬件中断就是因为漏了这个。。。
  //串口
  bsp_usart3_init();     //串口3 - 其实调用 drv_rs485 内部也有调用这个
  bsp_usart1_init();
  
  //初始化 串口之后才能打印信息
  printf("Application Startup!!\r\n");   //应用程序正在运行 
  printf("version:%s\r\n", VERSION);     //打印版本号 //


  // 4G/RS485 切换引脚
  communication_setmode_gpio_init();   
  //rx8111ce 外部看门狗的初始化
  rx8111ce_init();



  
  /***************4G模块的AT指令设置***************/
   unsigned char communicate_mode = communication_mode_get();
   if(communicate_mode == NET_model) //4G网络模式
   {
    drv_net_init();
   }
   else if(communicate_mode == RS485_model) //RS485 通信模式  
   {
     drv_rs485_init();
   }
   printf("Communicate Mode is %d\r\n",communication_mode_get());

   vm501_init();  //初始化振弦 
  /***************读取当前的通道数************************/
   unsigned int channel_count = drv_read_channel_count();
   if(channel_count > MAX_CHANNEL_COUNT)
   {
    drv_save_channel_count(MAX_CHANNEL_COUNT);  //最多16通道数
   }

  /**************Fatfs和log的测试************************/
  /************1、先挂载文件系统**************/
  // //1、挂载“文件系统”
  // FRESULT fr = f_mount(&fs,"0:/",0);  //参数：文件系统，路径，挂载方式
  // if(fr != FR_OK) 
  // {
  //   printf("Error. Failed to mont FATFS.\r\n");   
  //   while (1);  //卡死程序 。。
  // }
  /*****************转文件系统的操作(创建Fatfs的盘)*****************/
  // DWORD clsts = 0;    //文件的数量
  // FATFS *pfs = NULL;   //文件的指针地址  //“双重指针”
  //   // 在调试定位到f_open打开文件的时候会卡住，老师怀疑文件系统操作SD卡的时候
  //   // 该SD卡并不是一个完全兼容“FAT系统”的文件系统，所以使用“f_getfree”查看是否是一个标准的FAT支持的文件系统
  //   // 如果不是的话就使用“f_mkfs”API函数 创建一个 “FAT文件系统”
  //   // 后经过验证确实是这个问题导致的。 - 文件系统不兼容 
  //   // 这个问题的定位，是老师的经验直觉察觉，大家初学的时候不能一下子定位到是很正常的，因为你们对FATFS并不熟悉
  //   // 熟悉了FATFS之后，了解它众多的可能的问题之后，踩坑多了之后自然就会有这样的直觉。
  // fr = f_getfree("0:/",&clsts,&pfs);   //得到磁盘的扇区 —— 磁盘 (剩余的磁盘大小)
  // if(fr == FR_NO_FILESYSTEM)  //返回值为 —— “无文件系统”
  // {
  //   //创建 兼容的文件系统 //参数：路径"0:/"" - SD卡， ， 大小
  //   f_mkfs("0:/",NULL,NULL,1024);
  // }
  /****************************************************************/

  //把 JSON的内存管理 替换成 Freertos的内存管理
  cJSON_Hooks hooks = {pvPortMalloc,vPortFree}; //用Freertos的 内存管理
  cJSON_InitHooks(&hooks);

  /********Freertos部分************/
  //创建任务：参数： 任务入口函数，任务名，任务的栈大小，传递的参数，优先级，任务句柄
  // xTaskCreate(test,"test",256,NULL,1,NULL);

  create_report_task();  //任务1     —— 优先级4 (最高)
  create_work_task();    //任务2      —— 优先级1
  create_listen_task();     //创建任务3 - 优先级1

  //启动任务调度器  —— 在执行之前，最后一次创建的任务 最先执行
  vTaskStartScheduler();

  return 0;
}

/*******************************************************************************/



void Error_Handler(void)
{

  __disable_irq();
  while (1)
  {
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

  if (htim->Instance == TIM8) //判断是用哪一个定时器 —— 定时器8 作为时基
  {
    HAL_IncTick();  //嘀嗒定时器初始化
  }

}
