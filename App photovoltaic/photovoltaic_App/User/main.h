/**
 ******************************************************************************
 * @file    main.h
 * @brief   全局头文件 — 消息结构定义 + 消息队列句柄声明
 *
 * 本文件定义了三个任务模块间通信的消息结构体, 以及全局消息队列的句柄.
 * 所有 .c 文件通过 #include "main.h" 即可共享这些定义.
 *
 * 数据流方向:
 *   NorthCommu ──(g_msg_north_to_pv)──> Photovoltaic
 *       [发送DI+控制码]              [接收DI,处理并应答]
 *
 * 未来扩展:
 *   增加 g_msg_pv_to_south / g_msg_south_to_pv 实现南向通信链路.
 ******************************************************************************
 */

#ifndef __MAIN_H
#define __MAIN_H

#include "Inos_Api.h"
#include "Inos_App_Info_Cfg.h"

/* ============================================================================
 *  消息队列定义
 * ============================================================================ */

/*
 * 消息队列大小, 单位字节.
 * Inos_Task_Message_Create 的参数是队列缓冲区总大小.
 * 每条消息会额外占用 4 字节开销 (Inos系统约定).
 * 512 字节足够存放约 50 条 PvMsg_NorthToPv_t 消息 (每条 5+4=9 字节).
 */
#define PV_MSG_QUEUE_SIZE  512

/*
 * 北向 → 光伏 的消息格式.
 *
 * 协议依据: DLT645-2007 多功能电能表通信协议.
 * 北向任务收到645帧后, 解析出数据标识(DI)和控制码(Ctrl),
 * 填入此结构通过消息队列发给光伏任务处理.
 *
 * 字段说明:
 *   di       — 数据标识, 4字节. 例如 0x02E60101 = 光伏逆变器1电压.
 *              编码规则: 高2字节=数据类别(02=变量/04=参数/03=事件),
 *                       低2字节=逆变器序号(01~0C=1~12号, FF=所有).
 *   ctrl_code— DLT645控制码, 1字节. 例如 0x11=读数据, 0x14=写数据.
 *              完整定义见 Comps/Proto_Comps/DLT645/DLT645.h.
 */
typedef struct {
    uint32_t di;          /* 数据标识, 如 0x02E60101 */
    uint8_t  ctrl_code;   /* DLT645控制码, 如 0x11=读数据 */
} PvMsg_NorthToPv_t;

/* ============================================================================
 *  全局变量声明
 * ============================================================================

/* APP 系统事件回调函数 (在 main.c 中实现) */
void App_Event_Proc(Os_Ueventbits_t ulEventBits);

/*
 * 北向→光伏消息队列句柄.
 * 由 main.c 的 Task_PVStart_Func 创建 (Inos_Task_Message_Create),
 * 由 NorthCommu.c 发送 (Inos_Task_Message_Send),
 * 由 Photovoltaic.c 接收 (Inos_Task_Message_Rec).
 */
extern Os_Message_t g_msg_north_to_pv;

#endif /* __MAIN_H */
