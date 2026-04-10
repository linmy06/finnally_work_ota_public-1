
//2、 Protocols
#include "log.h"

//3、Middlewares
#include "ff.h"   //Fatfs 文件系统的头文件

//4、Modules
#include "drv_rx8111ce.h"

//C
#include <stdio.h>   //printf
#include <string.h>   //strlen


//LOG 的类型二维数组
const char LogTypeString[][16] = {"Debug","Error","Warning","Notice","Inof","Data"};



//格式：[日期][类型]:<函数名>[行号]\n
//{内容}\n


/**
 * @brief  log打印信息的函数
 * 
 * @param log_type  log的类型
 * @param function   函数
 * @param line     所在的行数
 * @param data     写入的日志信息
 */
void log_record(logType_t log_type,const char* function,unsigned int line,const char* data)
{
    // //获取RTC的当前时间
    // RTCTime_t rtc_time = rx8111ce_get_time();


    // //打开/创建日志文件  //文件名称的格式： 20260322.txt
    // char filename[13] = {0};  
    // sprintf(filename,"%4d%2d%2d.txt",rtc_time.year,rtc_time.month,rtc_time.day); //字符串赋值

    // /**********************文件系统中的操作****************/
    // FRESULT fr;   // FAT操作的 返回值
    // FIL fp;     //文件对象

    // //1、打开/创建“文件”等
    // fr = f_open(&fp,filename, FA_WRITE | FA_OPEN_ALWAYS);   //写，不存在就创建
    // if(fr != FR_OK)
    // {
    //     printf("Error. Failed to open %s.<%d>\r\n",filename,fr);     //打开/创建文件失败？？？
    //     return;
    // }

    // //2、将文件指针 移动到 文件的1末尾： —— 类似输入光标指到末尾
    // fr = f_lseek(&fp,f_size(&fp));
    // if(fr != FR_OK)
    // {
    //     printf("Error. Failed to set pointer in %s.<%d>\r\n", filename, fr);
    //     f_close(&fp);   //关闭Fatfs的文件   
    //     return;
    // }

    // //3、构建文件系统的头部
    // char header[128] = {0};

    // //格式化获取到 的"RTC时间信息"
    // sprintf(header,"[%4d.%2d.%2d-%2d:%2d:%2d][%s] > Function:<%s>, Line:<%d>:\n",
    //         rtc_time.year, rtc_time.month, rtc_time.day, rtc_time.hour, rtc_time.min, rtc_time.sec,
    //         LogTypeString[log_type],
    //         function, line);

    // //（1）先写入头部的信息  —— 头部
    // UINT byteswriteen = 0;   //成功写入的FATFS文件位数
    // fr = f_write(&fp, header,strlen(header),&byteswriteen);

    // //若调用 FATFS的写入失败 —— 实际写入的FATFS数据的位数 不匹配
    // if(fr != FR_OK || byteswriteen != strlen(header))
    // {
    //     printf("Error. Failed to write header into %s.<%d>\r\n", filename, fr);
    //     f_close(&fp);
    //     return;
    // }

    // //（2） 写入日志的数据
    // byteswriteen = 0;
    // fr = f_write(&fp,data,strlen(data),&byteswriteen);
    // if(fr != FR_OK || byteswriteen != strlen(data))
    // {

    //     printf("Error. Failed to write data into %s.<%d>\r\n", filename, fr);
    //     f_close(&fp);  //关闭文件
    //     return;
    // }

    // //(3)写入换行符号
    // byteswriteen = 0;
    // char tail[3] = "\r\n";
    // fr = f_write(&fp, tail, strlen(tail),&byteswriteen);
    // if(fr != FR_OK || byteswriteen != strlen(tail))
    // {
    //     printf("Error. Failed to write tail into %s.<%d>\r\n", filename, fr);   //打开不了？
    //     f_close(&fp);
    //     return;
    // }

    // //4、 同步缓存区的数据同步到 SD卡中
    // f_sync(&fp);

    // //5、最后关闭文件
    // f_close(&fp);
    // //打印信息
    // printf("%s",header);    //头部
    printf("%s\r\n",data);   //log的信息

}



