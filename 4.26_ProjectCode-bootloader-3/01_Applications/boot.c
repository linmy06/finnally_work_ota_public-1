//1、application
#include "main.h"

/*****跳转程序的文件(设置M3内核的)*******/ 


//（1）禁用NVIC的所有启动中断和清除 NVIC的待处理中断请求
void disable_all_interrupts(void)
{
    //1、禁用 NVIC的所有启动的中断
    NVIC->ICER[ 0 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 1 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 2 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 3 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 4 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 5 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 6 ] = 0xFFFFFFFF ;
    NVIC->ICER[ 7 ] = 0xFFFFFFFF ;
    //2、清除 NVIC的所有待处理中断请求
    NVIC->ICPR[ 0 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 1 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 2 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 3 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 4 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 5 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 6 ] = 0xFFFFFFFF ;
    NVIC->ICPR[ 7 ] = 0xFFFFFFFF ;
}


//（2）禁用关闭“嘀嗒定时器”
void disable_systick(void)
{
    SysTick->CTRL = 0 ;
    SCB->ICSR |= SCB_ICSR_PENDSTCLR_Msk ;
}


//（3）若引导加载程序使用了 单故障处理程序，禁用
void disable_individual_fault(void)
{
    SCB->SHCSR &= ~( SCB_SHCSR_USGFAULTENA_Msk |  
                 SCB_SHCSR_BUSFAULTENA_Msk |  
                 SCB_SHCSR_MEMFAULTENA_Msk ) ;
}

//（4）如果发现核心当前能与 PSP 同步运行，就激活 MSP。由于编译器可能仍会使用该堆栈，因此需要先将 PSP 复制到 MSP。(PC指针)
void active_msp(void)
{
    if( CONTROL_SPSEL_Msk & __get_CONTROL( ) )
    { /* MSP is not active */
        __set_MSP( __get_PSP( ) ) ;
        __set_CONTROL( __get_CONTROL( ) & ~CONTROL_SPSEL_Msk ) ;
    }
}

//BootJumpASM()函数 的实现在每个版本的编译器都不同 ——(Arm的编译器5)
__asm __attribute__( ( noreturn ) ) void BootJumpASM( uint32_t SP, uint32_t RH )
{
  MSR      MSP,r0
  BX       r1
}



/***************“封装好的”跳转程序*******************/

// Address -> 0x0802 0000 (起始地址)
// Address[0] = *(unsigned int*)(0x0802 0000)
// Address[1] = *(unsigned int*)(0x0802 0004) ///unsigned int - 4字节
//参数： 跳转到的地址
int BootJump(uint32_t* Address)
{
    //判断地址是否有程序
    if (((*(__IO uint32_t*)Address) & 0x2FFE0000 ) == 0x20000000) //是否在内部ROM的基地址
    {
        //1、关闭所有NVIC 和 清除 NVIC的标志位
        disable_all_interrupts();
        //2、关闭"嘀嗒定时器"
        disable_systick();
        //3、若引导加载程序使用了 单故障处理程序，禁用
        disable_individual_fault();
        //12123131
        //4、如果发现核心当前能与 PSP 同步运行，就激活 MSP
        active_msp();  

        //5、最后一步是将 MSP 设置为用户应用向量表中的值，然后将用户应用的复位向量值加载到 PC 中。
        // 这在 C 语言中无法实现，因为编译器总有可能使用当前的 SP。但设置新 MSP 后，这些都会消失。
        // 因此，调用一个小型汇编函数。(地址)
        BootJumpASM( Address[ 0 ], Address[ 1 ] ) ;
    }
    //1234121313  wakaup测试
    //若失败 —— 返回 -1
    return -1;
}

