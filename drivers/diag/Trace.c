//
// 本文件是 µOS++ III 发行版的一部分。
// 版权所有 (c) 2014 Liviu Ionescu。
//

// ----------------------------------------------------------------------------

#if defined(TRACE)

#include <stdio.h>
#include <stdarg.h>
#include "diag/Trace.h"
#include "string.h"

#ifndef OS_INTEGER_TRACE_PRINTF_TMP_ARRAY_SIZE
#define OS_INTEGER_TRACE_PRINTF_TMP_ARRAY_SIZE (128)
#endif

// ----------------------------------------------------------------------------

/**
 * @brief 按格式化字符串输出跟踪信息(类似 printf)
 * @param format printf 风格的格式化字符串
 * @param ... 可变参数列表
 * @return 成功写入的字符数,出错时返回负值
 */
int
trace_printf(const char* format, ...)
{
  int ret;
  va_list ap;

  va_start (ap, format);

  // TODO: 重写此函数使其不再使用 newlib,它的开销太大了

  static char buf[OS_INTEGER_TRACE_PRINTF_TMP_ARRAY_SIZE];

  // 输出到本地缓冲区
  ret = vsnprintf (buf, sizeof(buf), format, ap);
  if (ret > 0)
    {
      // 将缓冲区内容传输到设备
      ret = trace_write (buf, (size_t)ret);
    }

  va_end (ap);
  return ret;
}

/**
 * @brief 输出一个字符串并追加换行符
 * @param s 要输出的以空字符结尾的字符串
 * @return 成功写入的字符数
 */
int
trace_puts(const char *s)
{
  trace_write(s, strlen(s));
  return trace_write("\n", 1);
}

/**
 * @brief 输出单个字符
 * @param c 要输出的字符
 * @return 输出的字符值
 */
int
trace_putchar(int c)
{
  trace_write((const char*)&c, 1);
  return c;
}

/**
 * @brief 转储(打印)main 函数的命令行参数
 * @param argc 参数个数
 * @param argv 参数字符串数组
 */
void
trace_dump_args(int argc, char* argv[])
{
  trace_printf("main(argc=%d, argv=[", argc);
  for (int i = 0; i < argc; ++i)
    {
      if (i != 0)
        {
          trace_printf(", ");
        }
      trace_printf("\"%s\"", argv[i]);
    }
  trace_printf("]);\n");
}

// ----------------------------------------------------------------------------

#endif // TRACE
