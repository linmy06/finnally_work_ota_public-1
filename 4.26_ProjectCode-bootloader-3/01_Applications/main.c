//HAL
#include "main.h"

//2、protocols
#include "log.h"  //log的消息打印
#include "mqtt.h"  //mqtt的连接

//CJSON
#include "cJSON.h"
//Fatfs —— 文件操作系统
#include "ff.h"    

//4、Modules
#include "drv_config.h"
#include "drv_net.h"  //4G模块
#include "drv_rx8111ce.h"   //外部的RTC模块
#include "drv_rs485.h"   //rs485 选择模式
//5、BSP
#include "bsp_gpio.h"
#include "bsp_uart.h"
#include "bsp_i2c.h"
#include "bsp_flash.h"
//#include "bsp_adc.h"
#include "bsp_power.h"   //低功耗控制
#include "bsp_system.h"  //时钟源
#include "bsp_sd.h"    //sd卡
//C

#include <stdio.h>  //C语言： printf的头文件
#include <string.h>  //strlen的头文件



/*********************函数声明部分********************/
void SystemClock_Config(void);  //配置时钟函数
 void Error_Handler(void);    //错误执行函数 —— 死等
/****************************************************/


/**********************************************************************************************/


#ifdef USER_APPLICATION
#define     VERSION     "application-v1.0"
#endif 

#ifdef USER_BACKUP
#define     VERSION     "backup-v1.0"
#endif

#define USER_APPLICATION_ADDRESS   (0x08020000)   //“应用程序” 的起始地址
#define USER_BACKUP_ADDRESS        (0x08040000)   //“备份区” 的起始地址


/*********************声明部分**************************/
//侦听 MQTT的数据
int listen_OTA_task(const char* fn, 
                int fl, 
                unsigned int size, unsigned int offset, 
                unsigned char* data);

extern int BootJump(uint32_t* Address);   //外部声明 “程序跳转函数”

extern unsigned char IsAppValid(void);   
/**********************************************************/


static FATFS fs;  //“文件操作系统” —— “文件操作系统” 的对象 
int main(void)
{

  /***************初始化BSP层************************/
  system_init(); //配置HAL和系统时钟源

  unsigned int isUpdate = drv_read_update(); //读取是否需要 OTA升级
  if(isUpdate != 0x99) //0x99:第一次运行（需要OTA升级） //0x99 是Flash未设置值是为0xFFFF
  {
    if(IsAppValid() == 0)
    {
      //跳转“应用程序” —— 跳转到 应用程序         
      BootJump((uint32_t *)USER_APPLICATION_ADDRESS);  //跳转到 “应用程序”
    }
    else  //若 app不完整 —— 跳转到“备份区”
    {
      //跳转“备份区” 
      BootJump((uint32_t*)USER_BACKUP_ADDRESS);   //备份区
    }
  }


  generate_crc32_table();  //软件生成 -  CRC的校验表         

  //电源部分
  power_12v_gpio_init();   //12V输出
  power_3V3_gpio_init();   //3.3V输出
  //状态灯
  led_4g_status_init();   //4G状态灯      //这个有问题？:.c 文件的函数名写错了。。
  led_485_status_init();  //485状态灯
  //串口
  bsp_usart3_init();     //串口3 - 其实调用 drv_rs485 内部也有调用这个
  bsp_usart1_init();

  //看门狗
  watchdog_wake_init();
  watchdog_done_init();

  
  printf("Bootloader Startup!!\r\n");   //打印引导程序“正在运行”
  // 4G/RS485 切换引脚
  communication_setmode_gpio_init();   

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
  //rx8111ce 外部看门狗的初始化
  rx8111ce_init();

  /******打印串口的信息********/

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
  /*******************设备连接上服务器*********************************************/
   //4G模块的 连接状态标志位
    int net_status = -1;  //一开始的状态 —— 为“未连接上”
    printf("Wait MQTT connect to server: ");  //打印等待连接的信息 
    unsigned int count = 0;   //记录 “尝试连接” 的次数

    //一直等待到 4G模块连接成功 才退出 while循环
    while(net_status != 0) //连接成功 —— 才退出
    {
        net_status = get_mqtt_state();  //获取MQTT的状态
        HAL_Delay(1000);  //1s 查询一次
   
        printf("%d, ", count++);   //打印 出“尝试连接”的次数
    }
    //  检测到 4G模块连接上 MQTT后
    printf("\r\n");  //打印“换行符”    
    //“设备”发送 上线的信息
    publish_connect_action("online");   //发送连接状态 —— “在线”的 JSON字符串
    /*****************擦除Application的信息后 —— 将新的升级信息写入Application*************************/
    // 1、擦除应用程序所在的128kb的内部flash  //参数：擦除的起始地址 ，擦除的扇区个数  
    // count = 0x20000/0x800 = 64 (要擦除的扇区个数)         //擦除 “应用程序”的 内部Flash数据
    // bsp_flash_erase(USER_APPLICATION_ADDRESS,(USER_BACKUP_ADDRESS - USER_APPLICATION_ADDRESS)/FLASH_PAGE_SIZE);


    //step执行的步骤 ：
    // 1:等待收到升级包的信息； 2: 上报请求升级包数据; 3：固化升级包数据(写入Flash)并偏移升级包请求offset和size
    // 4: 清除升级标志并且跳转到APP
    unsigned char step = 1;       //执行的步骤标志位  —— 分步
    UpgradeInfo_t updateInfo = {0};   //升级信息结构体
    unsigned int size = 2048;    // 每次请求下载的固件包数据“字节数”, 最大每次下载2kb的数据(数据长度)  //每次下载的“字节数”
    unsigned int offset = 0;    // 每次请求下载的固件包的  “偏移量”    

    unsigned char data[2048] = {0};     //收到的固件升级信息

    /*************************************/
    //MOD：新增 CRC变量（用于最终校验）
    uint32_t crc_calc = 0;
    /***********************************/

    // 主动发布 OTA的升级请求  —— 6
    publish_ota_request();  //OTA的升级请求
    //2312114141412414  //加严格的返回值判断解析(流程检验) —— 后面加
    while(1)        
    {
        // 1. 收到来自上位机的升级包信息数据：filename, filelength, version (升级信息结构体)
        // 2. 采集卡发出download request请求上位机开始发送固件数据    
        // 3. 得到上位机下发的固件数据，开始烧写到application(写入Flash中)
        // 4. 清除isUpdate，然后跳转执行application

        switch(step)
        {
          case 1: //等待收到的升级包信息
          {
            //获取 OTA的升级信息 —— 收6 的信息
            int ret = listen_OTA_task(updateInfo.filename,updateInfo.filelength,size,offset,data);
            //若：未获取成功
            if(ret != 0)      break;   //继续执行(step标志位没变-在While循环)

            //获取当前的 “升级信息”结构体 —— 旧的 
            updateInfo = drv_read_upgrade_infor();   //读取升级的结构体信息 - 为后面

            /**********************/
            offset = 0;   // ⭐ MOD：防止旧数据残留
            size = 2048;
            /***********************/

            step = 2;
            break;
          }
          case 2: //上报请求升级包数据
          {
            // OTA申请下载bin包(升级二进制文件)  - 7
            publish_ota_download_request(updateInfo.filename,size,offset);

            step = 3;
            break;
          }
          case 3: //“固化”升级包数据(写入Flash)并偏移升级包请求offset(偏移量)和size(大小)
          {
            //监测OTA的升级信息 —— 收7的数据
            int ret = listen_OTA_task(updateInfo.filename,updateInfo.filelength,size,offset, data);
            if(ret != 0)  break;

            //将获取的话题7 —— OTA升级信息写入 “备份区”的flash中 (写入Flash) 
            //写入的地址要有偏移！！  ,下载的固件报要有下载文件大小的偏移  //写入Flash的信息
            if(bsp_flash_write(USER_BACKUP_ADDRESS + offset,data,size) != 0) 
            {
              //若写入失败：
              printf("Write flash error!\r\n");
              step = 1;  //回到第1步执行
              break;
            }

            //清空data中的数据 - 由于接收剩下的数据
            memset(data,0,size);
            printf("1.offset = %d,size = %d,step = %d\r\n",offset,size,step);
            //更新文件的偏移地址
            offset += size;
            //发布 OTA的“升级进度”   - 8    
            publish_ota_progress(offset * 100/updateInfo.filelength);  //参数未当前的更新进度

            //剩余要下载的固件长度  ：filelength - offset (文件大小 - 偏移起始地址)
            size = updateInfo.filelength - offset; //剩余要读取的长度 = 固件的数据长度 - 当前的偏移长度
            if(size > 2048)
            {
              size = 2048;
            }
            //若未下载完成：文件大小 ！= 下载的偏移地址
            if(updateInfo.filelength != offset)
            {
              step = 2;    //回到第2步继续 读取 OTA升级的下载bin文件
            }
            else 
            {
              step = 4;   //获取完整的下载OTA信息后 - 执行下一步
            }
            printf("2. offset = %d, size = %d, step = %d\r\n", offset, size, step);
            break;
          }
          case 4: // 4: 清除升级标志并且跳转到APPlication(应用程序)
          {
            printf("OTA Download Finished!\r\n");  //打印下载固件完成的信息
            drv_save_update(0); //保存“不需要” OTA升级的标志位 “写入到Flash”
            
            step = 5;
            break;
          }
          case 5: //CRC32校验 Backup
          {
            printf("CRC Checking...\r\n"); //打印正在校验(校验整个下载的固件包)

            //crc32校验 backup(查看flash中的)   
            //校验 在 backup新下载的bin固件 是否完整
             crc_calc = calc_crc32(USER_BACKUP_ADDRESS,updateInfo.filelength);
            if(crc_calc != updateInfo.crc32)
            {
              printf("CRC ERROR!|r\n");

              drv_save_update(1);   

              step = 1;
              break;
            }

            printf("CRC OK!|r\n");

            step = 6;
            break;
          }
          case 6:    /// 在通过CRC32的校验后 将backup新下载的固件下载到 app中
          {
            printf("Erasing application\r\n");

            //先擦除app原来的flash(不能直接覆写)
            bsp_flash_erase(USER_APPLICATION_ADDRESS,(USER_BACKUP_ADDRESS - USER_APPLICATION_ADDRESS)/FLASH_PAGE_SIZE);
            
            //将 backup下载的升级bin信息写入app中(flash的写入)
            printf("copy Backup -> app...\r\n");

            //每次传递2048大小的bin固件到 app
            for(unsigned int i = 0; i < updateInfo.filelength;i += 2048)
            {
              unsigned char buf[2048] = {0};

              //1、先读取backup的 bin固件信息到数组
              bsp_flash_read(USER_BACKUP_ADDRESS + i,buf,2048);
              //2、将在backup读取到的固件信息写入 app
              bsp_flash_write(USER_APPLICATION_ADDRESS + i,buf,2048);

              memset(buf,0,2048);  //清空buf中的数据(传递完一次 buf后)
            }

            printf("Copy OK!\r\n");  //打印复制到 app成功

            drv_save_update(0);  //保存不要升级的标志位

            step = 7;
            break;
          }

            case 7:   //flash 新写入app完成后执行跳转程序
            {
              printf("Junp to application....\r\n");

              BootJump((uint32_t*)USER_APPLICATION_ADDRESS);  //跳转到app
              printf("Failed to jump to applications\r\n");   //打印跳转失败信息 - 若成功不会执行到这里
            }
            default: break;
        }
        
    }
  return 0;
}

/**
 * @brief 监测 OTA相关的服务器数据(OTA升级信息)
 * 
 * @param fn 
 * @param fl 
 * @param size 
 * @param offset 
 * @param data 
 * @return int 
 */
int listen_OTA_task(const char* fn, 
                int fl, 
                unsigned int size, unsigned int offset, 
                unsigned char* data)
{
    static char step = 1;       //执行的步骤标志位  —— 分布
    static unsigned char topicNum = 0;   //话题号 —— 看订阅/发布的 参数1
    static unsigned short msgLength = 0; //报文数据的长度
    static unsigned char payload[4096] = {0};   //“接收”的“报文信息数组”
    static unsigned short recvlen = 0;   //已近接收的数据长度

    //示例的报文“2,75,{"command":"SetRTC","device":"865661071495082","time":"2026.3.29,15:59:36"}”
    // 话题号
    // ，消息报文长度，JSON字符串(数据报文)
    switch(step)
    {
        case 1:   //第一步
        {
            char byte = 0 ; //存储接收的 1字节数据
            //每次接收 1字节数据
            int len = mqtt_get_msg((unsigned char*)&byte,1);   // 每次接收 1字节
            if(len > 0)
                printf("%c",byte);   //打印调试信息
            //',' 前的为 读取的 话题号
            if(len == 1 && byte != ',')
            {
              // printf("%c",byte);  //调试用的
                //话题的编号
                topicNum = topicNum * 10 + byte - '0'; //“字符串” 转 “数字”的算法
            }
            //读取到 ','后面的就不是话题号数字了
            if(byte == ',' && (topicNum >= 1 && topicNum <= 10))
            {
                 step = 2;   //步骤标志位换为2 —— 执行第2步
            }
            break;
        }
      case 2:   //第二步 
      {
          char byte = 0 ; //存储接收的 1字节数据
          //每次接收 1字节数据
          int len = mqtt_get_msg((unsigned char*)&byte,1);   // 每次接收 1字节
          if(len > 0)
              printf("%c",byte);   //打印调试信息   
          //',' 前的为 读取的 报文长度
          if(len == 1 && byte != ',')
          {
              // printf("%c",byte);  //调试用的
              //“消息报文”的长度
              msgLength = msgLength * 10 + byte - '0'; //“字符串” 转 “数字”的算法
          }
          //读取到 ','后面的就是其他数据了
          if(byte == ',' && (msgLength <= 4096))
          {
              step = 3;  
          }
          break;
      }
      case 3:   //第三步
      {
          //接收 数据字符串  //剩余读取的数据长度 = 总接收数据长度 - 已近接收的数据长度
           //数组的 索引要改变  //将解释的JSON报文信息 存储在 payload数组
          int len = mqtt_get_msg((unsigned char*)&payload[recvlen],msgLength - recvlen);   // 每次接收 1字节
          if(len > 0) //j接收的数据长度 不为0
          {
              recvlen = recvlen + len;  //更新已接受的数据长度
          }
          if(recvlen == msgLength)  //数据报文的长度 = 已接受的数据长度 (接收完成)
          {
              printf("%s",payload);
              step = 4;  //执行下一般
          } 
          break;
      }
      case 4:   //第四步
       {
   /***********分话题号处理************/
           //订阅的话题3  //5是后台原因        
           if(topicNum == 3)     ///device/ota/upgrade  - 3
           {
               parse_ota_upgrade((char*)payload);   //解析设备上传的数据  
           }
           //订阅的话题4
           else if(topicNum == 4)  ///device/ota/firmware/get   获取OTA升级的服务器数据
           {
            //解析上位机发来的 二进制升级文件
                parse_ota_download((char*)payload,fn, fl,size,offset,data);
           }

           /************执行完成后(重置相关的标志位-等待解析新的数据)*********************/
            topicNum = 0;  //话题号清0
            msgLength = 0;  //接收的数据报文长度
            memset(payload, 0, recvlen);   //payload 数组(内存)清0
            recvlen = 0;  //已接收的数据长度 - 清0
            step = 1;  //回到 第1步
           /*********************************************************************/
           //成功解析完成 - 返回0
		     return 0;
        }
            default: break;
    }
    //失败 - 返回 -1
    return -1;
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
