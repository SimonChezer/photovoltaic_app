#ifndef INOS_HUAWEI_H
#define INOS_HUAWEI_H

#include "pv_south.h"

/** @brief 华为厂家驱动注册(在PvSouth模块初始化前调用) */
void HuaWei_Register(void);

/** @brief 华为厂家初始化 */
void HuaWei_Init(void);

#endif

