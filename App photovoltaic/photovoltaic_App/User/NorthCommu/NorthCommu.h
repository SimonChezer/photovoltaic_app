/**
 ******************************************************************************
 * @file    NorthCommu.h
 * @brief   北向通信模块 — 头文件
 *
 * 职责: 接收主站/集中器下发的 DLT645/698 帧,
 *       解析出数据标识(DI)和控制码, 通过消息队列发给 Photovoltaic.
 ******************************************************************************
 */

#ifndef NORTHCOMMU_H
#define NORTHCOMMU_H

/**
 * @brief  创建并启动北向通信任务
 * @return 任务句柄, INOS_HANDLE_ERR 表示创建失败
 */
Os_Task_t init_Task_NCommu(void);

#endif /* NORTHCOMMU_H */
