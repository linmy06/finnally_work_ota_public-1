
//3、Middleware
#include "ff.h"

//4、Modules
#include "drv_rx8111ce.h"

//5、BSP
#include "bsp_sd.h"   //SD的封装
#include "bsp_gpio.h"

//HAL
#include"main.h"


/****************************************/
static SD_HandleTypeDef hsd;   //SD的句柄对象

/********************************************/


//获取SD卡的时间
DWORD get_fattime (void)
{
    RTCTime_t dt = rx8111ce_get_time();  //获取RTC的时间

    //返回获取到的时间 —— 要强制转换
    return ( (DWORD)((dt.year - 1980)<<25) |
             (DWORD)(dt.month << 21) |
             (DWORD)(dt.day << 16) |
             (DWORD)(dt.hour << 11) |
             (DWORD)(dt.min << 5) |
             (DWORD)(dt.sec>>1));
}


//SD卡的初始化 
// 0-init ok    //成功
// 1-init error //错误
int bsp_sd_init(void)
{
    sd_detect_gpio_init();  //“SD卡” 的初始化
    if(get_sd_detect_io_status() == 1) //检查是否有 “SD卡”  。电平为1-在
    {
        return 1;
    }
    
    /*****************给SD卡的结构体成员赋值********************/
    hsd.Instance = SDIO;  //SDIO对象

    hsd.Init.ClockEdge = SDIO_CLOCK_EDGE_RISING;
    hsd.Init.ClockBypass = SDIO_CLOCK_BYPASS_DISABLE;
    hsd.Init.ClockPowerSave = SDIO_CLOCK_POWER_SAVE_DISABLE;
    hsd.Init.BusWide = SDIO_BUS_WIDE_1B;   //1个BIT的宽度
    hsd.Init.HardwareFlowControl = SDIO_HARDWARE_FLOW_CONTROL_DISABLE;
    hsd.Init.ClockDiv = 18;
    /**********************************************************/
    if(HAL_SD_Init(&hsd) != HAL_OK)        //初始化
    {
        return 1;
    }
    //设置为 4字宽  —— 设置 SD的通信位宽4位 （4位字宽）
    if (HAL_SD_ConfigWideBusOperation(&hsd, SDIO_BUS_WIDE_4B) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  读取SD卡块的数据
  * @param  pData: 存储读取数据的数组
  * @param  ReadAddr: 块地址
  * @param  NumOfBlocks: 读取的块数量
  * @param  Timeout: 超时等待时间
  * @retval SD status     
  */
unsigned char bsp_sd_readblocks(unsigned int *pData, unsigned int ReadAddr, unsigned int NumOfBlocks, unsigned int Timeout)
{
    //读取 SD的块的数据  —— 读取SD块的数据
    if (HAL_SD_ReadBlocks(&hsd, (uint8_t *)pData, ReadAddr, NumOfBlocks, Timeout) != HAL_OK)
    {
        return 1;
    }

    return 0;
}

/**
  * @brief  Writes block(s) to a specified address in an SD card, in polling mode.
  * @param  pData: c存储写SD卡数据的数组
  * @param  WriteAddr: 写的块地址
  * @param  NumOfBlocks: 写的块数量
  * @param  Timeout: Timeout for write operation
  * @retval SD status
  */
unsigned char bsp_sd_writeblocks(unsigned int *pData, unsigned int WriteAddr, unsigned int NumOfBlocks, unsigned int Timeout)
{
    //SD卡  写数据   —— 写SD块的数据
    if (HAL_SD_WriteBlocks(&hsd, (uint8_t *)pData, WriteAddr, NumOfBlocks, Timeout) != HAL_OK)
    {
        return 1;
    }

    return 0;
}

/**
  * @brief  Erases the specified memory area of the given SD card.
  * @param  StartAddr: Start byte address
  * @param  EndAddr: End byte address
  * @retval SD status
  */
unsigned char bsp_sd_erase(unsigned int StartAddr, unsigned int EndAddr)
{
    //擦除 SD卡的数据   //擦除   SD块的数据
    if (HAL_SD_Erase(&hsd, StartAddr, EndAddr) != HAL_OK)
    {
        return 1;
    }

    return 0;
}

/**
  * @brief    //获取SD卡的状态 //空闲返回 0 
  * @param  None
  * @retval Data transfer state.
  *          This value can be one of the following values:
  *            @arg  SD_TRANSFER_OK: No data transfer is acting
  *            @arg  SD_TRANSFER_BUSY: Data transfer is acting
  */
unsigned char bsp_sd_get_card_state(void)
{
    //SD开是否 空闲 ：通过三元运算符： 获取到SD卡的状态为“空闲” ——》返回0
  return ((HAL_SD_GetCardState(&hsd) == HAL_SD_CARD_TRANSFER ) ? 0 : 1);
}

/**
  * @brief  Get SD information about specific SD card.  //获取SD卡的基本信息  //容量，总大小，块大小
  * @param  CardInfo: Pointer to HAL_SD_CardInfoTypedef structure
  * @retval None
  */
void bsp_sd_get_card_info(HAL_SD_CardInfoTypeDef *CardInfo)
{
    /* Get SD card Information */
    HAL_SD_GetCardInfo(&hsd, CardInfo);
}

/**
 * @brief  Detects if SD card is correctly plugged in the memory slot or not.
 * @param  None
 * @retval Returns if SD is detected or not
 */
unsigned char bsp_sd_isDetected(void)
{
    if (get_sd_detect_io_status() == 0x0)  //电平为0 —— SD卡不在
    {
        return 1;
    }

    return 0;
}

void HAL_SD_MspInit(SD_HandleTypeDef* sdHandle)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    if(sdHandle->Instance==SDIO)
    {
        /* SDIO clock enable */
        __HAL_RCC_SDIO_CLK_ENABLE();

        __HAL_RCC_GPIOC_CLK_ENABLE();
        __HAL_RCC_GPIOD_CLK_ENABLE();
        /**SDIO GPIO Configuration
        PC8     ------> SDIO_D0
        PC9     ------> SDIO_D1
        PC10     ------> SDIO_D2
        PC11     ------> SDIO_D3
        PC12     ------> SDIO_CK
        PD2     ------> SDIO_CMD
        */
        GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11
                              |GPIO_PIN_12;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_2;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
    }
}

void HAL_SD_MspDeInit(SD_HandleTypeDef* sdHandle)
{
    if(sdHandle->Instance==SDIO)
    {
        /* Peripheral clock disable */
        __HAL_RCC_SDIO_CLK_DISABLE();

        /**SDIO GPIO Configuration
        PC8     ------> SDIO_D0
        PC9     ------> SDIO_D1
        PC10     ------> SDIO_D2
        PC11     ------> SDIO_D3
        PC12     ------> SDIO_CK
        PD2     ------> SDIO_CMD
        */
        HAL_GPIO_DeInit(GPIOC, GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11
                              |GPIO_PIN_12);

        HAL_GPIO_DeInit(GPIOD, GPIO_PIN_2);
    }
}

