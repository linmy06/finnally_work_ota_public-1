
# FatFS的移植

## 1.1 FatFS的移植三方库代码
- 主要更改的代码：
1. diskio.c      —— 适配BSP层的 SD相关函数  (类似 pahoMQTT的移植：适配底层的WIFI)
2. ffconf.h     —— 类似 Freertos_config.h 文件，配置FATFS的功能宏
![alt text](image.png)

