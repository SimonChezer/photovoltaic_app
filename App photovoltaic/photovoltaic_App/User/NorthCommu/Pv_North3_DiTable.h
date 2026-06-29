#ifndef PV_NORTH3_DITABLE_H
#define PV_NORTH3_DITABLE_H

#include "Pv_North3_Types.h"

/*
 * 文件作用：
 *   DI 查表层头文件。
 *
 * 对外提供：
 *   1. 分层版本 DI 表。
 *   2. DI 查表接口 Pv_North3_DiTable_Find()。
 *
 * DI 查表层。
 *
 * 职责：
 *   1. 保存北向 DI 表。
 *   2. 判断控制码是否匹配。
 *   3. 判断 DI 最低字节是否合法。
 *   4. 根据主站 DI 查出业务命令 biz_cmd。
 *
 * 这一层不发消息，也不组帧。
 */

extern const PV_NORTH3_DI_ITEM PV_North3_Layered_DI_Table[];
extern const uint16 PV_North3_Layered_DI_Table_Size;

/*
 * 函数功能：
 *   根据主站请求 DI 和控制码查找 DI 表项。
 *
 * 形参说明：
 *   data_id       主站请求中的完整 DI，例如 0x02E60101。
 *   control_code  主站请求控制码，例如 C_READ_DATA 或 C_SET_DATA。
 *
 * 返回值：
 *   非 0：命中的 DI 表项指针；
 *   0：未命中、控制码不匹配或 DI 最低字节非法。
 *
 * 说明：
 *   表项命中后，业务适配层会使用 item->biz_cmd 给业务层下发命令。
 */
const PV_NORTH3_DI_ITEM *Pv_North3_DiTable_Find(uint32 data_id, uint8 control_code);

#endif
