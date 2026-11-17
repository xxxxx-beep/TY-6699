/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file app_tasks.h
 * @brief 中断/主循环调度的核心任务入口(不依赖界面)。
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief PendSV 里执行的高优先级任务。
 *
 * 内容全部属于核心:音频降噪与 PTT 收发切换。界面不得在这里注册东西;
 * 界面自己的定时器走 UiFrontend_Tick()/LVGL。
 */
void AppTasks_HighPrio(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_TASKS_H */
