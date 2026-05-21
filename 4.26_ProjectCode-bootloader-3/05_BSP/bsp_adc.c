//5、BSP
#include "bsp_adc.h"

//HAL
#include "main.h"




/**********变量的定义和静态函数的声明***********/
ADC_HandleTypeDef hadc1;   //ADC1 的句柄

static unsigned short power_input_sample(void);   //采集 电源的adc值
/*******************************************/




/**
 * @brief  初始化电源电压ADC1 采集的引脚 —— PA1引脚
 * 
 * @return int 
 */



int power_input_adc_init(void)
{

    ADC_ChannelConfTypeDef sConfig = {0}; //ADC通道结构体对象  

    /**********给句柄结构体对象ADC1的成员赋值**************/
    hadc1.Instance = ADC1;   //选择的是ADC1
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;    //关闭“扫描模式”
    hadc1.Init.ContinuousConvMode = DISABLE;      //关闭“连续转换模式”
    hadc1.Init.DiscontinuousConvMode = DISABLE;    //关闭“不连续转换模式”
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;  //软件触发 
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;      //数据的对齐方式： 右对齐方式

    //0xFFC -> 16位 数据类型 unsigned short -0x0FFC (16位)
    //左对齐： 0xFFC -> 0xFFC0 （结果错误）
    //右对齐： 0xFFc -> 0x0FFC  

    hadc1.Init.NbrOfConversion = 1;  //转换通道的序列数
    /*************************************************/

    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        return -1;
    }

    sConfig.Channel = ADC_CHANNEL_1;   //ADC通道1
    sConfig.Rank = ADC_REGULAR_RANK_1;  //ADC通道1的序列

    // 采样时间：Fadc=12MHz, Fsample=1.5*1/12MHz=0.125us
    // 转换时间：12.5/12MHz= 1.04us
    // 一次ADC采样转换时间就是(SamplingTime + 12.5)/Fadc = 1.165us   —— adc采样频率
    sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5; 

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return -1;
    }
    return 0;
}


/**
 * @brief   “采集” 电源的 adc电压值 
 * 
 * @return unsigned short   //右对齐方式 —— 只需要输出低12位 (adc_value & 0x0FFF)
 */
static unsigned short power_input_sample(void)
{
    unsigned int adc_value;
    if(HAL_ADC_Start(&hadc1) != HAL_OK)
        return 0xFFFF;
    if(HAL_ADC_PollForConversion(&hadc1,1) != HAL_OK)
        return 0xFFFF;
    
    //获取ADC的采集值，并通过返回值输出
    adc_value = HAL_ADC_GetValue(&hadc1);
    
    return (adc_value & 0x0FFF); //输出第12位
}



// ADC采样到的数字量数据转换为模拟量数据的公式：  数字量数据*参考电压/量程
// 数字数据 = 4092
// 参考电压（内部参考或者外部参考->原理图）= 3.3V
// "量程" 取决于采样数据的有效位数，现在12bit的有效位数，"满量程"就是: 2的12次方 = 4096 ：(ADC的采集为 12位)


/**
 * @brief   获取电源的 "adc转换" 值 
 * 
 * @return float   //adc的转换值
 */
float power_input_get(void)
{
    float analog_data; 
    //1、采样 ADC的数据
    unsigned short adc_data =  power_input_sample();
    //计算ADC的转换值 —— 并输出
    //编译器 —— 不支持 在执行语句后变量声明
    // float analog_data = adc_data * 3.3 / 4096; //模拟数据 = 数字量数据 * 参考电压 / 量程
    analog_data = adc_data * 3.3 / 4096; //模拟数据 = 数字量数据 * 参考电压 / 量程
    return (analog_data * 5.99);  //这个返回值是根据 原理图计算的
}








/****************模仿MX生成的adc底层(直接复制)**********************/

void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(adcHandle->Instance==ADC1)
  {
    __HAL_RCC_ADC1_CLK_ENABLE();  //使能ADC1的时钟

    __HAL_RCC_GPIOA_CLK_ENABLE();   //使能引脚组A 的时钟
    /**ADC1 GPIO Configuration
    PA1     ------> ADC1_IN1   */

    GPIO_InitStruct.Pin = GPIO_PIN_1;  //1号引脚
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;   
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  }
}



void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{

  if(adcHandle->Instance==ADC1)
  {

    __HAL_RCC_ADC1_CLK_DISABLE();   //使能ADC1的时钟

    /**ADC1 GPIO Configuration
    PA1     ------> ADC1_IN1
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_1);

  }
}
