#ifndef DRV_rx8111CE_H
#define DRV_rx8111CE_H


//BCD码：一位十进制数 -》转换成4位2进制数



//外部RTC设备 (通过IIC通信，从机地址：0x64)
//设置的时间成员都是8位的 
//对应的时间寄存器： 0x10~0x16： 对应的时间寄存器成员




typedef struct {
    unsigned char sec;  //秒： 0x10
    unsigned char min;
    unsigned char hour;  /**<*/
    unsigned char week; //星期： 0x13
    unsigned char day;
    unsigned char month;
    unsigned short year; //年： 0x16
}RTCTime_t;   //RTC记录时间的成员


//外部RTC的初始化
int rx8111ce_init(void);
//验证RTC的时间参数是否正确
int rx8111ce_is_time_valid(RTCTime_t dt);
//设置RTC的时间
int rx8111ce_set_time(RTCTime_t dt);
//获取RTC的当前时间   ：是当前的时间
RTCTime_t rx8111ce_get_time(void);

//设置RTC的唤醒周期
void rx8111ce_set_wkup(unsigned int wkup_period);

//获取当前RTC的时间戳
unsigned int get_timestamp(void);

// 获取字符串的RTC时间值
RTCTime_t get_time_from_string(const char* time);
#endif /*DRV_rx81111CE_H*/

