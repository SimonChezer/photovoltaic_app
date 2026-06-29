/**
 ******************************************************************************
 * @file    main.h
 * @brief   全局头文件 — 消息结构定义 + 消息队列句柄声明
 *
 * 本文件定义了三个任务模块间通信的消息结构体, 以及全局消息队列的句柄.
 * 所有 .c 文件通过 #include "main.h" 即可共享这些定义.
 *
 * 数据流方向:
 *   双向通信统一使用 Common_MsgList 封装 (CommonUnits/Com_MsgList.h),
 *   按 COM_ID_NORTH → COM_ID_PVFUN 路由北向→光伏,
 *   按 COM_ID_PVFUN → COM_ID_NORTH 路由光伏→北向.
 *
 * 未来扩展:
 *   通过 COM_ID_SOUTH 实现南向通信链路.
 ******************************************************************************
 */

#ifndef __MAIN_H
#define __MAIN_H

#include "Inos_Api.h"
#include "Inos_App_Info_Cfg.h"
#include "NorthCommu/Pv_North3_Types.h"

/* ============================================================================
 *  全局函数声明
 * ============================================================================ */

/** @brief APP 系统事件回调函数 (在 main.c 中实现) */

void App_Event_Proc(Os_Ueventbits_t ulEventBits);

#endif /* __MAIN_H */
