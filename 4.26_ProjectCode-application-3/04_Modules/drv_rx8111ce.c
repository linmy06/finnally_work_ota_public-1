//4、Modules
#include "drv_rx8111ce.h"  //外部RTC


//5、BSP
#include "bsp_i2c.h"   
#include "bsp_gpio.h"
#include "bsp_uart.h"

//HAL
#include "main.h"

//c
#include <stdlib.h> //malloc  
#include <string.h>
#include "time.h"

/*****************************************/
//平年的每个月的天数 :平年的，如果时闰年 2月天数要加1
static unsigned char day_in_month[12] = {
    31,28,31,30,31,30,31,31,30,31,30,31
};
/***************内部的静态函数声明**************/
//向寄存器写 1字节的数据
static void write_byte(unsigned char reg,unsigned char value);
//向寄存器写 多个字节的数据
static void write_bytes(unsigned char reg,unsigned char *pdata,unsigned char len);

//读取 寄存器的 1字节数据
static unsigned char read_byte(unsigned char reg);
//读取寄存器的 多字节数据
static void read_bytes(unsigned char reg,unsigned char* pdata,unsigned char len);
//判断当前年份是否为“闰年”
static int rx8111ce_is_leap_year(unsigned char year);
//获取当前月份的天数
static int rx8111ce_month_days(unsigned char month,unsigned char year);
//将十进制数据转换成BCD码
static unsigned char bin_to_bcd(unsigned char value);
//BCD值换成 十进制值
static unsigned char bcd_to_bin(unsigned char value);
//获取对应的BCD码时间
static RTCTime_t get_bcd_time(RTCTime_t dt);
//获取当前的十进制 时间值
static RTCTime_t get_bin_time(RTCTime_t dt);
/**********************************************/



/**
 * @brief  外部RTC的上电初始化 //“VLF位” —— 管理上电初始化
 * 
 * @return int 
 */
int rx8111ce_init()
{
    //1、初始化外设相关的引脚
    wakeup_pin_init();  //RTC的唤醒引脚
    int ret =bsp_i2c1_init();   //初始化I2C1 通信引脚
    HAL_Delay(50);   //等待至少40ms
    if(ret < 0)  return ret;

    //2、读取 VLF位的数据释放为 0 (0x1E地址的第2位)
    unsigned char VLF_flag = 0;
    ret = bsp_i2c1_read(0x1E,&VLF_flag,1);  //读取0x1E地址的数据(整个):返回值 为读取的数据长度
    if(ret < 0) return ret;  

    //循环判断 读取到VLF的值 为“1”时：将VLF置为‘0’才执行下面的初始化
    while((VLF_flag & 0x02) != 0)
    {
        //若此时的 VLF位的值不为‘0’ —— 清除 VLF位
        VLF_flag = VLF_flag & ~0x02;  //只将第2位置0
        ret = bsp_i2c1_read(0x1E,&VLF_flag,1);  //再重新读取 VLF的值
        if(ret < 0) return ret;

        HAL_Delay(500);  //等待超过300ms

        //再次读取VLF的位 —— 此时已经被置‘0’
        ret = bsp_i2c1_read(0x1E,&VLF_flag,1);
        if(ret < 0) return ret;
    }
    // clear all interupt in INT pin     ：清除所有定时器初始数据(控制寄存器0x1F)
    unsigned char ctrl = read_byte(0x1F);
    ctrl &= 0x01;     //STOP位为 1 —— 停止RTC的倒时计数
    write_byte(0x1F, ctrl);

    
    //若开始 VLF就为 0 —— 直接返回成功
    return 0;
}   

/***************************n内部静态函数*********************************************/

/**
 * @brief 写一字节数据到寄存器
 * 
 * @param reg  寄存器的地址
 * @param value  写入的数值
 */
static void write_byte(unsigned char reg,unsigned char value)
{
    unsigned char buf[] = {reg,value};
    //通过I2C1发送 ： 外部RTC的从机地址是：0x64
    bsp_i2c1_write(0x64,buf,1);
}


/**
 * @brief 向寄存器写多为的数据 (硬件I2C)
 * 
 * @param reg   寄存器的地址 
 * @param pdata  写入的数据
 * @param len   要写入的字节数
 */
static void write_bytes(unsigned char reg,unsigned char *pdata,unsigned char len)
{
    //给数组申请动态内存：为什么不用静态？- 第三个参数不固定，每次占用空间不同
    unsigned char* buf = (unsigned char*)malloc(len + 1);
    buf[0] = reg;  //寄存器的地址：先发送从机地址
    memcpy(&buf[1],pdata,len); //从数组的第2位 复制要写入的数据
    //按照顺序发送I2C的数据
    bsp_i2c1_write(0x64,buf,len+1);
    free(buf);  //释放申请的内存空间
}

/**
 * @brief  读取1字节的寄存器数据
 * 
 * @param reg    寄存器的地址
 * @return unsigned char    返回：读取到的1字节数据
 */
static unsigned char read_byte(unsigned char reg)
{
    //1、发送 外设的从机地址 
    bsp_i2c1_write(0x64,&reg,1);
    //2、读取 寄存器的数据
    unsigned char data = 0;
    bsp_i2c1_read(0x64,&data,1);
        return data;
}


/**
 * @brief  读取多个字节的数据
 * 
 * @param reg    寄存器的地址
 * @param pdata  数据存储的指针(存读取数据的数组)
 * @param len    读取的字节数
 */
static void read_bytes(unsigned char reg,unsigned char* pdata,unsigned char len)
{
    //1、发送从机地址
    bsp_i2c1_write(0x64,&reg,1);
    //2、读取 寄存器的数据
    bsp_i2c1_read(0x64,pdata,len);
}
    


/**
 * @brief 判断是否为 “闰年”
 * 
 * @param year  传入的年数
 * @return int  返回： 闰年：1， 平年：0
 */
static int rx8111ce_is_leap_year(unsigned char year)
{
    //闰年的判断条件：年数可以被4整除，但不能被100整除，年数可以被400整除
    return ((year%4 == 0 && year%100 != 0) || year%400 == 0);
}


/**
 * @brief 获取指定月份的天数
 * 
 * @param month  传入的月份 _ 2月要特殊处理
 * @param year  传入的年数   
 * @return int  返回： 指定月份的天数
 */
static int rx8111ce_month_days(unsigned char month,unsigned char year)
{
    //如果是闰年的2月 —— 2月的天数要在平年的基础上加1
    int days =  day_in_month[month - 1] + (rx8111ce_is_leap_year(year) && month == 2);
    return days;

}


/**
 * @brief 10进制数转换成BCD码
 * 
 * @param value  传入的10进制数
 * @return unsigned char  返回：BCD码
 */
static unsigned char bin_to_bcd(unsigned char value)
{
    //10进制数转换成BCD码 的算法：
    return (((value / 10) << 4) | (value % 10));
}


/**
 * @brief BCD码转换成10进制数
 * 
 * @param value  传入的BCD码
 * @return unsigned char  返回：10进制数
 */
static unsigned char bcd_to_bin(unsigned char value)
{
    //BCD码转换成10进制数的算法：
    return (((value >> 4) * 10) + (value & 0x0F));
}


/**
 * @brief Get the bcd time object 获取对应的BCD时间
 * 
 * @param dt  传入的十进制时间值
 * @return RTCTime_t   返回:BCD时间值
 */
static RTCTime_t get_bcd_time(RTCTime_t dt)
{
    //给结构体的成员对象赋值对应的 BCD时间值
    RTCTime_t rtc_time = {
        .sec = bin_to_bcd(dt.sec),
        .min = bin_to_bcd(dt.min),
        .hour = bin_to_bcd(dt.hour),
        .week = bin_to_bcd(dt.week),
        .day = bin_to_bcd(dt.day),
        .month = bin_to_bcd(dt.month),
        .year = bin_to_bcd(dt.year),
    };
    return rtc_time;  //返回RTC的时间结构体
}


/**
 * @brief Get the bin time object 获取对应的十进制时间
 * 
 * @param dt   传入的BCD时间值
 * @return RTCTime_t  返回：BCD对应的十进制事件
 */
static RTCTime_t get_bin_time(RTCTime_t dt)
{
    //给RTC的时间结构体 赋值新数值
    RTCTime_t rtc_time ={
        .sec = bcd_to_bin(dt.sec),
        .min = bcd_to_bin(dt.min),
        .hour = bcd_to_bin(dt.hour),
        .week = bcd_to_bin(dt.week),
        .day = bcd_to_bin(dt.day),
        .month = bcd_to_bin(dt.month),
        .year = bcd_to_bin(dt.year) + 2000,
    };
    //返回对应的结构体对象
    return rtc_time;
}

/****************************************************************/


/**
 * @brief 判断RTC的时间参数“是否合法”
 * 
 * @param dt  RTC的时间结构体对象
 * @return int  1：不合法 ，0：合法(valid)
 */
int rx8111ce_is_time_valid(RTCTime_t dt)
{
    if(dt.year >= 2000)
    {
        dt.year = dt.year - 2000;  //年份范围：0~100
    } 
    dt.month -= 1;  //写入 0 ~ 11
    /*******限制参数的范围：******/
    if(dt.sec >= 60)    return 1;
    if(dt.min >= 60)    return 1;
    if(dt.hour >= 24)   return 1;
    if(dt.week >= 7)    return 1;
    if(dt.year > 100)  return 1;
    if(dt.month >= 12)  return 1;
    if(dt.day > rx8111ce_month_days(dt.month, dt.year + 2000))    return 1;
    if(dt.day == 0)     return 1;
   /***********************/
   //简化版本    ：C语言的判断条件中：非0都为真 
    //    return ( (dt.sec >= 60) || (dt.min >= 60) || (dt.hour >= 24) 
    //        ||(dt.week >= 7) || (dt.year >= 100) || dt.month >= 12)
    //        ||(dt.day > rx8111ce_month_days(dt.month, dt.year)
    //        ||(dt.day == 0));   //
    return 0;
}


/**
 * @brief 设置RTC的时间
 * 
 * @param dt 传入的设置RTC时间的结构体
 * @return int  返回：是否成功：0
 */ 
int rx8111ce_set_time(RTCTime_t dt)
{
    //1、验证时间参数是否合法
    if(rx8111ce_is_time_valid(dt) != 0)  return -1;

    //2、读取 0x1F地址的 控制寄存器的数值
    unsigned char ctrl = read_byte(0x1F);
    //3、设置 0x1F控制寄存器的 STOP位（第1位） —— 值为'1'时停止时间更新(停止时间跟新)
    ctrl = ctrl | 0x01;   //只将第1位的 STOP寄存器的值 设置为‘1’
    write_byte(0x1F, ctrl);

    //4、设置RTC的年份时间
    dt.year = dt.year - 2000;  //输入的年份范围： 0~99
    // dt.month -= 1;      //月份不用减少1 —————————————— RTC的修改 
    //5、获取新的RTC的BCD时间值
    dt = get_bcd_time(dt);  //获取新的RTC的BCD时间值

    //6、时间配置寄存器部分的 0x10：秒寄存器开始设置多个位(秒的起始)
    write_bytes(0x10,&dt.sec, 7);  //从0x10：秒的开始写7个字节

    //6、将控制寄存器等待 STOP位 置为‘0’ —— 恢复RTC时间的跟新
    ctrl = ctrl & ~0x01;  //只改变第一位为 “0”  —— 恢复RTC的时间跟新
    write_byte(0x1F, ctrl);   

    return 0;
}


/**
 * @brief 获取当前的RTC时间值
 * 
 * @return RTCTime_t  返回：对应的十进制时间值
 */
RTCTime_t rx8111ce_get_time(void)
{
    RTCTime_t rtc_time = {0};
    //读取 RTC的时间值： 0x10 秒寄存器开始读“7字节”
    bsp_i2c1_read(0x10, (unsigned char*)&rtc_time, 7);
    read_bytes(0x10, &rtc_time.sec,7); //从 0x10 的秒寄存器开始读7字节的RTC时间数据
    //返回对应的十进制时间值
    return get_bin_time(rtc_time);
}


/**
 * @brief 设置RTC的唤醒时间（唤醒触发的周期） - 触发RTC的周期
 * 
 */
void rx8111ce_set_wkup(unsigned int wkup_period)
{
    /*******1、设置RTC的依赖寄存器 0x1D *******/
    unsigned char ext = read_byte(0x1D);
    // 将TE位清0 - 禁止唤醒RTC定时器的中断
    ext &= ~(1 << 4);  //bit4 的TE 清0
    //设置 TSEL位
    ext &= ~(0x03);  //bit0,bit1 的TSEL1,TSEL0 清0
    ext |= (0x02);   //bit1:bit0 = 1:0 _  一秒刷新
    write_byte(0x1D,ext);
    /*************2、清除0x1e的TF位******************************/
    unsigned char flag = read_byte(0x1E);
    //将bit4 的TF位 清0
    flag &= ~(1<<4);
    write_byte(0x1E,flag);

    /**************3、0x1F的将TIE设置为'1'，以INT引脚触发输出中断***************/
    unsigned char ctrl = read_byte(0x1F);
    //将 bit4 的TIE 置1
    ctrl |= (1<<4);
    write_byte(0x1F,ctrl);

    /********************4、向0x1A到0x1C写入要设置的RTC时间****************/
    unsigned char buf[] = {wkup_period & 0xFF,(wkup_period >> 8)& 0xFF,(wkup_period>>16)&0xFF};
   write_bytes(0x1A,buf,3); //写入3字节的数据

   //5、将 0x1D的 TE位 设置为‘1’ —— 启动唤醒RTC定时器
    ext |= (1<<4);  //bit4
    write_byte(0x1D,ext);
    
    //6、清除设置定时器的初始数据//0x2D TSTP 置0
    unsigned char timerctrl = read_byte(0x2D);
    timerctrl &= ~0x01;
    write_byte(0x2D,timerctrl);
}




//获取RTC的  “时间戳” —— 根据C库写的   
unsigned int get_timestamp(void)
{
    struct tm t;  //时间的结构体 

    RTCTime_t dt = rx8111ce_get_time();  //获取RTC的时间
    /*********设置结构体的成员值*****************/
    t.tm_year = dt.year - 1900;  
    t.tm_mon = dt.month - 1;
    t.tm_mday = dt.day;
    t.tm_hour = dt.hour;
    t.tm_min = dt.min;
    t.tm_sec = dt.sec;
    /*************************************/
    time_t timestamp = mktime(&t) - 8 * 60 * 60;  //这个是特有的计算公式

    return timestamp;  //返回获取的时间
}



/**
 * @brief Get the time from string object 获取 字符串的RTC时间  格式："2024.8.21,10:15:30" //注意间隔符号的处理
 * 
 * @param time   输入的 “字符串RTC时间”
 * @return RTCTime_t  返回： RTC的结构体 变量
 */
RTCTime_t get_time_from_string(const char* time)
{
    /**示例字符串时间："2024.8.21,10:15:30"**/

    //year
    unsigned short year = 0;  //年
    while(* time != '.')
    {
        year = year * 10 + (*time - '0');  //“字符串” 转 “数字” (算法)
        time++;  //指针的地址偏移
    }
    time++;   //指针的第一偏移一位 —— 移出'.'地址位
    //momth
    unsigned short month = 0;  //年
    while(* time != '.')
    {
        month = month * 10 + (*time - '0');  //“字符串” 转 “数字” (算法)
        time++;  //指针的地址偏移
    }
    time++;   //指针的第一偏移一位 —— 移出'.'地址位
    //day
    unsigned short days = 0;  //年
    while(* time != ',')
    {
        days = days * 10 + (*time - '0');  //“字符串” 转 “数字” (算法)
        time++;  //指针的地址偏移
    }
    time++;   //指针的第一偏移一位 —— 移出'.'地址位
    //hour
    unsigned short hour = 0;  //年
    while(* time != ':')
    {
        hour = hour * 10 + (*time - '0');  //“字符串” 转 “数字” (算法)
        time++;  //指针的地址偏移
    }
    time++;   //指针的第一偏移一位 —— 移出'.'地址位
    //min
    unsigned short min = 0;  //年
    while(* time != ':')
    {
        min = min * 10 + (*time - '0');  //“字符串” 转 “数字” (算法)
        time++;  //指针的地址偏移
    }
    time++;   //指针的第一偏移一位 —— 移出'.'地址位
    //sec
    unsigned short sec = 0;  //年
    while(* time != '\0')
    {
        sec = sec * 10 + (*time - '0');  //“字符串” 转 “数字” (算法)
        time++;  //指针的地址偏移
    }

    /*************给RTC的时间结构体重新赋值***********/
    RTCTime_t rtc_time = {
        .year = year,
        .month = month,
        .day = days,
        .hour = hour,
        .min = min,
        .sec = sec,
        .week = 1,
    };
    return rtc_time; //返回RTC的结构体 变量

}





