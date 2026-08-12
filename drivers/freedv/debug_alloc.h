/* debug_alloc.h
 *
 * 一些可以报告 malloc 分配结果的宏。
 *
 * 通过定义 "-D DEBUG_MALLOC" 启用
 */

#ifndef DEBUG_ALLOC_H
#define DEBUG_ALLOC_H

#include <stdio.h>

#ifdef DEBUG_ALLOC
// 调试版本调用

#ifdef CORTEX_M4
extern char * __heap_end;
register char * sp asm ("sp");
#endif

  /**
   * @brief 带调试输出的 malloc 封装
   * @param func 调用者函数名（用于日志）
   * @param size 要分配的字节数
   * @return 分配的内存指针，失败时为 NULL
   */
  static inline void * DEBUG_MALLOC(const char *func, size_t size) {
    void *ptr = malloc(size);
    fprintf(stderr, "MALLOC: %s %p %zd", func, ptr, size);
#ifdef CORTEX_M4

    fprintf(stderr, " : sp %p  heap_end %p", sp, __heap_end);
#endif
    if (!ptr) fprintf(stderr, " ** FAILED **");
    fprintf(stderr, "\n");
    return(ptr);
    }
  #define MALLOC(size) DEBUG_MALLOC(__func__, size)

  /**
   * @brief 带调试输出的 calloc 封装
   * @param func 调用者函数名（用于日志）
   * @param nmemb 要分配的元素个数
   * @param size 每个元素的字节数
   * @return 分配的内存指针，失败时为 NULL
   */
  static inline void * DEBUG_CALLOC(const char *func, size_t nmemb, size_t size) {
    void *ptr = calloc(nmemb, size);
    fprintf(stderr, "CALLOC: %s %p %zd %zd", func, ptr, nmemb, size);
#ifdef CORTEX_M4
    fprintf(stderr, " : sp %p  heap_end %p", sp, __heap_end);
#endif
    if (!ptr) fprintf(stderr, " ** FAILED **");
    fprintf(stderr, "\n");
    return(ptr);
    }
  #define CALLOC(nmemb, size) DEBUG_CALLOC(__func__, nmemb, size)

  /**
   * @brief 带调试输出的 free 封装
   * @param func 调用者函数名（用于日志）
   * @param ptr 要释放的内存指针
   */
  static inline void DEBUG_FREE(const char *func, void *ptr) {
    free(ptr);
    fprintf(stderr, "FREE: %s %p\n", func, ptr);
    }
  #define FREE(ptr) DEBUG_FREE(__func__, ptr)


#else //DEBUG_ALLOC
// 默认使用标准调用
  #define MALLOC(size) malloc(size)

  #define CALLOC(nmemb, size) calloc(nmemb, size)

  #define FREE(ptr) free(ptr)

#endif //DEBUG_ALLOC

#endif //DEBUG_ALLOC_H
