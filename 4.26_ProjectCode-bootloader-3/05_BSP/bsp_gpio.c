//05、BSP
#include "bsp_gpio.h"



//HAL

#include "main.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_rcc.h"






/******************12V电源部分*****************************/
/**
 * @brief 12V电源的引脚初始化(参考MX的)  //PA8引脚
 * 
 */
void power_12v_gpio_init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};  //GPIO的初始化对象 

  __HAL_RCC_GPIOA_CLK_ENABLE();  //设置 “引脚组A” 的时钟

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,(GPIO_PinState)pEnable_12V ); // 默认开启

  /*************设置PA8引脚的配置结构体成员*************************/
  GPIO_InitStruct.Pin = GPIO_PIN_8;             //8号引脚
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   //推挽输出模式
  GPIO_InitStruct.Pull = GPIO_NOPULL;           //无上下 拉电阻
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;  //低速传输

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct); //根据GPIO配置结构体成员 —— 初始化PA8引脚
}


/**
 * @brief  控制12V电源模块的 状态
 * 
 * @param status   //12电源的状态
 */
void power_12v_ctrl(const power12V_status_t status)
{
    //根据传入的状态参数 —— 控制12V电源的状态
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8, (GPIO_PinState)status);

}


/**
 * @brief  开启12V电源模块
 * 
 */
void power_12V_enable(void)
{
    //直接调用HAL 库函数 —— 将控制引脚电平设置为 高电平
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8, (GPIO_PinState)pEnable_12V);
}


/**
 * @brief  关闭12V电源模块
 * 
 */
void power_12V_disable(void)
{
    //直接调用HAL 库函数 —— 将控制引脚电平设置为 低电平
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8, (GPIO_PinState)pDisable_12V);
}

/*************3V3D-M 电源部分(PC0)****************************************/

//初始化 
void power_3V3_gpio_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0}; //GPIO的初始化对象

    __HAL_RCC_GPIOC_CLK_ENABLE();  //使能 ”C组“引脚的时钟

    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,(GPIO_PinState)pEnable_3V3); //默认引脚开启
    /*************设置PC0引脚的配置结构体成员*************************/
    GPIO_InitStruct.Pin    = GPIO_PIN_0;
    GPIO_InitStruct.Mode   = GPIO_MODE_OUTPUT_PP;  //推挽输出模式
    GPIO_InitStruct.Pull   = GPIO_NOPULL;  
    GPIO_InitStruct.Speed  = GPIO_SPEED_FREQ_LOW;  //低速

    //HAL 库初始化  参数：C组引脚，GPIO设置结构体
    HAL_GPIO_Init(GPIOC,&GPIO_InitStruct);   
}

//开启
void power_3V3_enable(void)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,( GPIO_PinState)pEnable_3V3);
}

//关闭
void power_3V3_disable(void)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0, (GPIO_PinState)pDisable_3V3);
}

/******************4g状态灯（PC4）******************************/
//初始化
void led_4g_status_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0}; //GPIO的初始化对象
    __HAL_RCC_GPIOC_CLK_ENABLE();  //使能 ”C组“引脚的时钟

    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_4,(GPIO_PinState)pEnable_3V3); //默认引脚开启
    /*************设置PC4引脚的配置结构体成员*************************/
    GPIO_InitStruct.Pin    = GPIO_PIN_4;  
    GPIO_InitStruct.Mode   = GPIO_MODE_OUTPUT_PP; //推挽输出
    GPIO_InitStruct.Pull   = GPIO_NOPULL;
    GPIO_InitStruct.Speed  = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOC,&GPIO_InitStruct);
}

/**
 * @brief 设置4G状态灯的状态
 * 
 * @param status  设置的枚举状态
 */
void led_4g_set_status(const led_4g_status_t status)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_4, (GPIO_PinState)status);
}

/*********************RS485状态灯(PC5)*******************************/
//初始化
void led_485_status_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0}; //GPIO的初始化对象
    __HAL_RCC_GPIOC_CLK_ENABLE();   //使能 ”C组“引脚的时钟
    
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_5,(GPIO_PinState)pEnable_3V3);
    /*************设置PC5引脚的配置结构体成员*************************/
    GPIO_InitStruct.Pin   = GPIO_PIN_5;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;  //推挽输出
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOC,&GPIO_InitStruct);
}

//设置状态
void led_485_set_status(const led_485_status_t status)
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_5, (GPIO_PinState)status);
} 

/***********************外部看门狗部分********************/
//用 volatile 关键字：不用被编译器优化，每次更改都要重新读取
static volatile  feed_status_t feed_flag = no_need_feed_dog;   //是否需要喂狗的标志位

//初始化： wake   (PB1 引脚)
void watchdog_wake_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    /*************设置PB1引脚的配置结构体成员************************/
    GPIO_InitStruct.Pin   = GPIO_PIN_1;
    GPIO_InitStruct.Mode  = GPIO_MODE_IT_FALLING; //外部中断 —— 下降沿触发
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOB,&GPIO_InitStruct);

    //设置外部中断
    HAL_NVIC_SetPriority(EXTI1_IRQn,0,0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
}

//引脚号为 1的 外部中断处理函数  —— 接收到下降沿中断(2h)
void EXTI1_IRQHandler(void)
{
    //获取“1号引脚”的外部中断 —— 外部看门狗的"喂狗"超时时间:2H
    if(__HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_1) != 0x00u)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_1);
        //2h 没有喂过狗
        feed_flag = need_feed_dog;  //标志位改为需要喂狗  
    }
}


//初始化： done  (PB8 引脚)
void watchdog_done_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
	
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
    /*************设置PB8引脚的配置结构体成员*************************/
    GPIO_InitStruct.Pin   = GPIO_PIN_8;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;  //推挽输出
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; 

    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    //初始化完成后将“喂狗”标志位 - 变为需要 (初始化完成自动喂狗一次)
    feed_flag = need_feed_dog;  //需要喂狗
    //执行"喂狗"操作
    watchdog_feed();
}


//喂狗函数 —— PB8 引脚输出一个 持续 20ms的高电平
//不能放在 中断中，因为 HAL_Delay()  内部的时基定时器优先级最低
void watchdog_feed(void)
{
    if(feed_flag == need_feed_dog)
    {
        //1、将喂狗标志位 改回不需要喂狗
        feed_flag = no_need_feed_dog;  //喂过狗后将标志位 改为"不需要喂狗"

        //2、给PB8 (DONE) 引脚输出一个 20ms左右的高电平
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);  //高电平
        HAL_Delay(20); //持续 20ms
        // vTaskDelay(pdMS_TO_TICKS(20));
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_8, GPIO_PIN_RESET); //低电平
    }
}


/*****************************低功耗的唤醒引脚 (PA0)*******************/

//低功耗的唤醒引脚初始化 （PA0） —— 外部中断模式(上升沿触发 —— 外部中断)
void wakeup_pin_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();   //开启“A组”的时钟

    /**********GPIO的结构体成员初始化*************/
    GPIO_InitStruct.Pin    = GPIO_PIN_0;     //0号引脚
    GPIO_InitStruct.Mode   = GPIO_MODE_IT_RISING;  //外部中断模式 (上升沿触发)
    GPIO_InitStruct.Pull   = GPIO_NOPULL;
    GPIO_InitStruct.Speed  = GPIO_SPEED_FREQ_LOW;  
    /********************************************/
    HAL_GPIO_Init(GPIOA,&GPIO_InitStruct);

    /*****************设置外部中断*************/
    HAL_NVIC_SetPriority(EXTI0_IRQn,0,0);   //设置外部中断的优先级：抢占优先级:0,子优先级:0
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);   //使能0号引脚的 外部中断
}


static volatile RTC_wakeup_status_t rtc_wkup_status = no_need_rtc_wakeup;  //RTC是否需要唤醒的标志位


//是否需要唤醒RTC
unsigned char is_rtc_wkup(void)
{
    unsigned char tmp = rtc_wkup_status;   //先保留当前的标志位
    if(rtc_wkup_status) //不为0 - 非0就为真
    {
        rtc_wkup_status = no_need_rtc_wakeup; //触发依次 RTC的唤醒后 —— 清除RTC的唤醒标志位
    }
    return tmp; //返回起始记录的
}



//PA0  ———— 外部唤醒引脚的 “外部中断” 处理函数
void EXTI0_IRQHandler(void)
{
    //获取“0号引脚”的外部中断 —— 外部看门狗的"喂狗"超时时间:2H
    if(__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_0) != 0x00u)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0); //关闭0号组的引脚的 时钟源

        //低功耗模式 唤醒后的动作—— 将RTC唤醒引脚标志位 改为 需要唤醒
        rtc_wkup_status = need_rtc_wakeup;
    }
}

/******************RS485（PD10）******************/
// CIN 引脚 (PD10)
//高电平 -》 输入模式
//低电平 -》 输出模式

void rs485_con_gpio_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();   //使能 “D组”引脚的时钟

    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_10, (GPIO_PinState)rs485_RX_mode); //初始为输出模式
    /**********GPIO的结构体成员初始化*************/
    GPIO_InitStruct.Pin    = GPIO_PIN_10;     //10号引脚
    GPIO_InitStruct.Mode   = GPIO_MODE_OUTPUT_PP;    //推挽输出  —— 不是输入模式！！
    GPIO_InitStruct.Pull   = GPIO_NOPULL;
    GPIO_InitStruct.Speed  = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOD,&GPIO_InitStruct);
}

/**  //PD10  引脚
 * @brief 设置 RS485 引脚的模式  //rs485_TX_mode(输入:低电平)  rs485_RX_mode(输出:高电平)
 * 
 * @param mode 
 */
void rs485_con_set_mode( RS485_mode_t mode)
{
    //根据 传入的枚举值 
    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_10, (GPIO_PinState)mode);
}


/************通信模式选择引脚(PA11)*******************/
//初始化 - 输入模式
void communication_setmode_gpio_init()
{
    GPIO_InitTypeDef GPIO_InitStruct;  //GPIO结构体对象
    
    __HAL_RCC_GPIOA_CLK_ENABLE();  //开启引脚组A 的时钟
    
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;  //输入模式
    GPIO_InitStruct.Pull = GPIO_NOPULL;   //无上下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;  //低速
    GPIO_InitStruct.Pin = GPIO_PIN_11;   //11号引脚
    
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}


//获取 通信模式控制引脚的电平状态
unsigned char communication_mode_get()
{
   return  HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_11);
}

/************4G模块的 复位(PC1)和 恢复出厂化 (PC2)************************/
//初始化 —— 输出模式
void net_reset_reload_gpio_init()
{
    GPIO_InitTypeDef GPIO_InitStruct;
    __HAL_RCC_GPIOC_CLK_ENABLE();

    //初始设置为 高电平 —— "低电平" 持续一段时间 会触发 复位和恢复出厂化
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_1 | GPIO_PIN_2, GPIO_PIN_SET);  //高电平
    
    GPIO_InitStruct.Pin   = GPIO_PIN_1 | GPIO_PIN_2;  //1，2号引脚
    GPIO_InitStruct.Pull  = GPIO_NOPULL;  //无上下拉 
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;   //推挽输出

    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

//触发“复位”引脚 PC1    // reset 引脚 拉低0.5S后再拉高
void net_reset()
{
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_1, GPIO_PIN_RESET);  //低电平
    HAL_Delay(500);   //拉低持续 0.5 S
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_1, GPIO_PIN_SET);
}


//触发 “恢复出厂化”引脚  PC2  //reload 引脚 拉低 3~15S后再拉高
void net_reload()
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);  //低电平
    HAL_Delay(6000);   //拉低持续 6S
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2,GPIO_PIN_SET);
}

/********************VM501 的16通道引脚**************************/
//PD11
//PF1,PF2,PF3,PF4,PF5,PF12,PF13,PF14,PF15  
//PG0,PG1,PG2,PG3,PG4,PG5 

/***************16通道的引脚号和端口号数组************************/
static unsigned short vm501_channel_pin[16] = {GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3, GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_14, GPIO_PIN_13, GPIO_PIN_12,
                                                   GPIO_PIN_5, GPIO_PIN_4, GPIO_PIN_3, GPIO_PIN_2, GPIO_PIN_11, GPIO_PIN_1, GPIO_PIN_0, GPIO_PIN_15};
static GPIO_TypeDef* vm501_channel_port[16] = {GPIOF, GPIOF, GPIOF, GPIOF, GPIOF, GPIOF, GPIOF, GPIOF,
                                                   GPIOG, GPIOG, GPIOG, GPIOG, GPIOD, GPIOG, GPIOG, GPIOF};
/************************************************************/
//初始化
void vm501_channel_gpio_init()
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();   //D组
    __HAL_RCC_GPIOF_CLK_ENABLE();   //F组
    __HAL_RCC_GPIOG_CLK_ENABLE();   //G组

    //PD11
    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_11,GPIO_PIN_RESET);
    //PF1,PF2,PF3,PF4,PF5,PF12,PF13,PF14,PF15  
    HAL_GPIO_WritePin(GPIOF,GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
        |GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15,GPIO_PIN_RESET);
    //PG0,PG1,PG2,PG3,PG4,PG5 
    HAL_GPIO_WritePin(GPIOG,GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2
        |GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5,GPIO_PIN_RESET);

    /**********GPIO的结构体成员初始化*************/
    GPIO_InitStruct.Mode   = GPIO_MODE_OUTPUT_PP;  //推挽输出
    GPIO_InitStruct.Pull   = GPIO_NOPULL;
    GPIO_InitStruct.Speed  = GPIO_SPEED_FREQ_HIGH;  //高速传输
    
    /*************引脚号分开初始化************/
    //11号引脚
    GPIO_InitStruct.Pin = GPIO_PIN_11;
    HAL_GPIO_Init(GPIOD,&GPIO_InitStruct);
    //1，2，3，4，5，12，13，14，15号引脚
    GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
        |GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
    HAL_GPIO_Init(GPIOF,&GPIO_InitStruct);
    //0，1，2，3，4，5号引脚
    GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2
        |GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
    HAL_GPIO_Init(GPIOG,&GPIO_InitStruct);    
}


//开启对应的通道   //通道范围：1~16
void vm501_channel_enable(const unsigned char channel)
{
    //对应的通道引脚设置为“高电平”
    HAL_GPIO_WritePin(vm501_channel_port[channel - 1],vm501_channel_pin[channel - 1], GPIO_PIN_SET);
}


//关闭 对应的通道
void vm501_channel_disable(const unsigned char channel)
{
    //对应的通道引脚设置为“低电平”
    HAL_GPIO_WritePin(vm501_channel_port[channel - 1],vm501_channel_pin[channel - 1],GPIO_PIN_RESET);
}


/*********************SD卡的部分*****************************/

/**
 * @brief  SD卡的初始化 - 输入模式
 * 
 */
void sd_detect_gpio_init()
{
    GPIO_InitTypeDef GPIO_InitStruct;

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;     //输入模式
    
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}


/**
 * @brief Get the sd detect io status object 获取SD卡的电平
 * 
 * @return unsigned char 
 */
unsigned char get_sd_detect_io_status()
{
    //直接返回 PB5引脚的电平
    return HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_5);
}
