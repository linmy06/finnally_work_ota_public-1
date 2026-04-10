#ifndef BSP_POWER_H
#define BSP_POWER_H

//进入 “睡眠”模式
void enter_sleep_mode(void);
//进入 “停止”模式   —— 低功耗最常用
void enter_stop_mode(void);
//进入 “待机”模式
void enter_standby_mode(void);


#endif /*BSP_POWER_H*/
