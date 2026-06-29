#include "Pv_North3_DiTable.h"

/*
 * 文件作用：
 *   DI 查表层实现文件。
 *
 * 本文件负责：
 *   1. 保存光伏四可 645 数据标识 DI 表。
 *   2. 根据主站请求 DI 和控制码查出业务命令 biz_cmd。
 *   3. 判断普通设备号 01~0C/FF 是否合法。
 *   4. 判断事件记录序号 01~32 是否合法。
 *   5. 区分基地址 DI 和完整 DI。
 *
 * 本文件不负责：
 *   1. 解析 645 帧。
 *   2. 给业务层发送消息。
 *   3. 组主站应答帧。
 */

/*
 * DI 表。
 *
 * 分层版本里，表项 handler 先填 0。
 * 这样 DI 查表层只负责映射，不依赖业务适配层。
 * 命中表项后，由业务适配层统一调用默认业务处理函数。
 */
const PV_NORTH3_DI_ITEM PV_North3_Layered_DI_Table[] =
{
    {Equ_VolABC,                          C_READ_DATA, PV_BIZ_CMD_GET_VOL_ABC,                       0}, // 读：A/B/C 相电压
    {Equ_CurABC,                          C_READ_DATA, PV_BIZ_CMD_GET_CUR_ABC,                       0}, // 读：A/B/C 相电流
    {Equ_PowABC,                          C_READ_DATA, PV_BIZ_CMD_GET_POW_ABC,                       0}, // 读：A/B/C 相瞬时有功功率
    {Equ_RePowABC,                        C_READ_DATA, PV_BIZ_CMD_GET_REPOW_ABC,                     0}, // 读：A/B/C 相瞬时无功功率
    {Equ_PowFacABC,                       C_READ_DATA, PV_BIZ_CMD_GET_POWFAC_ABC,                    0}, // 读：功率因数
    {Equ_AllABC,                          C_READ_DATA, PV_BIZ_CMD_GET_ALL_ABC,                       0}, // 读：ABC 全部变量数据块
    {MABC,                                C_READ_DATA, PV_BIZ_CMD_GET_M,                             0}, // 读：有效下挂逆变器数量 M
    {MABC,                                C_SET_DATA,  PV_BIZ_CMD_SET_M,                             0}, // 写：有效下挂逆变器数量 M
    {Equ_Rated_Pow,                       C_READ_DATA, PV_BIZ_CMD_GET_RATED_POW,                     0}, // 读：额定有功功率
    {Equ_Rated_RePow,                     C_READ_DATA, PV_BIZ_CMD_GET_RATED_REPOW,                   0}, // 读：额定无功功率
    {Equ_OutType,                         C_READ_DATA, PV_BIZ_CMD_GET_OUT_TYPE,                      0}, // 读：输出类型
    {Equ_RunStatus,                       C_READ_DATA, PV_BIZ_CMD_GET_RUN_STATUS,                    0}, // 读：运行状态
    {Equ_RunStatus,                       C_SET_DATA,  PV_BIZ_CMD_SET_RUN_STATUS,                    0}, // 写：运行状态
    {Equ_PowAdjust,                       C_READ_DATA, PV_BIZ_CMD_GET_POW,                           0}, // 读：有功功率调节值
    {Equ_PowAdjust,                       C_SET_DATA,  PV_BIZ_CMD_SET_POW,                           0}, // 写：有功功率调节值
    {Equ_RePowAdjust,                     C_READ_DATA, PV_BIZ_CMD_GET_REPOW,                         0}, // 读：无功功率调节值
    {Equ_RePowAdjust,                     C_SET_DATA,  PV_BIZ_CMD_SET_REPOW,                         0}, // 写：无功功率调节值
    {Equ_PowFacAdjust,                    C_READ_DATA, PV_BIZ_CMD_GET_POWFAC,                        0}, // 读：功率因数调节值
    {Equ_PowFacAdjust,                    C_SET_DATA,  PV_BIZ_CMD_SET_POWFAC,                        0}, // 写：功率因数调节值
    {Equ_PowPerAdjust,                    C_READ_DATA, PV_BIZ_CMD_GET_POW_PERCENT,                   0}, // 读：有功功率百分比调节值
    {Equ_PowPerAdjust,                    C_SET_DATA,  PV_BIZ_CMD_SET_POW_PERCENT,                   0}, // 写：有功功率百分比调节值
    {Equ_RePowPerAdjust,                  C_READ_DATA, PV_BIZ_CMD_GET_REPOW_PERCENT,                 0}, // 读：无功功率百分比调节值
    {Equ_RePowPerAdjust,                  C_SET_DATA,  PV_BIZ_CMD_SET_REPOW_PERCENT,                 0}, // 写：无功功率百分比调节值
    {Equ_DayPowGeneration,                C_READ_DATA, PV_BIZ_CMD_GET_DAY_POWER,                     0}, // 读：日发电量
    {Equ_ActPowPerAdjust,                 C_READ_DATA, PV_BIZ_CMD_GET_ACT_POW_PERIOD,                0}, // 读：有功功率时段调节数据
    {Equ_ActPowPerAdjust,                 C_SET_DATA,  PV_BIZ_CMD_SET_ACT_POW_PERIOD,                0}, // 写：有功功率时段调节数据
    {Equ_ActPowPerAdjustBlock,            C_READ_DATA, PV_BIZ_CMD_GET_ACT_POW_PERCENT_BLOCK,         0}, // 读：有功功率百分比调节数据块
    {Equ_ActPowPerAdjustBlock,            C_SET_DATA,  PV_BIZ_CMD_SET_ACT_POW_PERCENT_BLOCK,         0}, // 写：有功功率百分比调节数据块
    {Equ_CommAbnormalTriggerThreshold,    C_READ_DATA, PV_BIZ_CMD_GET_COMM_ABNORMAL_THRESHOLD,       0}, // 读：通信异常事件触发阈值
    {Equ_CommAbnormalTriggerThreshold,    C_SET_DATA,  PV_BIZ_CMD_SET_COMM_ABNORMAL_THRESHOLD,       0}, // 写：通信异常事件触发阈值
    {Equ_VolLimitTriggerThreshold,        C_READ_DATA, PV_BIZ_CMD_GET_VOL_LIMIT_THRESHOLD,           0}, // 读：电压越限事件触发阈值
    {Equ_VolLimitTriggerThreshold,        C_SET_DATA,  PV_BIZ_CMD_SET_VOL_LIMIT_THRESHOLD,           0}, // 写：电压越限事件触发阈值
    {Equ_SwitchConlEventTotalCount,       C_READ_DATA, PV_BIZ_CMD_GET_SWITCH_EVENT_COUNT,            0}, // 读：开关机控制事件总次数
    {Equ_SwitchConlEventRecord,           C_READ_DATA, PV_BIZ_CMD_GET_SWITCH_EVENT_RECORD,           0}, // 读：开关机控制事件记录
    {Equ_ActPowConlEventTotalCount,       C_READ_DATA, PV_BIZ_CMD_GET_ACT_POW_EVENT_COUNT,           0}, // 读：有功功率控制事件总次数
    {Equ_ActPowConlEventRecord,           C_READ_DATA, PV_BIZ_CMD_GET_ACT_POW_EVENT_RECORD,          0}, // 读：有功功率控制事件记录
    {Equ_ReActPowConlEventTotalCount,     C_READ_DATA, PV_BIZ_CMD_GET_REACT_POW_EVENT_COUNT,         0}, // 读：无功功率控制事件总次数
    {Equ_ReActPowConlEventRecord,         C_READ_DATA, PV_BIZ_CMD_GET_REACT_POW_EVENT_RECORD,        0}, // 读：无功功率控制事件记录
    {Equ_PowFactorConlEventTotalCount,    C_READ_DATA, PV_BIZ_CMD_GET_POW_FACTOR_EVENT_COUNT,        0}, // 读：功率因数控制事件总次数
    {Equ_PowFactorConlEventRecord,        C_READ_DATA, PV_BIZ_CMD_GET_POW_FACTOR_EVENT_RECORD,       0}, // 读：功率因数控制事件记录
    {Equ_ActPowPeriodConlEventTotalCount, C_READ_DATA, PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_COUNT,    0}, // 读：有功功率时段控制事件总次数
    {Equ_ActPowPeriodConlEventRecord,     C_READ_DATA, PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_RECORD,   0}, // 读：有功功率时段控制事件记录
    {VoltageLimitEventTotalCount,         C_READ_DATA, PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_COUNT,         0}, // 读：电压越限事件总次数
    {VoltageLimitEventRecord,             C_READ_DATA, PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_RECORD,        0}, // 读：电压越限事件记录
    {Equ_CommAbnormalEventTotalCount,     C_READ_DATA, PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_COUNT,     0}, // 读：通信异常事件总次数
    {Equ_CommAbnormalEventRecord,         C_READ_DATA, PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_RECORD,    0}  // 读：通信异常事件记录
};

const uint16 PV_North3_Layered_DI_Table_Size =
    (uint16)(sizeof(PV_North3_Layered_DI_Table) / sizeof(PV_North3_Layered_DI_Table[0]));

/*
 * 判断表项 data_id 是否是“基地址 DI”。
 *
 * 返回值：
 *   1：最低字节为 0，按基地址匹配。
 *   0：最低字节不为 0，按完整 DI 精确匹配。
 *
 * 示例：
 *   0x02E60100 是基地址，可匹配 0x02E60101~0x02E6010C 和 0x02E601FF。
 *   0x04E63001 是完整 DI，只能精确匹配。
 */
static uint8 Pv_North3_DiTable_Is_Mask_DI(uint32 table_data_id)
{
    return ((table_data_id & 0x000000FFu) == 0u) ? 1u : 0u;
}

/*
 * 判断业务命令是否属于事件记录数据块。
 */
static uint8 Pv_North3_DiTable_Is_Event_Record_Cmd(PV_NORTH3_BIZ_CMD_E biz_cmd)
{
    switch(biz_cmd)
    {
        case PV_BIZ_CMD_GET_SWITCH_EVENT_RECORD:
        case PV_BIZ_CMD_GET_ACT_POW_EVENT_RECORD:
        case PV_BIZ_CMD_GET_REACT_POW_EVENT_RECORD:
        case PV_BIZ_CMD_GET_POW_FACTOR_EVENT_RECORD:
        case PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_RECORD:
        case PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_RECORD:
        case PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_RECORD:
            return 1u;

        default:
            return 0u;
    }
}

/*
 * 判断主站请求 DI 的最低字节是否合法。
 *
 * 普通设备数据块：最低字节允许 01~0C 或 FF。
 * 事件记录数据块：最低字节允许 01~32，表示第 1~50 条记录。
 * 电压越限事件总次数：完整 DI 为 0x03E61100，最低字节 00 合法。
 */
static uint8 Pv_North3_DiTable_Is_Valid_Low_Byte(const PV_NORTH3_DI_ITEM *item, uint32 data_id)
{
    uint8 low_byte;

    low_byte = (uint8)(data_id & 0xFFu);

    if(item->biz_cmd == PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_COUNT)
    {
        return (data_id == item->data_id) ? 1u : 0u;
    }

    if(Pv_North3_DiTable_Is_Event_Record_Cmd(item->biz_cmd) != 0u)
    {
        return ((low_byte >= PV_NORTH3_RECORD_MIN) && (low_byte <= PV_NORTH3_RECORD_MAX)) ? 1u : 0u;
    }

    if((low_byte >= PV_NORTH3_DEV_MIN) && (low_byte <= PV_NORTH3_DEV_MAX))
    {
        return 1u;
    }

    return (low_byte == PV_NORTH3_DEV_ALL) ? 1u : 0u;
}

/*
 * 判断主站请求控制码和 DI 表项控制码是否匹配。
 *
 * 普通读/写要求控制码一致。
 * 读后续命令按读命令匹配，写后续命令按写命令匹配。
 */
static uint8 Pv_North3_DiTable_Ctrl_Match(uint8 req_ctrl, uint8 table_ctrl)
{
    if(req_ctrl == table_ctrl)
    {
        return 1u;
    }

    if((req_ctrl == C_READ_FOLLOW_DATA) && (table_ctrl == C_READ_DATA))
    {
        return 1u;
    }

    if((req_ctrl == C_SET_FOLLOW_DATA) && (table_ctrl == C_SET_DATA))
    {
        return 1u;
    }

    return 0u;
}

/*
 * 根据主站 DI 和控制码查表。
 *
 * 匹配规则：
 *   1. 先匹配控制码。
 *   2. 表项是基地址 DI 时，先校验最低字节，再用 data_id & 0xFFFFFF00 匹配。
 *   3. 表项是完整 DI 时，直接比较完整 data_id。
 */
const PV_NORTH3_DI_ITEM *Pv_North3_DiTable_Find(uint32 data_id, uint8 control_code)
{
    uint16 i;
    const PV_NORTH3_DI_ITEM *item;

    for(i = 0; i < PV_North3_Layered_DI_Table_Size; i++)
    {
        item = &PV_North3_Layered_DI_Table[i];

        if(Pv_North3_DiTable_Ctrl_Match(control_code, item->control_code) == 0u)
        {
            continue;
        }

        if(Pv_North3_DiTable_Is_Mask_DI(item->data_id) != 0u)
        {
            if((Pv_North3_DiTable_Is_Valid_Low_Byte(item, data_id) != 0u) &&
               ((data_id & PV_NORTH3_DATA_ID_MASK) == item->data_id))
            {
                return item;
            }
        }
        else if(data_id == item->data_id)
        {
            return item;
        }
    }

    return 0;
}