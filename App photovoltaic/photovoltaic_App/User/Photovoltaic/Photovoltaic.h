/**
 ******************************************************************************
 * @file    Photovoltaic.h
 * @brief   光伏协议转换核心模块 — North3 架构
 *
 * @details
 * 接收北向发来的 PV_NORTH3_BIZ_REQ_MSG（biz_cmd 已设置），
 * 按 biz_cmd 分发处理，从 PvInverterData_t 读取数据或写入参数，
 * 构造 PV_NORTH3_BIZ_RESP_MSG 返回（更新 data_len 和 data[]）。
 ******************************************************************************
 */

#ifndef PHOTOVOLTAIC_H
#define PHOTOVOLTAIC_H

#include "main.h"
#include "SouthManage/pv_south.h"

/**
 * @brief  创建并启动光伏处理任务
 * @return 任务句柄
 */
Os_Task_t init_Task_Photovoltaic(void);

/**
 * @brief  核心业务分发
 *
 * 按 req->biz_cmd 分发到对应处理逻辑：
 * - 读：从 g_inv_data[] 取数据填入 resp->data[]，设 resp->data_len
 * - 写：从 req->data[] 取参数写入，Demo 阶段仅打印
 *
 * @param req   北向业务请求消息 (biz_cmd 已由北向设置)
 * @param resp  业务应答消息 (调用者提供缓冲区，由本函数填充 data_len + data[])
 */
void pv_north3_biz_dispatch(const PV_NORTH3_BIZ_REQ_MSG *req,
                            PV_NORTH3_BIZ_RESP_MSG *resp);

#endif /* PHOTOVOLTAIC_H */
