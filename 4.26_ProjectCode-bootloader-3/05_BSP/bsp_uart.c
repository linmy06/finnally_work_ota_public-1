//5、BSP
#include "bsp_uart.h"

//3、
#include "RingBuffer.h"  //环形缓冲区


//HAL
#include "main.h"


//C
#include <stdio.h>  //C语言： printf的头文件
#include <stdlib.h>   

static UART_HandleTypeDef huart1;  //串口1句柄
static UART_HandleTypeDef huart2;  //串口2的句柄
static UART_HandleTypeDef huart3;  //串口3的句柄
/*************变量的声明***********/
static volatile unsigned char gRxData2 = 0; //接收的数据缓存(环形缓冲区) (串口2的)
static RingBuffer *pBuffer2 = NULL;         //缓冲区对象 


static volatile unsigned char gRxData3 = 0;  //接收的数据缓存(环形缓冲区) (串口3的)
static RingBuffer *pBuffer3 = NULL;    //缓冲区对象 


/********************************函数定义******************************/
//RS232 串口  - com12
int bsp_usart1_init(void)
{
    huart1.Instance = USART1;   //串口1
    huart1.Init.BaudRate = 115200; //波特率  115200
    huart1.Init.WordLength = UART_WORDLENGTH_8B;  //8位
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)  //这个串口号不能错了！！！
    {
        return -1;
    }
    return 0;
}

/***************串口1的重定项***********************/
struct __FILE{     //这个结构体名字不能是其他的
    int handle;
};

FILE __stdout;   //标准输出  

//重定向的fputc 函数
//参数：发送字符，指针
int fputc(int ch,FILE *f)
{
    (void) f;    //无执行
    //通过串口1 发送调试的打印信息   //ch为发送的字符
    if(HAL_UART_Transmit(&huart1,(unsigned char*)&ch,1,HAL_MAX_DELAY) == HAL_OK)
    {
        return 0;
    }
    return ch;
}




/*************串口2*******************************/
int bsp_usart2_init()
{
    huart2.Instance = USART2;   //串口2
    huart2.Init.BaudRate = 115200; //波特率 115200
    huart2.Init.WordLength = UART_WORDLENGTH_8B;  //8位
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        return -1;
    }

    //创建环形缓冲区
    pBuffer2 = RingBufferNew(512); //512的大小
    if(pBuffer2 == NULL)
    {
        return -1;
    }

    //开启串口3的接收中断  —— 接收的数据写入“环形缓冲区”    —— 看接收完成回调函数
    //接收中断的失败场景：接受的数据为空，接收字节为0
    if(HAL_UART_Receive_IT(&huart2,(unsigned char*)&gRxData2,1) != HAL_OK)
    {
        return -1;
    }

    return 0;  //成功
}

//串口2的“发送”函数 :轮询发送
int bsp_usart2_write(const unsigned char *pdata, const unsigned short length)
{
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&huart2,pdata,length, HAL_MAX_DELAY);
    if(ret != HAL_OK)
    {
        return -1;
    }
    return length;
}


/**
 * @brief   串口2的接收函数 —— 直接在 环形缓冲区2 内读取 ：中断接收
 * 
 * @param pdata  存储读取数据的数组
 * @param length  读取的数据长度
 * @return int 
 */
int bsp_usart2_read(unsigned char *pdata, const unsigned int length)
{
    if(pBuffer2 == NULL)
        return -1;
    //将读取的数据写入缓冲区
    return pBuffer2->Read(pBuffer2,pdata,length);
}

/**
 * @brief 串口2清除环形缓冲区2的数据
 * 
 */
void bsp_usart2_clear(void)
{
    if(pBuffer2 == NULL)
        return;       //若有环形缓冲区2的对象—— 清除缓存的数据
    pBuffer2->Clear(pBuffer2);  //清除缓冲区2中的数据
}

      


void USART2_IRQHandler(void)
{ 
    HAL_UART_IRQHandler(&huart2);  //中断声明
}

/****************串口3***********************/

//RS485 串口 —— com4（接设备的）
int bsp_usart3_init(void)
{
    huart3.Instance = USART3;   //串口3
    huart3.Init.BaudRate = 9600; //波特率 9600
    huart3.Init.WordLength = UART_WORDLENGTH_8B;  
    huart3.Init.StopBits = UART_STOPBITS_1;
    huart3.Init.Parity = UART_PARITY_NONE;
    huart3.Init.Mode = UART_MODE_TX_RX;
    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart3) != HAL_OK)
    {
        return -1;
    }

    //创建环形缓冲区
    pBuffer3 = RingBufferNew(512); //512的大小
    if(pBuffer3 == NULL)
    {
        return -1;
    }

    //开启串口3的接收中断  —— 接收的数据写入“环形缓冲区”    —— 看接收完成回调函数
    if(HAL_UART_Receive_IT(&huart3,(unsigned char*)&gRxData3,1) != HAL_OK)
    {
        return -1;
    }

    return 0;  //成功
}


/**
 * @brief 串口的发送函数 
 * 
 * @param pdata  要发送的串口数据
 * @param length  发送的数据长度
 * @return int 
 */
int bsp_usart3_write(const unsigned char*pdata,const unsigned short length)
{
    //轮询阻塞串口3发送
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&huart3,pdata,length, HAL_MAX_DELAY);
    if(ret != HAL_OK)
    {
        return -1;
    }
    return length;
}

/**
 * @brief   串口3读取接收的数据(从环形缓冲区内读)
 * 
 * @param pdata  接收数组
 * @param length  接收的数据长度
 * @return int   读取的长度
 */
int bsp_usart3_read( unsigned char* pdata,const unsigned int length)
{
    if(pBuffer3 == NULL)
        return -1;
    //返回环形缓冲区内读取的数据长度
    return pBuffer3->Read(pBuffer3,pdata,length);        
}




/********************中断处理部分**************************/

void USART3_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart3);
}

//HAL库的 串口"发送完成" 回调函数  //没有用中断发送
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
}

//HAL库的 “接收完成” 回调函数
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
     //向环形缓冲区写入 缓存的数据  —— 后面 bsp_uart_read 直接在环形缓冲区里面读数据
    if(huart->Instance == USART2)     //串口2 
    {
        if(pBuffer2 != NULL)
        {
            //将“中断接收”的数据 写入 “环形缓冲区”
            pBuffer2->Write(pBuffer2,(unsigned char*)&gRxData2,1);
        }
            // 进入回调函数则表明接收中断已经被HAL库关掉了，
            // 需要重新调用中断接收HAL库函数使能接收中断且指定接收到的数据保存到哪里
            // (串口中断接收只会触发一次，若需要下次继续使用要重新开启)    
            HAL_UART_Receive_IT(&huart2, (unsigned char*)&gRxData2, 1);
    }

    else if(huart->Instance == USART3)  //串口对象是 ：串口3
    {
        //向环形缓冲区写入 缓存的数据  —— 后面 bsp_uart_read 直接在环形缓冲区里面读数据
        if(pBuffer3 != NULL)
        {
            //将环形缓冲区的数据 通过串口发送
            pBuffer3->Write(pBuffer3,(unsigned char*)&gRxData3,1);
        }
         //中断接收  //重新开启 串口3的中断接收
         HAL_UART_Receive_IT(&huart3,(unsigned char*)&gRxData3,1);
    }
}




/**************************************************/



/************MX生成的******************/
void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    if(uartHandle->Instance==USART1)    //串口1
    {
        /* USART3 clock enable */
        __HAL_RCC_USART1_CLK_ENABLE();  //使能串口1的时钟

        __HAL_RCC_GPIOA_CLK_ENABLE();   //开启A组引脚的时钟
        /**USART3 GPIO Configuration
        PA9     ------> USART1_TX
        PA10    ------> USART1_RX
        */
        GPIO_InitStruct.Pin = GPIO_PIN_9;     //PA9
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_10;   //PA10
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    }
    //串口2 
    else if(uartHandle->Instance==USART2)
    {
        /* USART3 clock enable */
        __HAL_RCC_USART2_CLK_ENABLE();

        __HAL_RCC_GPIOA_CLK_ENABLE();
        /**USART3 GPIO Configuration
        PA2     ------> USART2_TX
        PA3     ------> USART2_RX
        */
        GPIO_InitStruct.Pin = GPIO_PIN_2;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_3;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        /* USART3 interrupt Init */
        HAL_NVIC_SetPriority(USART2_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(USART2_IRQn);
    }
    //串口3
    else if(uartHandle->Instance==USART3)
    {
        /* USART3 clock enable */
        __HAL_RCC_USART3_CLK_ENABLE();

        __HAL_RCC_GPIOD_CLK_ENABLE();
        /**USART3 GPIO Configuration
        PD8     ------> USART3_TX
        PD9     ------> USART3_RX
        */
        GPIO_InitStruct.Pin = GPIO_PIN_8;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;  //推挽输出
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_9;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

        __HAL_AFIO_REMAP_USART3_ENABLE();

        /* USART3 interrupt Init */
        HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(USART3_IRQn);
    }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{
    //串口1
    if(uartHandle->Instance==USART1)
    {
        /* Peripheral clock disable */
        __HAL_RCC_USART1_CLK_DISABLE();

        /**USART1 GPIO Configuration
        PA9     ------> USART1_TX
        PA10    ------> USART1_RX
        */
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);
    }
    else if(uartHandle->Instance==USART2)
    {
        /* Peripheral clock disable */
        __HAL_RCC_USART2_CLK_DISABLE();

        /**USART2 GPIO Configuration
        PA2     ------> USART2_TX
        PA3     ------> USART2_RX
        */
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2|GPIO_PIN_3);

        /* USART3 interrupt Deinit */
        HAL_NVIC_DisableIRQ(USART2_IRQn);  //使能中断
    }
    //串口3
    else if(uartHandle->Instance==USART3)
    {
        /* Peripheral clock disable */
        __HAL_RCC_USART3_CLK_DISABLE();

        /**USART3 GPIO Configuration
        PD8     ------> USART3_TX
        PD9     ------> USART3_RX
        */
        HAL_GPIO_DeInit(GPIOD, GPIO_PIN_8|GPIO_PIN_9);

        /* USART3 interrupt Deinit */
        HAL_NVIC_DisableIRQ(USART3_IRQn);
    }
}

