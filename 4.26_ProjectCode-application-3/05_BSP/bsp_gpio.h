#ifndef BSP_GPIO_H
#define BSP_GPIO_H

//12电压开关状态枚举  —— 实际通过 模块控制引脚电平控制(6号引脚CTRL)
typedef  enum {
    pEnable_12V  = 1,   //开启
    pDisable_12V = 0,   //关闭
}power12V_status_t;   //12V电源的状态枚举 

//3V3电压开关状态枚举
typedef enum {
    pEnable_3V3  = 1,   //开启
    pDisable_3V3 = 0,   //关闭
}power3V3_status_t;

//4G通信状态灯状态枚举
typedef  enum{
    led_4g_on  = 0,    
    led_4g_off = 1,   
}led_4g_status_t;

//RS485状态灯
typedef enum {
    led_485_on  = 0,
    led_485_off = 1,
}led_485_status_t;

//是否需要“喂狗” 的枚举
typedef  enum{
    need_feed_dog = 1,   //需要喂狗
    no_need_feed_dog = 0,   //不需要喂狗
}feed_status_t;

//RS485  CON 引脚控制模式
typedef enum{
    rs485_TX_mode = 0,  //输出/ "发送"模式
    rs485_RX_mode = 1,  //输入/ "接收" 模式
}RS485_mode_t;   

//PA11 通信的模式 : 0:4G 模式 ，1：RS485
typedef enum {
    NET_model    = 0,    //4G网络模式
    RS485_model  = 1,  //RS485模式
}Communication_Model_t;      


typedef enum {
    need_rtc_wakeup = 1,
    no_need_rtc_wakeup = 0,
}RTC_wakeup_status_t;


/***************12V电压输出(PA8)**********************/
//初始化 12V引脚的配置
void power_12v_gpio_init(void);
//控制 12V电源的状态
void power_12v_ctrl(const power12V_status_t status);
//开启12V电源
void power_12V_enable(void);
//关闭12V电源
void power_12V_disable(void);

/**************3V3电压输出(PC0)*******************/
//初始化
void power_3V3_gpio_init(void);
//开启
void power_3V3_enable(void);
//关闭
void power_3V3_disable(void);

/***********4G通信状态灯(PC4)*************/
//初始化
void led_4g_status_init(void);
//设置状态   //const关键字：只读关键自
void led_4g_set_status(const led_4g_status_t status);

/*************RS485通信状态灯(PC5)************************/
//初始化
void led_485_status_init(void);
//设置状态
void led_485_set_status(const led_485_status_t status);

/***********外部看门狗(PB1-wake,PB8-feed(喂狗引脚))*********************/
//PB1：下降沿处触发 (外部中断)-需要一定时间内喂狗
//PB8: 喂狗引脚 （一个上升沿和下降沿触发一个"喂狗"）

//初始化 ： wake引脚
void watchdog_wake_init(void);
//初始化： feed（喂狗）引脚
void watchdog_done_init(void);
//"喂狗"函数   —— 给1个20ms左右的高电平
void watchdog_feed(void);

/*********低功耗的唤醒引脚 (PA0)***********************/
//PA0：上升沿处触发 (外部中断)
//初始化 wakeup 引脚    
void wakeup_pin_init(void);
//是否需要唤醒RTC
unsigned char is_rtc_wkup(void);

/*********RS485模式控制引脚(PD10)************/
//PD10 控制引脚的初始化 (输出模式)
void rs485_con_gpio_init(void);

//设置 RS485的工作模式
void rs485_con_set_mode( RS485_mode_t mode);

/**********通信模式选择开关(PA11)******************/
//通信选择开关的初始化  - 输入模式
void communication_setmode_gpio_init(void);
//获取 通信选择引脚的电平 —— 判断当前的模式 
unsigned char communication_mode_get(void);  //直接int 不行

/********4G模块的 复位(PC1) 和 恢复出厂化引脚(PC2)***************/
//复位，恢复出场化引脚的初始化  —— 推挽输出
void net_reset_reload_gpio_init(void);
//复位  //PC1   // reset 引脚 拉低0.5S后再拉高
void net_reset(void);
//恢复出厂化 //PC2    //reload 引脚 拉低 3~15S后再拉高
void net_reload(void);


/*************VM501的16通道引脚——某一时刻只能连1个通道(“高电平”接通)****************************/
//PD11
//PF1,PF2,PF3,PF4,PF5,PF12,PF13,PF14,PF15  
//PG0,PG1,PG2,PG3,PG4,PG5 

//初始化16通道的引脚
void vm501_channel_gpio_init(void);
//开启16通道的其中一个引脚
void vm501_channel_enable(const unsigned char channel);
//关闭16通道引脚
void vm501_channel_disable(const unsigned char channel);

/****************SD卡*********************/
//初始化SD卡的部分
void sd_detect_gpio_init(void);
//获取SD卡的电平状态 （PB5）  相关的电平 //1:SD卡在 ，0：SD卡不在
unsigned char get_sd_detect_io_status(void);


#endif  /*BSP_GPIO_H*/

