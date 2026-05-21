//4、Modules
#include "drv_config.h"

//5、bsp
#include "bsp_flash.h"  //内存操作
#include "main.h"
#include <string.h>


/********************宏定义和结构体*****************************/
#define CONFIG_ADDRESS (0x0807F800) //初始化信息存储在最后一页(配置信息flash的地址)



//初始化信息的结构体 （设备初始化）
typedef struct DeviceConfig{
    unsigned int isFirstRun;    //0x99:第一次运行 ， 其他值：不是第一次运行
    unsigned int isUpdate;       //0x99:需要更新，其他值：不需要更新   //是否 OTA升级的标志位
    //表示 4G模块是否初始化(是否配置过)   //标志位
    unsigned int is_NetConfiged;   //0x99: config(配置过来) /其他值other:没有配置过 

    MQTTParm_t client;    // MQTT服务器的信息
    unsigned int channelCount;  //通道数
    WorkMode_t WorkMode;     //工作的模式信息
    unsigned int isDebug;   //0：关闭调试信息上传 ， 1：开启调试信息上传
    char version[64];   //获取的版本信息
    char channel_types[MAX_CHANNEL_COUNT]; //通道的“类型” - 最多有16个通道

    UpgradeInfo_t upgradeInfo;   //“升级信息”的结构体
}DeviceConfig_t;
/*********************************************************/


/**************************是否第一次运行*****************/

unsigned int drv_read_first_run(void)
{
    DeviceConfig_t config;

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    return config.isFirstRun;  //返回标志位的"成员值"
}

unsigned int drv_save_first_run(void)
{
    DeviceConfig_t config;

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    config.isFirstRun = 0x99;  //表示：第一次运行
    //先擦除Flash的数据
    bsp_flash_erase(CONFIG_ADDRESS,1);   //Flash一定要先擦除  
    //写入 Flash的数据
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}

/******************是否OTA升级的标志***************/
//读取 OTA是否更新的标志位
unsigned int drv_read_update()
{
    DeviceConfig_t config;

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    return config.isUpdate;  //返回是否要OTA 更新的标注位
}

 //保存 OTA是否更新的标志位
 //参数： 控制写入Flash的  是否需要OTA升级的标志位： 0：不需要 1：需要
int drv_save_update(unsigned char isUpdate)
{
    DeviceConfig_t config;

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    if(isUpdate == 0)  // “不需要”OTA升级
    {
        config.isUpdate = 0;
    }
    else //“需要”OTA升级
    {
        config.isUpdate = 0x99;  //表示需要OTA升级
    }
    //擦除 Flash的信息 —— 不能直接覆写
    bsp_flash_erase(CONFIG_ADDRESS, 1);

    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}



/***************4G模块是否初始化*************************/


/**
 * @brief  "读取"最后一个Flash页中4G模块的初始化信息
 * 
 * @return unsigned int 返回：4g模块是否初始化的标志为
 */
unsigned int drv_read_net_config(void)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    //1、读取Flash的数据(是直接读地址里面全部的Flash数据)—— 给结构体的成员赋值
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    //2、返回：内存中的 4G是否初始化标志位 (成员)
    return config.is_NetConfiged;
}


/**
 * @brief  保存4g模块的初始化信息到Flash中
 * 
 * @return int   
 */
int drv_save_net_config(void)
{
    DeviceConfig_t config;  //成员
    //1、读取Flash中的数据
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    //2、单独改 4g初始化的标志位 成员 
    config.is_NetConfiged = 0x99;  //给 99 —— 表示已经初始化过了
    
    //一定要先擦除 flash —— 是不能被覆写的
    bsp_flash_erase(CONFIG_ADDRESS,1);
    //3、写入新的Flash信息
    int ret =  bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    return ret;    
}



/*****************MQTT************************/
/**
 * @brief 读取MQTT信息*/
MQTTParm_t drv_read_mqtt(void)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    return config.client;  //返回 MQTT的结构体信息
}


/**
 * @brief   设置/保存 MQTT的配置信息到 flash
 * 
 * @param client  要设置的MQTT 结构体信息 (传入的未整个结构体)
 * @return int  
 */
int drv_save_mqtt(MQTTParm_t set_client)
{
    DeviceConfig_t config;  //成员
    //1、读取Flash中的数据
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
   
    //2、更新 MQTT结构体的成员值
    config.client  = set_client;  //将成员值设置 为参数
    //一定要先擦除 flash —— 是不能被覆写的
    bsp_flash_erase(CONFIG_ADDRESS,1);
    //3、写入新的Flash信息
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}


/******************通道数****************/

//读取F 当前的通道数
unsigned int drv_read_channel_count(void)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    return config.channelCount;  //返回 通道成员
}

/**
 * @brief 保存/设置 通道数
 * 
 * @param set_channel_count   设置的通道数值 
 * @return int 
 */
int drv_save_channel_count(unsigned int set_channel_count)
{
    DeviceConfig_t config;

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    config.channelCount = set_channel_count;
    //一定要先擦除 flash —— 是不能被覆写的
    bsp_flash_erase(CONFIG_ADDRESS,1);
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}

/******************工作模式************************/

//读取 工作模式
WorkMode_t drv_read_workmode(void)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    return config.WorkMode;  //返回 通道成员
}

//保存/设置 工作模式
int drv_save_workmode(WorkMode_t set_workmode)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    config.WorkMode = set_workmode; //设置 工作模式
    //一定要先擦除 flash —— 是不能被覆写的
    bsp_flash_erase(CONFIG_ADDRESS,1);
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}


/******************调试信息上传********************/

unsigned int drv_read_debug(void)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    return config.isDebug;  //返回： bug成员信息
}


/**
 * @brief   保存/设置 是否上传调试信息
 * 
 * @param isDebug_flag   //0：关闭 ， 1：开启
 * @return int 
 */
int drv_save_debug(unsigned int isDebug_flag)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    config.isDebug = isDebug_flag;  //根据传入的参数
    //一定要先擦除 flash —— 是不能被覆写的
    bsp_flash_erase(CONFIG_ADDRESS,1);
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}

/********************版本信息***********************/

/**
 * @brief 读取版本信息
 * 
 * @param ver  //“存储”读取到版本信息的数组   
 */
void drv_read_version(char* ver)
{
    DeviceConfig_t config;  //初始化信息的结构体变量

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    //字符串复制 ： ver复制 version成员的内容
    strcpy(ver,config.version);
}

/**
 * @brief 保存/设置 版本信息
 * 
 * @param ver  设置的版本信息 "字符串"
 * @return int  
 */
int drv_save_version(char* ver)
{
    DeviceConfig_t config;
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
    
    memset(config.version,0,sizeof(config.version)); //先清除原来成员存的版本信息
    strcpy(config.version,ver);  //将参数 复制 到 成员中
    //一定要先擦除 flash —— 是不能被覆写的
    bsp_flash_erase(CONFIG_ADDRESS,1);
    //最后写入 Flash中
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}

/************************通道的类型*****************/

/**
 * @brief  获取通道的类型
 * 
 * @param type  存储读取通道类型信息的 数组
 */
void drv_read_channel_type(char *type)
{
    DeviceConfig_t config;

    //读取Flash在的配置信息  —— 配置结构体的信息
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    //将读取到的信息 复制到 参数存储数组中
    memcpy(type,config.channel_types,sizeof(config.channel_types));
}


/**
 * @brief  保存通道类似的设置
 * 
 * @param type  要设置成的通道高类型数组
 * @return int  
 */
int drv_save_channel_type(char* set_type)
{
    DeviceConfig_t config;
    //flash读取
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    memset(config.channel_types,0,sizeof(config.channel_types));
    memcpy(config.channel_types,set_type,sizeof(config.channel_types)); //重新给成员赋值

    //先擦除 Flash
    bsp_flash_erase(CONFIG_ADDRESS,1);
    //再写入Flash
    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));
}


/**********************升级信息************************/

//读取升级信息结构体 
UpgradeInfo_t drv_read_upgrade_infor(void)
{
    DeviceConfig_t config;

    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(DeviceConfig_t));

    return config.upgradeInfo;   //升级信息的结构体
}

/**
 * @brief  保存/修改 升级信息结构体
 * 
 * @param upgrade  “升级信息”结构体
 * @return int 
 */
int drv_save_upgrade_info(UpgradeInfo_t upgrade)
{
    DeviceConfig_t config;
    bsp_flash_read(CONFIG_ADDRESS,(unsigned char*)&config,sizeof(config));

    config.upgradeInfo = upgrade;   //给 升级信息结构体的变量 —— 重新赋值
    //Flash 更改要先擦除
    bsp_flash_erase(CONFIG_ADDRESS,1);

    return bsp_flash_write(CONFIG_ADDRESS,(unsigned char*)&config, sizeof(config));
}
