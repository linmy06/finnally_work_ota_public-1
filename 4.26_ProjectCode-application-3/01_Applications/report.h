#ifndef REPORT_TASK_T
#define REPORT_TASK_T

//“任务通知” 发送的数据枚举 //“32位”的 “任务通知值”  —— 任务通知传递的数值(其实就是不同位的值表示一种数据)
enum {
    ReportWorkStatus = 1<<0,    //发布 “工作状态”
    ReportData = 1<<1,          //发布 “测量数据”
    EnterSleep = 1<<2,         //进入 “睡眠/休眠模式”
    ReportFinished = 1<<3,      //发送完成  
};       


//任务1：     —— 等待任务2的 “任务通知值”     ———— 任务的优先级最高 (数据和状态测量需求最高)
//1. 根据接收的cmd指令(任务通知值) —— 数据采集
//2. 根据接收的cmd指令(任务通知值) —— 工作状态的上报
//3， 休眠模式的控制执行

void create_report_task(void);

#endif /*REPORT_TASK_T*/

