//
// 本文件是 µOS++ III 发行版的一部分。
// 版权所有 (c) 2014 Liviu Ionescu。
//

// ----------------------------------------------------------------------------

#if defined(TRACE)

#include "cmsis_device.h"
#include "diag/Trace.h"

// ----------------------------------------------------------------------------

// 必须通过编译器命令行传入以下定义之一
// 注意:小型 Cortex-M0/M0+ 可能只实现了简化的调试接口

//#define OS_USE_TRACE_ITM
//#define OS_USE_TRACE_SEMIHOSTING_DEBUG
//#define OS_USE_TRACE_SEMIHOSTING_STDOUT

#if !(defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__))
#if defined(OS_USE_TRACE_ITM)
#undef OS_USE_TRACE_ITM
#warning "ITM unavailable"
#endif // defined(OS_USE_TRACE_ITM)
#endif // !(defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__))

#if defined(OS_DEBUG_SEMIHOSTING_FAULTS)
#if defined(OS_USE_TRACE_SEMIHOSTING_STDOUT) || defined(OS_USE_TRACE_SEMIHOSTING_DEBUG)
#error "Cannot debug semihosting using semihosting trace; use OS_USE_TRACE_ITM"
#endif
#endif

// ----------------------------------------------------------------------------

// 前置声明

#if defined(OS_USE_TRACE_ITM)
/**
 * @brief 通过 ITM 刺激端口写入跟踪数据(前置声明)
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数,出错时返回负值
 */
static ssize_t
_trace_write_itm (const char* buf, size_t nbyte);
#endif

#if defined(OS_USE_TRACE_SEMIHOSTING_STDOUT)
/**
 * @brief 通过半主机 STDOUT 通道写入跟踪数据(前置声明)
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数,出错时返回负值
 */
static ssize_t
_trace_write_semihosting_stdout(const char* buf, size_t nbyte);
#endif

#if defined(OS_USE_TRACE_SEMIHOSTING_DEBUG)
/**
 * @brief 通过半主机 DEBUG 通道写入跟踪数据(前置声明)
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数,出错时返回负值
 */
static ssize_t
_trace_write_semihosting_debug(const char* buf, size_t nbyte);
#endif

// ----------------------------------------------------------------------------

/**
 * @brief 初始化跟踪输出通道
 * @details ITM 和半主机输出通道均由首次写入时按需准备，无需显式初始化。
 */
void
trace_initialize(void)
{
  // 对于常规的 ITM / 半主机方式,无需任何初始化
}

// ----------------------------------------------------------------------------

// 当 fd==1 或 fd==2 时,该函数由 _write() 调用,
// 也会被部分 trace_* 函数调用。
/**
 * @brief 向跟踪设备写入数据（根据编译配置选择具体输出通道）
 * @details 按构建时启用的后端，将缓冲区内容转发到 ITM 或半主机通道。
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数；无可用输出通道时返回 -1
 */
ssize_t
trace_write (const char* buf __attribute__((unused)),
	     size_t nbyte __attribute__((unused)))
{
#if defined(OS_USE_TRACE_ITM)
  return _trace_write_itm (buf, nbyte);
#elif defined(OS_USE_TRACE_SEMIHOSTING_STDOUT)
  return _trace_write_semihosting_stdout(buf, nbyte);
#elif defined(OS_USE_TRACE_SEMIHOSTING_DEBUG)
  return _trace_write_semihosting_debug(buf, nbyte);
#endif

  return -1;
}

// ----------------------------------------------------------------------------

#if defined(OS_USE_TRACE_ITM)

#if defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__)

// ITM 是 ARM 的标准机制,通过 SWD/SWO 在 Cortex-M3/M4 器件上运行,
// 在可用的情况下这是推荐的配置。
//
// JLink 调试探针和 GDB 服务器完全支持 SWD/SWO,
// 并且 JLink Debugging 插件默认启用它。
// 当前版本的 OpenOCD 不包含解析 SWO 数据流的支持,
// 因此该配置在 OpenOCD 下无法工作(不会崩溃,
// 但输出控制台中不会显示任何内容)。

#if !defined(OS_INTEGER_TRACE_ITM_STIMULUS_PORT)
#define OS_INTEGER_TRACE_ITM_STIMULUS_PORT     (0)
#endif
/**
 * @brief 通过 ITM 刺激端口逐字节写入跟踪数据
 * @details 在 ITM 和指定刺激端口均启用后，逐字节发送缓冲区内容。
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数；ITM 未使能时返回已发送的字符数
 */
static ssize_t
_trace_write_itm (const char* buf, size_t nbyte)
{
  for (size_t i = 0; i < nbyte; i++)
    {
      // 检查 ITM 或刺激端口是否未使能
      if (((ITM->TCR & ITM_TCR_ITMENA_Msk) == 0)
	  || ((ITM->TER & (1UL << OS_INTEGER_TRACE_ITM_STIMULUS_PORT)) == 0))
	{
	  return (ssize_t)i; // 返回已发送的字符数(可能为 0)
	}

      // 等待 STIMx 就绪...
      while (ITM->PORT[OS_INTEGER_TRACE_ITM_STIMULUS_PORT].u32 == 0)
	;
      // 然后逐字节发送数据
      ITM->PORT[OS_INTEGER_TRACE_ITM_STIMULUS_PORT].u8 = (uint8_t) (*buf++);
    }

  return (ssize_t)nbyte; // 所有字符均已成功发送
}

#endif // defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7EM__)

#endif // OS_USE_TRACE_ITM

// ----------------------------------------------------------------------------

#if defined(OS_USE_TRACE_SEMIHOSTING_DEBUG) || defined(OS_USE_TRACE_SEMIHOSTING_STDOUT)

#include "arm/semihosting.h"

// 半主机(semihosting)是可用于跟踪消息的另一种输出通道。
// 它有两种形式:STDOUT 和 DEBUG。STDOUT 通道
// 相当于 POSIX 中的 stdout,在大多数情况下它被转发到
// GDB 服务器的 stdout 流。DEBUG 是一个独立的
// 通道。STDOUT 是带缓冲的,因此在遇到 \n 之前不会显示任何内容;
// DEBUG 不带缓冲,但速度可能较慢。
//
// 在半主机 stdout 和 debug 之间做选择,取决于
// 你的 GDB 服务器的能力,也取决于具体需求。建议先测试
// DEBUG,如果太慢,再尝试 STDOUT。
//
// JLink GDB 服务器完全支持半主机,两种配置
// 均可用;要激活它,使用 "monitor semihosting enable" 命令,
// 或者勾选 JLink Debugging 插件中相应的按钮。
// 在 OpenOCD 中,可以使用
// "monitor arm semihosting enable" 命令启用半主机支持。
//
// 注意:启用了半主机输出构建的应用程序,通常在未连接调试器
// 且调试器未处于活动状态时无法正常执行,因为它们使用
// BKPT 与宿主机通信。但是,通过精心编写的
// HardFault_Handler,可以处理半主机的 BKPT 调用,从而
// 使半主机应用程序能够独立运行,而不会因
// 硬件故障而被终止。

#endif // OS_USE_TRACE_SEMIHOSTING_DEBUG_*

// ----------------------------------------------------------------------------

#if defined(OS_USE_TRACE_SEMIHOSTING_STDOUT)
/**
 * @brief 通过半主机 STDOUT 通道写入跟踪数据
 * @details 使用半主机 STDOUT 设备句柄将缓冲区内容写入宿主机。
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数；出错时返回 -1
 */
static ssize_t
_trace_write_semihosting_stdout (const char* buf, size_t nbyte)
{
  static int handle;
  void* block[3];
  int ret;

  if (handle == 0)
    {
      // 首次调用时从宿主机获取文件句柄
      block[0] = ":tt"; // 用于 stdin/out/err 的特殊文件名
      block[1] = (void*) 4; // 模式 "w"
      // ":tt" 的长度,不包括结尾的空字符
      block[2] = (void*) (sizeof(":tt") - 1);

      ret = call_host (SEMIHOSTING_SYS_OPEN, (void*) block);
      if (ret == -1)
        return -1;

      handle = ret;
    }

  block[0] = (void*) handle;
  block[1] = (void*) buf;
  block[2] = (void*) nbyte;
  // 将字符数组发送到宿主机文件/设备
  ret = call_host (SEMIHOSTING_SYS_WRITE, (void*) block);
  // 该调用返回未成功写入的字节数(全部成功时为 0)

  // -1 不是合法返回值,但 SEGGER 似乎会返回它
  if (ret == -1)
    return -1;

  // 返回错误的规范方式
  if (ret == (int) nbyte)
    return -1;

  // 返回已写入的字节数
  return (ssize_t) (nbyte) - (ssize_t) ret;
}

#endif // OS_USE_TRACE_SEMIHOSTING_STDOUT

// ----------------------------------------------------------------------------

#if defined(OS_USE_TRACE_SEMIHOSTING_DEBUG)

#define OS_INTEGER_TRACE_TMP_ARRAY_SIZE  (16)
/**
 * @brief 通过半主机 DEBUG 通道写入跟踪数据
 * @details 优先使用以空字符结尾的字符串调用，以减少逐字符半主机调用。
 * @param buf 指向待写入数据缓冲区的指针
 * @param nbyte 要写入的字节数
 * @return 成功写入的字节数
 */
static ssize_t
_trace_write_semihosting_debug (const char* buf, size_t nbyte)
{
  // 由于单字符调试通道相当慢,尽量进行优化,
  // 在可能的情况下发送以空字符结尾的字符串。
  if (buf[nbyte] == '\0')
    {
      // 发送字符串
      call_host (SEMIHOSTING_SYS_WRITE0, (void*) buf);
    }
  else
    {
      // 否则,使用本地缓冲区来提速
      char tmp[OS_INTEGER_TRACE_TMP_ARRAY_SIZE];
      size_t togo = nbyte;
      while (togo > 0)
        {
          unsigned int n = ((togo < sizeof(tmp)) ? togo : sizeof(tmp));
          unsigned int i = 0;
          for (; i < n; ++i, ++buf)
            {
              tmp[i] = *buf;
            }
          tmp[i] = '\0';

          call_host (SEMIHOSTING_SYS_WRITE0, (void*) tmp);

          togo -= n;
        }
    }

  // 所有字节均已写入
  return (ssize_t) nbyte;
}

#endif // OS_USE_TRACE_SEMIHOSTING_DEBUG

#endif // TRACE

// ----------------------------------------------------------------------------

