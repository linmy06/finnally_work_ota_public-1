#ifndef PROTOCOL_MQTT_H
#define PROTOCOL_MQTT_H

//参考的OTA学习网址："https://mp.weixin.qq.com/s/XlihllrNa6zcx3h-eBz-Bg"

/******************订阅的主题***********************************/
//publish： 下位机:单片机发布的  —— 需要输出 "JSON字符串"  （device/ 主题）
//parse:  上位机:MQTT服务器等 —— 只用数据解析     （sys/ 主题）
/*************************************************************/

//“设备” 上/下 线的 JSON报文信息
void publish_connect_action(const char* action);

//“设备”  工作状态的 JSON报文信息
void publish_workstatus(void);

// “设备” 数据上报的 JSON报文信息
void publish_data(void);

// "解析" 上位机发来的参数配置报文
void parse_param_update(const char* payload);

//"解析" 上位机发来的指令 —— 解析控制指令  (控制指令)
void parse_command_payload(const char* payload);

//"解析" 上位机发来的升级报文
void parse_ota_upgrade(const char* payload);

//“设备” 主动请求固件
void publish_ota_request(void);

//"设备" “请求下载”OTA升级的数据
void publish_ota_download_request(const char* filename,unsigned int size,unsigned int offset);

/*****************CRC32的校验(数据的校验-验证OTA升级的包)***********************/
// 生成CRC32查找表  —— 软件生成
void generate_crc32_table(void);

// 计算CRC32的值  —— 获取 crc32的数值
unsigned int get_crc32(const unsigned char *data, unsigned int length);

//CRC32 检查一定长度的bin数据包
unsigned int calc_crc32(unsigned int addr, unsigned int length);
/**************************************************/

//“解析” 下载的 OTA升级数据 (bin/二进制文件)
int parse_ota_download(const char* payload,const char* fn,int fl,
                         unsigned int bsize,unsigned int offset,unsigned char* out_data);

//"设备" 上报 OTA升级的进度                         
void publish_ota_progress(char step);

#endif /*PROTOCOL_MQTT_H*/

