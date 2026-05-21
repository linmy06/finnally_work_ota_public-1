#ifndef DRV_CONFIG_H
#define DRV_CONFIG_H

#define MAX_CHANNEL_COUNT  (16)  //最多16个通道


typedef struct {
    char clientid[32];    //服务器的ID
    char username[32];    //用户名
    char password[32];    //密码
}MQTTParm_t;


typedef struct 
{
    unsigned int mode;    //0-定时模式   1-休眠模式 (标志位)
    unsigned int period;   //周期值
}WorkMode_t;

//升级的信息结构体
typedef struct {
    char filename[256];   //升级的文件名 //xx.bin
    unsigned int filelength;  //升级包的大小
    unsigned int crc32;     //crc32的校验
    unsigned char valid_flag;   //版本的信息
    char version[64];  //固件的版本号
}UpgradeInfo_t;

//工作模式的枚举
enum {
    TimerReport = 0,   //定时/计数模式
    SleepReport = 1,   //睡眠模式
};


/****************是否第一次上电启动**************/
//是否第一次上电
unsigned int drv_read_first_run(void);

unsigned int drv_save_first_run(void);

/**********是否要下载升级(OTA)***************/
//读取 OTA是否更新的标志位
unsigned int drv_read_update(void);

 //保存 OTA是否更新的标志位
int drv_save_update(unsigned char isUpdate);
/**********4G模块是否初始化过************/

//获取 4g的初始化信息(Flash中)
unsigned int drv_read_net_config(void);

//保存4g的初始化信息到Flash中(改标志位)
int drv_save_net_config(void);


/*****************MQTT************************/
//读取
MQTTParm_t drv_read_mqtt(void);

//  设置/保存 MQTT的配置信息到 flash
int drv_save_mqtt(MQTTParm_t set_client);

/*************通道数***********/

unsigned int drv_read_channel_count(void);

int drv_save_channel_count(unsigned int set_channel_count);


/******************工作模式************************/

//读取 工作模式
WorkMode_t drv_read_workmode(void);

int drv_save_workmode(WorkMode_t set_workmode);

/******************调试信息上传********************/

unsigned int drv_read_debug(void);

int drv_save_debug(unsigned int isDebug_flag);

/********************版本信息***********************/
void drv_read_version(char* ver);

int drv_save_version(char* ver);

/********************通道类型**************************/

void drv_read_channel_type(char *type);

int drv_save_channel_type(char* set_type);

/*************固件升级信息****************/
//读取升级信息结构体 
UpgradeInfo_t drv_read_upgrade_infor(void);

//保存固件信息结构体   
int drv_save_upgrade_info(UpgradeInfo_t upgrade);

#endif /*DRV_CONFIG_H*/
