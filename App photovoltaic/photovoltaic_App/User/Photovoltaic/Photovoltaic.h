/**
 ******************************************************************************
 * @file    Photovoltaic.h
 * @brief   光伏协议转换核心模块 — 头文件
 *
 * 职责: 接收北向发来的DI, 根据DI读写对应数据, 管理逆变器运行数据和事件记录.
 *
 * 这是整个APP的核心处理模块, 所有光伏业务逻辑在此实现.
 *
 * 主要接口:
 *   Pv_ReadData()              — 北向读数据: 给DI, 返回协议格式数据
 *   Pv_WriteData()             — 北向写数据: 给DI+数据, 写入参数/下发逆变器
 *   Pv_UpdateInvData()         — 南向采集回来: 更新逆变器实时缓存
 *   Pv_RecordXxxEvent()        — 记录各类事件 (开关机/功率调节/越限/通信异常)
 *   Pv_DataInit()              — 模块初始化 (从EEPROM加载参数)
 ******************************************************************************
 */

#ifndef PHOTOVOLTAIC_H
#define PHOTOVOLTAIC_H

#include "Photovoltaic_DataDef.h"

/* ---- 任务管理 ---- */

/**
 * @brief  创建并启动光伏处理任务
 * @return 任务句柄, INOS_HANDLE_ERR 表示创建失败
 */
Os_Task_t init_Task_Photovoltaic(void);

/* ---- 北向数据读写 ---- */

/**
 * @brief  根据DI读取数据 (响应北向读请求)
 *
 * 根据DI的值, 自动判断数据来源:
 *   - 02E6xxxx 变量类 → 从内存缓存 g_runtime 读取
 *   - 04E6xxxx 参数类 → 从 EEPROM g_param 读取
 *   - 03E6xxxx 事件类 → 从事件记录数组读取
 *
 * @param di       完整的4字节数据标识
 * @param buf      输出缓冲区 (存放读出的数据, 格式与协议一致)
 * @param buf_len  缓冲区长度 (必须 >= 该DI对应数据结构的大小)
 * @return  >0  实际读出的字节数
 *          -1  DI未匹配到
 *          -2  缓冲区太小
 *          -3  数据源错误
 */
int16_t Pv_ReadData(uint32_t di, uint8_t *buf, uint16_t buf_len);

/**
 * @brief  根据DI写入数据 (响应北向写请求)
 *
 * 写参数到 EEPROM, 对于功率调节类DI还需要通知南向下发到逆变器.
 *
 * @param di    完整的4字节数据标识
 * @param data  要写入的数据 (格式与协议一致)
 * @param len   数据长度
 * @return  >0  实际写入的字节数
 *          -1  DI未匹配到
 *          -2  数据长度不足
 */
int16_t Pv_WriteData(uint32_t di, const uint8_t *data, uint16_t len);

/* ---- 南向数据更新 ---- */

/**
 * @brief  南向采集回来后更新逆变器实时数据缓存
 *
 * 由 SouthManage 任务或回调调用.
 * 将采集到的逆变器全部变量写入 g_runtime 内存缓存,
 * 同时检查是否需要记录事件 (如电压越限).
 *
 * @param inv_idx  逆变器索引 (0~11 对应逆变器1~12)
 * @param data     逆变器全部变量数据 (电压+电流+功率+功率因数)
 */
void Pv_UpdateInvData(uint8_t inv_idx, const Di_02E60F_AllVar_t *data);

/* ---- 事件记录 ---- */

/* 以下函数在发生对应事件时调用, 将事件写入 FIFO 循环缓冲区.
 * 返回值: 无. 内部自动递增写指针 (% PV_EVT_MAX 做循环). */

void Pv_RecordSwitchEvent(const Di_03E601_SwitchEvent_t *evt);
void Pv_RecordActiveRegEvent(const Di_03E603_ActiveRegEvent_t *evt);
void Pv_RecordReactiveRegEvent(const Di_03E605_ReactiveRegEvent_t *evt);
void Pv_RecordPFRegEvent(const Di_03E607_PFRegEvent_t *evt);
void Pv_RecordTimeSlotRegEvent(const Di_03E609_TimeSlotRegEvent_t *evt);
void Pv_RecordVoltLimitEvent(const Di_03E611_VoltLimitEvent_t *evt);
void Pv_RecordCommLostEvent(const Di_03E613_CommLostEvent_t *evt);

/* ---- 初始化 ---- */

/**
 * @brief  初始化光伏数据模块
 *
 * 1. 清空运行时缓存 g_runtime
 * 2. 从 EEPROM 加载参数到 g_param
 * 3. (TODO) 从 Flash 加载事件记录
 *
 * 应在 Task_Photovoltaic_Func 开始时调用.
 */
void Pv_DataInit(void);

#endif /* PHOTOVOLTAIC_H */
