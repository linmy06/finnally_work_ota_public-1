/*---------------------------------------------------------------------------/
/  FatFs 模块配置文件
/---------------------------------------------------------------------------*/

#define FFCONF_DEF	5380	/* 版本号 */ //FATFS的版本号


/*---------------------------------------------------------------------------/
/ 功能配置
/---------------------------------------------------------------------------*/

#define FF_FS_READONLY	0   //FATFS的读写模式
/* 此选项用于设置是否只读模式
/  0: 读写模式
/  1: 只读模式
/  开启只读后，会移除写相关函数：
/  f_write(), f_sync(), f_unlink(), f_mkdir(), f_chmod(),
/  f_rename(), f_truncate(), f_getfree()
*/


#define FF_FS_MINIMIZE	0
/* 精简API功能等级
/
 /   0: 保留全部功能
 /   1: 移除 f_stat(), f_getfree(), f_unlink(), f_mkdir(),
 /      f_truncate(), f_rename()
 /   2: 在1基础上再移除 f_opendir(), f_readdir(), f_closedir()
 /   3: 在2基础上再移除 f_lseek()
*/


#define FF_USE_FIND		0
/* 是否启用文件查找函数
/  f_findfirst(), f_findnext()
/  0: 禁用
/  1: 启用
/  2: 启用（支持短文件名匹配）
*/


#define FF_USE_MKFS		1
/* 是否启用格式化函数 f_mkfs()
/  0: 禁用
/  1: 启用
*/


#define FF_USE_FASTSEEK	0
/* 是否启用快速定位（快进）
/  0: 禁用
/  1: 启用
*/


#define FF_USE_EXPAND	0
/* 是否启用文件预分配 f_expand()
/  0: 禁用
/  1: 启用
*/


#define FF_USE_CHMOD	0
/* 是否启用文件属性操作
/  包括 f_chmod(), f_utime()
/  0: 禁用
/  1: 启用
/  注意：需要 FF_FS_READONLY = 0
*/


#define FF_USE_LABEL	0
/* 是否启用卷标操作
/  f_getlabel(), f_setlabel()
/  0: 禁用
/  1: 启用
*/


#define FF_USE_FORWARD	0
/* 是否启用数据流读取 f_forward()
/  0: 禁用
/  1: 启用
*/


#define FF_USE_STRFUNC	0
#define FF_PRINT_LLI	0
#define FF_PRINT_FLOAT	0
#define FF_STRF_ENCODE	3
/* 字符串操作函数支持
/  f_gets(), f_putc(), f_puts(), f_printf()
/
 /   0: 禁用
 /   1: 启用（不转换换行）
 /   2: 启用（自动 LF → CRLF）
/
 /  FF_PRINT_LLI = 1 支持 long long
 /  FF_PRINT_FLOAT = 1/2 支持浮点数
/
 /  FF_STRF_ENCODE 设置文件编码：
 /   0: ANSI/OEM
 /   1: UTF-16LE
 /   2: UTF-16BE
 /   3: UTF-8
*/


/*---------------------------------------------------------------------------/
/ 区域和文件名配置
/---------------------------------------------------------------------------*/

#define FF_CODE_PAGE	932
/* 设置系统使用的编码页
/  错误设置会导致文件无法打开
/
 /   932: 日文
 /   936: 简体中文
*/


#define FF_USE_LFN		0
#define FF_MAX_LFN		255
/* 长文件名支持（LFN）
/
 /   0: 禁用
 /   1: 使用静态缓冲区（不线程安全）
 /   2: 使用栈（推荐）
 /   3: 使用堆（需实现内存管理函数）
/
 /  FF_MAX_LFN: 最大文件名长度（建议255）
*/


#define FF_LFN_UNICODE	0
/* LFN 编码方式
/
 /   0: ANSI/OEM
 /   1: UTF-16
 /   2: UTF-8
 /   3: UTF-32
*/


#define FF_LFN_BUF		255
#define FF_SFN_BUF		12
/* 文件名缓冲区大小（一般默认即可） */


#define FF_FS_RPATH		0
/* 是否支持相对路径
/
 /   0: 不支持
 /   1: 支持 f_chdir(), f_chdrive()
 /   2: 额外支持 f_getcwd()
*/


/*---------------------------------------------------------------------------/
/ 存储设备配置
/---------------------------------------------------------------------------*/

#define FF_VOLUMES		1
/* 逻辑盘数量（一般SD卡=1） */


#define FF_STR_VOLUME_ID	0
#define FF_VOLUME_STRS		"RAM","NAND","CF","SD","SD2","USB","USB2","USB3"
/* 是否支持字符串形式的盘符（一般不用） */


#define FF_MULTI_PARTITION	0
/* 是否支持多分区
/  0: 单分区
/  1: 多分区（需额外配置）
*/


#define FF_MIN_SS		512
#define FF_MAX_SS		512
/* 扇区大小范围（SD卡通常固定512字节） */


#define FF_LBA64		0
/* 是否支持64位地址
/  0: 不支持
/  1: 支持（需exFAT）
*/


#define FF_MIN_GPT		0x10000000
/* GPT分区阈值（一般不用） */


#define FF_USE_TRIM		0
/* 是否支持TRIM命令（一般不用） */


/*---------------------------------------------------------------------------/
/ 系统配置
/---------------------------------------------------------------------------*/

#define FF_FS_TINY		0
/* 缓冲区模式
/  0: 每个文件独立buffer
/  1: 所有文件共用buffer（节省内存）
*/


#define FF_FS_EXFAT		0
/* 是否支持exFAT
/  0: 不支持
/  1: 支持（需开启LFN）
*/


#define FF_FS_NORTC		0
#define FF_NORTC_MON	11
#define FF_NORTC_MDAY	1
#define FF_NORTC_YEAR	2024
/* 时间戳配置
/  0: 使用RTC
/  1: 不使用RTC（使用固定时间）
*/


#define FF_FS_NOFSINFO	0
/* FAT信息使用策略（一般默认） */


#define FF_FS_LOCK		0
/* 文件锁（一般不用） */


#define FF_FS_REENTRANT	0
#define FF_FS_TIMEOUT	1000
/* 线程安全配置（RTOS才需要）
/  0: 不支持
/  1: 支持（需实现互斥锁）
*/


