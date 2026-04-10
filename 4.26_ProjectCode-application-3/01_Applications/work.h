#ifndef WORK_TASK_T
#define WORK_TASK_T


//(工作模式的切换上报)
// 任务2：根据工作模式（"休眠"模式或者"定时"模式）决定执行逻辑：传递"数据"、"状态"上报指令，
// 1.休眠模式:等待30s传递进入休眠指令
// 2.定时模式：等待 "rtc芯片" 的wkup信号来周期的传递数据、状态上报至零



void create_work_task(void);


#endif /*WORK_TASK_T*/
