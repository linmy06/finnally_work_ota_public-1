#ifndef BSP_ADC_H
#define BSP_ADC_H


//初始化 ADC的配置
int power_input_adc_init(void);

//获取电源电压“ADC转换”数据
float power_input_get(void);




#endif  /*BSP_ADC_H*/
