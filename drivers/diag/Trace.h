//
// 本文件是 µOS++ III 发行版的一部分。
// 版权所有 (c) 2014 Liviu Ionescu。
//

#ifndef DIAG_TRACE_H_
#define DIAG_TRACE_H_

// ----------------------------------------------------------------------------

#include <unistd.h>

// ----------------------------------------------------------------------------

// 跟踪(trace)设备是一个独立的输出通道,专用于调试目的。
//
// 该 API 很简单,并且模仿标准输出调用:
// - trace_printf()
// - trace_puts()
// - trace_putchar(void);
//
// 具体实现在以下函数中完成:
// - trace_write()
//
// 通过添加 TRACE 宏定义即可启用跟踪支持。
// 默认情况下跟踪消息被转发到 ITM 输出,
// 但也可以通过修改 system/src/diag/trace_impl.c 中所需的定义
// 将其重定向到任意设备,或者完全禁止输出
// (目前支持 OS_USE_TRACE_ITM、OS_USE_TRACE_SEMIHOSTING_DEBUG/_STDOUT)。
//
// 当 TRACE 未定义时,所有函数都被内联为空函数体。
// 这样做的好处是调用跟踪函数的代码无需使用
// #ifdef TRACE/#endif 进行条件编译


#if defined(TRACE)

#if defined(__cplusplus)
extern "C"
{
#endif

  /**
   * @brief 初始化跟踪输出通道
   */
  void
  trace_initialize(void);

  // 与具体实现相关
  /**
   * @brief 向跟踪设备写入一段数据
   * @param buf 指向待写入数据缓冲区的指针
   * @param nbyte 要写入的字节数
   * @return 成功写入的字节数,出错时返回负值
   */
  ssize_t
  trace_write(const char* buf, size_t nbyte);

  // ----- 可移植接口 -----

  /**
   * @brief 按格式化字符串输出跟踪信息(类似 printf)
   * @param format printf 风格的格式化字符串
   * @param ... 可变参数列表
   * @return 成功写入的字符数
   */
  int
  trace_printf(const char* format, ...);

  /**
   * @brief 输出一个字符串并追加换行符
   * @param s 要输出的以空字符结尾的字符串
   * @return 成功写入的字符数
   */
  int
  trace_puts(const char *s);

  /**
   * @brief 输出单个字符
   * @param c 要输出的字符
   * @return 输出的字符值
   */
  int
  trace_putchar(int c);

  /**
   * @brief 转储(打印)main 函数的命令行参数
   * @param argc 参数个数
   * @param argv 参数字符串数组
   */
  void
  trace_dump_args(int argc, char* argv[]);

#if defined(__cplusplus)
}
#endif

#else // !defined(TRACE)

#if defined(__cplusplus)
extern "C"
{
#endif

  /**
   * @brief 初始化跟踪输出通道(空实现)
   */
  inline void
  trace_initialize(void);

  // 与具体实现相关
  /**
   * @brief 向跟踪设备写入一段数据(空实现)
   * @param buf 指向待写入数据缓冲区的指针
   * @param nbyte 要写入的字节数
   * @return 返回 0
   */
  inline ssize_t
  trace_write(const char* buf, size_t nbyte);

  /**
   * @brief 按格式化字符串输出跟踪信息(空实现)
   * @param format printf 风格的格式化字符串
   * @param ... 可变参数列表
   * @return 返回 0
   */
  inline int
  trace_printf(const char* format, ...);

  /**
   * @brief 输出一个字符串并追加换行符(空实现)
   * @param s 要输出的以空字符结尾的字符串
   * @return 返回 0
   */
  inline int
  trace_puts(const char *s);

  /**
   * @brief 输出单个字符(空实现)
   * @param c 要输出的字符
   * @return 返回该字符值
   */
  inline int
  trace_putchar(int c);

  /**
   * @brief 转储(打印)main 函数的命令行参数(空实现)
   * @param argc 参数个数
   * @param argv 参数字符串数组
   */
  inline void
  trace_dump_args(int argc, char* argv[]);

#if defined(__cplusplus)
}
#endif

/**
 * @brief 初始化跟踪输出通道(TRACE 未定义时的空内联实现)
 */
static inline void
__attribute__((always_inline))
trace_initialize(void)
{
}

// 未定义跟踪(trace)时的空实现
/**
 * @brief 向跟踪设备写入数据(TRACE 未定义时的空内联实现)
 * @param buf 指向待写入数据缓冲区的指针(未使用)
 * @param nbyte 要写入的字节数(未使用)
 * @return 返回 0
 */
static inline ssize_t
__attribute__((always_inline))
trace_write(const char* buf __attribute__((unused)),
    size_t nbyte __attribute__((unused)))
{
  return 0;
}

/**
 * @brief 按格式化字符串输出跟踪信息(TRACE 未定义时的空内联实现)
 * @param format printf 风格的格式化字符串(未使用)
 * @param ... 可变参数列表
 * @return 返回 0
 */
static inline int
__attribute__((always_inline))
trace_printf(const char* format __attribute__((unused)), ...)
  {
    return 0;
  }

/**
 * @brief 输出一个字符串并追加换行符(TRACE 未定义时的空内联实现)
 * @param s 要输出的以空字符结尾的字符串(未使用)
 * @return 返回 0
 */
static inline int
__attribute__((always_inline))
trace_puts(const char *s __attribute__((unused)))
{
  return 0;
}

/**
 * @brief 输出单个字符(TRACE 未定义时的空内联实现)
 * @param c 要输出的字符
 * @return 返回该字符值
 */
static inline int
__attribute__((always_inline))
trace_putchar(int c)
{
  return c;
}

/**
 * @brief 转储(打印)main 函数的命令行参数(TRACE 未定义时的空内联实现)
 * @param argc 参数个数(未使用)
 * @param argv 参数字符串数组(未使用)
 */
static inline void
__attribute__((always_inline))
trace_dump_args(int argc __attribute__((unused)),
    char* argv[] __attribute__((unused)))
{
}

#endif // defined(TRACE)

// ----------------------------------------------------------------------------

#endif // DIAG_TRACE_H_
