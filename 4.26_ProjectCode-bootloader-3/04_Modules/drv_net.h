#ifndef DRV_NET_H
#define DRV_NET_H

typedef enum{
    MODE_NET  = 0,  //网络透传模式
    MODE_AT   = 1,  //(AT)指令模式
}commandmode_state_t;





//4G模块的初始化 —— 串口2 和 复位，恢复出厂化引脚 的初始化
int drv_net_init(void);
//获取信号强度
float get_signal_power(void);
//获取 IMET码(64位)
long long get_imei(void);

//获取MQTT的连接状态
int get_mqtt_state(void);
//获取MQTT “发布的消息”
int mqtt_publish_msg(unsigned char pubnum,const char* payload);
// 获取MQTT “订阅的消息”
int mqtt_get_msg(unsigned char* pbuf,unsigned int length);

#endif /*DRV_NET_H*/

