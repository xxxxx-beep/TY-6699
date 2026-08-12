//
// 本文件是 µOS++ III 发行版的一部分。
// 版权所有 (c) 2014 Liviu Ionescu。
//

#ifndef ARM_SEMIHOSTING_H_
#define ARM_SEMIHOSTING_H_

// ----------------------------------------------------------------------------

// 半主机(semihosting)操作编号
enum OperationNumber
{
  // 常规操作
  SEMIHOSTING_EnterSVC = 0x17,
  SEMIHOSTING_ReportException = 0x18,
  SEMIHOSTING_SYS_CLOSE = 0x02,
  SEMIHOSTING_SYS_CLOCK = 0x10,
  SEMIHOSTING_SYS_ELAPSED = 0x30,
  SEMIHOSTING_SYS_ERRNO = 0x13,
  SEMIHOSTING_SYS_FLEN = 0x0C,
  SEMIHOSTING_SYS_GET_CMDLINE = 0x15,
  SEMIHOSTING_SYS_HEAPINFO = 0x16,
  SEMIHOSTING_SYS_ISERROR = 0x08,
  SEMIHOSTING_SYS_ISTTY = 0x09,
  SEMIHOSTING_SYS_OPEN = 0x01,
  SEMIHOSTING_SYS_READ = 0x06,
  SEMIHOSTING_SYS_READC = 0x07,
  SEMIHOSTING_SYS_REMOVE = 0x0E,
  SEMIHOSTING_SYS_RENAME = 0x0F,
  SEMIHOSTING_SYS_SEEK = 0x0A,
  SEMIHOSTING_SYS_SYSTEM = 0x12,
  SEMIHOSTING_SYS_TICKFREQ = 0x31,
  SEMIHOSTING_SYS_TIME = 0x11,
  SEMIHOSTING_SYS_TMPNAM = 0x0D,
  SEMIHOSTING_SYS_WRITE = 0x05,
  SEMIHOSTING_SYS_WRITEC = 0x03,
  SEMIHOSTING_SYS_WRITE0 = 0x04,

  // 由 SEMIHOSTING_ReportException 返回的状态码
  ADP_Stopped_ApplicationExit = ((2 << 16) + 38),
  ADP_Stopped_RunTimeError = ((2 << 16) + 35),

};

// ----------------------------------------------------------------------------

// RDI (Angel) 监视器使用的 SWI 编号和原因码
#define AngelSWI_ARM                    0x123456
#ifdef __thumb__
#define AngelSWI                        0xAB
#else
#define AngelSWI                        AngelSWI_ARM
#endif
// 对于仅支持 thumb 指令集的架构,使用 BKPT 指令代替 SWI
#if defined(__ARM_ARCH_7M__)     \
    || defined(__ARM_ARCH_7EM__) \
    || defined(__ARM_ARCH_6M__)
#define AngelSWIInsn                    "bkpt"
#define AngelSWIAsm                     bkpt
#else
#define AngelSWIInsn                    "swi"
#define AngelSWIAsm                     swi
#endif

#if defined(OS_DEBUG_SEMIHOSTING_FAULTS)
// 测试本地半主机处理程序时不能使用另一个 BKPT,因为在调试器连接时
// 该配置无法触发 HardFault 异常,所以我们使用一条非法指令码,
// 它将触发 UsageFault 异常。
#define AngelSWITestFault       "setend be"
#define AngelSWITestFaultOpCode (0xB658)
#endif

/**
 * @brief 通过半主机调用向宿主机发起请求并返回结果
 * @param reason 半主机操作的原因码(操作编号)
 * @param arg 指向操作参数块的指针
 * @return 宿主机返回的结果值
 */
static inline int
__attribute__ ((always_inline))
call_host (int reason, void* arg)
{
  int value;
  asm volatile (

      " mov r0, %[rsn]  \n"
      " mov r1, %[arg]  \n"
#if defined(OS_DEBUG_SEMIHOSTING_FAULTS)
      " " AngelSWITestFault " \n"
#else
      " " AngelSWIInsn " %[swi] \n"
#endif
      " mov %[val], r0"

      : [val] "=r" (value) /* 输出 */
      : [rsn] "r" (reason), [arg] "r" (arg), [swi] "i" (AngelSWI) /* 输入 */
      : "r0", "r1", "r2", "r3", "ip", "lr", "memory", "cc"
      // 破坏 r0 和 r1,在管理模式(supervisor mode)下还会破坏 lr
  );

  // 根据 ARM DUI 0040D 手册第 13-77 页的说明,其他寄存器
  // 也可能被破坏。系统调用还可能修改某些内存位置,
  // 因此它们不应保存在寄存器中。注意:这里我们假设手册是正确的,
  // 并且 Angel 遵守 APCS 调用约定。
  return value;
}

// ----------------------------------------------------------------------------

// 该函数用于 _exit() 中,将状态码作为 Angel 异常返回给宿主机。
/**
 * @brief 向宿主机报告异常并进入无限循环(不返回)
 * @param reason 异常原因码(如 ADP_Stopped_ApplicationExit)
 */
static inline void
__attribute__ ((always_inline,noreturn))
report_exception (int reason)
{
  call_host (SEMIHOSTING_ReportException, (void*) reason);

  for (;;)
    ;
}

// ----------------------------------------------------------------------------

#endif // ARM_SEMIHOSTING_H_
