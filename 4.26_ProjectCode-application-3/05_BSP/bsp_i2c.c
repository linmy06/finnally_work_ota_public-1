//5、BSP
#include "bsp_i2c.h"

//HAL
#include "main.h"


/**********变量或函数的声明***************/
static I2C_HandleTypeDef hi2c1;  //I2C1 的句柄 (I2C1) 外部看门狗   
static I2C_HandleTypeDef hi2c2;  //I2C2 的句柄 (I2C2) VM501 振弦模组

// 用 volatile 修饰，避免编译器优化掉,每次都重新获取值
static volatile I2C2_txcplt_status_t is_I2C2_TXcplt = I2C2_TX_NO_REQUEST;  //一开始需求标志位为 "不需要"
static volatile I2C2_rxcplt_status_t is_I2C2_RXcplt = I2C2_RX_NO_REQUEST;  

/***************************************/

//I2C1的初始化  —— 参考MX生成的代码改的
int bsp_i2c1_init(void)
{
    /***********给I2C1的句柄成员赋值************/
    hi2c1.Instance = I2C1;    //使用 I2C1
    hi2c1.Init.ClockSpeed = 100000;  //通信速率
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;  //空读周期
    hi2c1.Init.OwnAddress1 = 0;   //MCU 作为 “I2C”从机时的设备地址
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT; //地址格式：7位地址
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE; //双地址模式 “未使能”
    hi2c1.Init.OwnAddress2 = 0;   //MCU 作为 “I2C从机” 的时候 第二个设备地址
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;  //开启从机才有这个功能
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;  //钳制模式 “未开始”
    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
    {
        return -1;   //失败
    }
    return 0;
}


/**
 * @brief   I2C1 主机发送I2C数据(轮询)
 * 
 * @param DevAddress  I2C 从机设备的地址
 * @param pData       发送的数据的首地址 (数组)
 * @param length      发送的I2C数据长度
 * @return int        返回： I2C发送的数据长度
 */
int bsp_i2c1_write(const unsigned char address,const unsigned char* data,const unsigned short length)
{
    //调用HAL库的I2C阻塞发送函数 :参数：IIC的句柄，发送到的从机地址，发送数据的数组，发送数据的长度，轮询的超时等待时间
    HAL_StatusTypeDef ret = HAL_I2C_Master_Transmit(&hi2c1,address,(unsigned char*)data,length,HAL_MAX_DELAY); //HAL_MAX_DELAY:死等
    if(ret != HAL_OK)
        return -1;

    return length;   //返回：发送的I2C数据长度
}


/**
 * @brief    I2C1 主机接收I2C的数据(轮询)
 * 
 * @param DevAddress  从机地址
 * @param pData       存储接收数据的地址 (数组)
 * @param length      接收的数据长度
 * @return int 
 */
int bsp_i2c1_read(const unsigned char address, unsigned char *data, const unsigned short length)
{
    //调用HAL库的 轮询接收 I2C1的从机数据 //参数：I2C的句柄，接收数据的从机地址，接收的数据长度，轮询等待时间
    HAL_StatusTypeDef ret = HAL_I2C_Master_Receive(&hi2c1,address, data,length,HAL_MAX_DELAY);
    if(ret != HAL_OK)
        return -1;  //返回失败

    return length;   //返回IIC主机收到的数据长度
}


/*******************I2C2（VM501 - 振弦模组）****************************/
int bsp_i2c2_init()
{
    hi2c2.Instance = I2C2;    //使用 I2C1
    hi2c2.Init.ClockSpeed = 100000;  //通信速率
    hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;  //空读周期
    hi2c2.Init.OwnAddress1 = 0;   //MCU 作为 “I2C”从机时的设备地址
    hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT; //地址格式：7位地址
    hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE; //双地址模式 “未使能”
    hi2c2.Init.OwnAddress2 = 0;   //MCU 作为 “I2C从机” 的时候 第二个设备地址
    hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;  //开启从机才有这个功能
    hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;  //钳制模式 “未开始”
    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
    {
        return -1;   //失败
    }
    return 0;
}


/**
 * @brief   //I2C2的发送 —— 内部调用I2C的中断发送
 * 
 * @param address  从机地址
 * @param data    发送的数据
 * @param length   要发送数据的长度
 * @return int    成功发送的数据长度
 */
int bsp_i2c2_write(const unsigned char address,const unsigned char* data,const unsigned short length)
{
  //I2C2 主机的 中断发送
  HAL_StatusTypeDef ret =  HAL_I2C_Master_Transmit_IT(&hi2c2,address,(unsigned char*)data,length);  //const 参数不能直接传入
  if(ret != HAL_OK)
    return -1;
  while(is_I2C2_TXcplt != I2C2_TX_NO_REQUEST);  //死等：直到I2C2 触发了一次发送中断 退出
  //发送完成一次后 —— 重新设置标志位(不需要)
  is_I2C2_TXcplt = I2C2_TX_NO_REQUEST; 

  return length;
}


/**
 * @brief   I2C2 主机接收I2C的数据(中断)
 * 
 * @param address  从机地址
 * @param data    存储接收数据的地址 (数组)
 * @param length   接收的数据长度
 * @return int    成功接收的数据长度
 */
int bsp_i2c2_read(const unsigned char address, unsigned char *data, const unsigned short length)
{
  //I2C2 主机的 中断接收
  HAL_StatusTypeDef ret = HAL_I2C_Master_Receive_IT(&hi2c2,address,data,length);
  if(ret != HAL_OK)
    return -1;
  while(is_I2C2_RXcplt != I2C2_RX_REQUEST);   //死等：直到I2C2 触发了一次发送中断 退出
  //接收完成一次后 —— 重新设置标志位(不需要)
  is_I2C2_RXcplt = I2C2_RX_NO_REQUEST;

  return length;

}



//使能I2C2 的中断
void I2C2_EV_IRQHandler(void)
{
    HAL_I2C_EV_IRQHandler(&hi2c2);  //使能I2C2的 中断
}


// HAL 库的 I2C的 发送完成回调函数
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  //I2C2 触发 I2C2发送完成回调
  if(hi2c->Instance == I2C2)
  {
    //改标志位
    is_I2C2_TXcplt = I2C2_TX_REQUEST;   //需要I2C2   发送
  }
}

//HAL库的 I2C 的接收完成回调函数
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  //I2C2 触发 I2C2接收完成回调
  if(hi2c->Instance == I2C2)
  {
    //改标志位
    is_I2C2_RXcplt = I2C2_RX_REQUEST;   //需要I2C2   接收
  }
}



/*****************************MX生成的****************************/
void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(i2cHandle->Instance==I2C1)
  {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL     
    PB7     ------> I2C1_SDA
    */
    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* I2C1 clock enable */
    __HAL_RCC_I2C1_CLK_ENABLE();     //使能I2C1的时钟源
  }

  else if(i2cHandle->Instance==I2C2) //I2C2的
  {
        __HAL_RCC_GPIOB_CLK_ENABLE();
        /**I2C2 GPIO Configuration
        PB10     ------> I2C2_SCL
        PB11     ------> I2C2_SDA
        */
        GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        /* I2C1 clock enable */
        __HAL_RCC_I2C2_CLK_ENABLE();
        
        HAL_NVIC_SetPriority(I2C2_EV_IRQn, 3, 0);
        HAL_NVIC_EnableIRQ(I2C2_EV_IRQn);
  }
}


void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{

  if(i2cHandle->Instance==I2C1)
  {
    /* Peripheral clock disable */
    __HAL_RCC_I2C1_CLK_DISABLE();   //关闭I2C1的时钟源

    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL
    PB7     ------> I2C1_SDA
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_6);   

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7);
  }
  else if(i2cHandle->Instance==I2C1)
  {
        /* Peripheral clock disable */
        __HAL_RCC_I2C2_CLK_DISABLE();

        /**I2C2 GPIO Configuration
        PB10     ------> I2C2_SCL
        PB11     ------> I2C2_SDA
        */
        HAL_GPIO_DeInit(GPIOB, GPIO_PIN_10);

        HAL_GPIO_DeInit(GPIOB, GPIO_PIN_11);
  }
}
/*****************************************************************/



