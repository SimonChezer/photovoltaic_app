#include "HuaWei.h"

/** @brief 华为厂家驱动*/
static PvSouth_Driver_t s_huaweiDriver = {
    .id   = PV_SOUTH_ID_HUAWEI,
    .name = "HuaWei",
    .Init = HuaWei_Init,
};
 
void HuaWei_Register(void)
{
  PvSouth_RegisterDriver(&s_huaweiDriver);
}

void HuaWei_Init(void)
{
  Inos_Print("HuaWei_Init");
  /* 华为厂家初始化逻辑 */
}

