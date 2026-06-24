/**
 ******************************************************************************
 * @file    main.h
 * @brief   全局头文件 — 消息结构定义 + 消息队列句柄声明
 *
 * 本文件定义了三个任务模块间通信的消息结构体, 以及全局消息队列的句柄.
 * 所有 .c 文件通过 #include "main.h" 即可共享这些定义.
 *
 * 数据流方向:
 *   [旧通道 - 同事维护]
 *   NorthCommu ──(g_msg_north_to_pv)──> Photovoltaic
 *       [PvMsg_NorthToPv_t: DI+控制码]
 *
 *   [新通道 - North3 框架]
 *   NorthCommu ──(g_msg_north_req)──> Photovoltaic
 *       [PV_NORTH3_BIZ_REQ_MSG: biz_cmd 已设置, data_len 为请求数据长度]
 *
 *   Photovoltaic ──(g_msg_north_resp)──> NorthCommu
 *       [PV_NORTH3_BIZ_RESP_MSG: data_len + data[] 被业务处理更新]
 *
 * 未来扩展:
 *   增加 g_msg_pv_to_south / g_msg_south_to_pv 实现南向通信链路.
 ******************************************************************************
 */

#ifndef __MAIN_H
#define __MAIN_H

#include "Inos_Api.h"
#include "Inos_App_Info_Cfg.h"
#include "NorthCommu/Pv_North3_Types.h"

/* ============================================================================
 *  消息队列定义
 * ============================================================================ */

/*
 * 消息队列大小, 单位字节.
 * Inos_Task_Message_Create 的参数是队列缓冲区总大小.
 * 每条消息会额外占用 4 字节开销 (Inos系统约定).
 *
 * PV_NORTH3_BIZ_MSG 约 265 字节 (含 256 字节 data[]).
 * 2048 字节约可缓存 7 条消息.
 */
#define PV_MSG_QUEUE_SIZE  2048

/* ============================================================================
 *  消息结构体
 * ============================================================================ */

/*
 * [旧通道] 北向 → 光伏 的消息格式.
 * 由 NorthCommu 使用 (同事维护).
 */
typedef struct {
    uint32_t di;          /* 数据标识, 如 0x02E60101 */
    uint8_t  ctrl_code;   /* DLT645控制码, 如 0x11=读数据 */
} PvMsg_NorthToPv_t;

/* ============================================================================
 *  全局变量声明
 * ============================================================================ */

/** @brief APP 系统事件回调函数 (在 main.c 中实现) */

void App_Event_Proc(Os_Ueventbits_t ulEventBits);

/*
 * [旧通道] 北向→光伏 消息队列句柄.
 * 承载 PvMsg_NorthToPv_t, 由 NorthCommu 使用 (同事维护).
 */
extern Os_Message_t g_msg_north_to_pv;

/*
 * [新通道] 北向→光伏 请求队列句柄.
 * 承载 PV_NORTH3_BIZ_REQ_MSG, 北向已填好 biz_cmd.
 */
extern Os_Message_t g_msg_north_req;

/*
 * [新通道] 光伏→北向 应答队列句柄.
 * 承载 PV_NORTH3_BIZ_RESP_MSG, 业务处理后 data_len + data[] 被更新.
 */
extern Os_Message_t g_msg_north_resp;

#endif /* __MAIN_H */
