#ifndef PV_NORTH3_TYPES_H
#define PV_NORTH3_TYPES_H

#include "Inos_Api.h"
#include "Inos_define.h"
#include "Inos_Types.h"
#include "Inos_App_Info_Cfg.h"
#include "DLT645.h"

/*
 * 文件作用：
 *   定义 Pv_North3 分层模块共用的常量和数据类型。
 *
 * 使用说明：
 *   协议帧层、DI 查表层、消息通道层和业务适配层都包含本文件，
 *   不再直接依赖 User/Pv_North3.h。
 */

#define PV_NORTH3_PROTOCOL_645          1u
#define PV_NORTH3_PROTOCOL_698          2u

#define PV_NORTH3_MAX_PAYLOAD_LEN       256u
#define PV_NORTH3_BIZ_MSG_SEQ_REPORT    0u

#define PV_NORTH3_WRITE_PASSWORD_OPERATOR_DEFAULT    0x0000000000000000u
#define PV_NORTH3_WRITE_PASSWORD_LEN    4u       //密码长度
#define PV_NORTH3_WRITE_OPERATOR_LEN    4u       //操作者代码长度
#define PV_NORTH3_WRITE_AUTH_LEN        (PV_NORTH3_WRITE_PASSWORD_LEN + PV_NORTH3_WRITE_OPERATOR_LEN)//写密码长度

#define PV_NORTH3_APP_MSG_HEAD_LEN      4u
#define PV_NORTH3_MAX_APP_DATA_LEN      512u

#define PV_NORTH3_DATA_ID_MASK          0xFFFFFF00u
#define PV_NORTH3_DEV_MIN               0x01u
#define PV_NORTH3_DEV_MAX               0x0Cu
#define PV_NORTH3_DEV_ALL               0xFFu
#define PV_NORTH3_RECORD_MIN            0x01u
#define PV_NORTH3_RECORD_MAX            0x32u

#ifndef C_READ_DATA_RES_D2
#define C_READ_DATA_RES_D2              0xD2u
#endif

typedef enum
{
    PV_NORTH3_OK = 0,                    // 处理成功
    PV_NORTH3_ERR_PARAM = 1,             // 入参错误
    PV_NORTH3_ERR_FRAME = 2,             // 协议帧格式错误、校验错误、长度错误等
    PV_NORTH3_ERR_NOT_SUPPORT = 3,       // 不支持的 DI、控制码、协议类型或业务命令
    PV_NORTH3_ERR_QUEUE = 4,             // 消息队列发送/接收失败
    PV_NORTH3_ERR_TIMEOUT = 5,           // 等待超时
    PV_NORTH3_ERR_BUF = 6,               // 缓冲区不足或数据长度超过上限
    PV_NORTH3_ERR_PASSWORD = 7,          // 密码错误或未授权
    PV_NORTH3_ERR_NO_DATA = 8            // 无请求数据
} PV_NORTH3_RESULT_E;

//645异常应答错误字
#define PV_NORTH3_645_ERR_OTHER       0x01u  // Bit0：其他错误
#define PV_NORTH3_645_ERR_NO_DATA     0x02u  // Bit1：无请求数据
#define PV_NORTH3_645_ERR_PASSWORD    0x04u  // Bit2：密码错/未授权
#define PV_NORTH3_645_ERR_BAUD        0x08u  // Bit3：通信速率不能更改
#define PV_NORTH3_645_ERR_YEAR_ZONE   0x10u  // Bit4：年时区数超限
#define PV_NORTH3_645_ERR_DAY_PERIOD  0x20u  // Bit5：日时段数超限
#define PV_NORTH3_645_ERR_RATE        0x40u  // Bit6：费率数超限

typedef enum
{
    PV_BIZ_CMD_NONE = 0,                         // 无效命令/占位
    PV_BIZ_CMD_GET_VOL_ABC,                      // 读取光伏逆变器 A/B/C 相电压
    PV_BIZ_CMD_GET_CUR_ABC,                      // 读取光伏逆变器 A/B/C 相电流
    PV_BIZ_CMD_GET_POW_ABC,                      // 读取光伏逆变器瞬时有功功率
    PV_BIZ_CMD_GET_REPOW_ABC,                    // 读取光伏逆变器瞬时无功功率
    PV_BIZ_CMD_GET_POWFAC_ABC,                   // 读取光伏逆变器功率因数
    PV_BIZ_CMD_GET_ALL_ABC,                      // 读取光伏逆变器所有变量数据块
    PV_BIZ_CMD_GET_M,                            // 读取有效下挂光伏逆变器数量 M
    PV_BIZ_CMD_SET_M,                            // 设置有效下挂光伏逆变器数量 M
    PV_BIZ_CMD_GET_RATED_POW,                    // 读取光伏逆变器额定有功功率
    PV_BIZ_CMD_GET_RATED_REPOW,                  // 读取光伏逆变器额定无功功率
    PV_BIZ_CMD_GET_OUT_TYPE,                     // 读取光伏逆变器输出类型
    PV_BIZ_CMD_GET_RUN_STATUS,                   // 读取光伏逆变器运行状态
    PV_BIZ_CMD_SET_RUN_STATUS,                   // 设置光伏逆变器运行状态
    PV_BIZ_CMD_GET_POW,                          // 读取光伏逆变器有功功率调节值
    PV_BIZ_CMD_SET_POW,                          // 设置光伏逆变器有功功率调节值
    PV_BIZ_CMD_GET_REPOW,                        // 读取光伏逆变器无功功率调节值
    PV_BIZ_CMD_SET_REPOW,                        // 设置光伏逆变器无功功率调节值
    PV_BIZ_CMD_GET_POWFAC,                       // 读取光伏逆变器功率因数调节值
    PV_BIZ_CMD_SET_POWFAC,                       // 设置光伏逆变器功率因数调节值
    PV_BIZ_CMD_GET_POW_PERCENT,                  // 读取光伏逆变器有功功率百分比调节值
    PV_BIZ_CMD_SET_POW_PERCENT,                  // 设置光伏逆变器有功功率百分比调节值
    PV_BIZ_CMD_GET_REPOW_PERCENT,                // 读取光伏逆变器无功功率百分比调节值
    PV_BIZ_CMD_SET_REPOW_PERCENT,                // 设置光伏逆变器无功功率百分比调节值
    PV_BIZ_CMD_GET_DAY_POWER,                    // 读取光伏逆变器日发电量
    PV_BIZ_CMD_GET_ACT_POW_PERIOD,               // 读取光伏逆变器有功功率时段调节数据
    PV_BIZ_CMD_SET_ACT_POW_PERIOD,               // 设置光伏逆变器有功功率时段调节数据
    PV_BIZ_CMD_GET_ACT_POW_PERCENT_BLOCK,        // 读取光伏逆变器有功功率百分比调节数据块
    PV_BIZ_CMD_SET_ACT_POW_PERCENT_BLOCK,        // 设置光伏逆变器有功功率百分比调节数据块
    PV_BIZ_CMD_GET_COMM_ABNORMAL_THRESHOLD,      // 读取光伏逆变器通信异常事件触发阈值
    PV_BIZ_CMD_SET_COMM_ABNORMAL_THRESHOLD,      // 设置光伏逆变器通信异常事件触发阈值
    PV_BIZ_CMD_GET_VOL_LIMIT_THRESHOLD,          // 读取电压越限事件触发阈值
    PV_BIZ_CMD_SET_VOL_LIMIT_THRESHOLD,          // 设置电压越限事件触发阈值
    PV_BIZ_CMD_GET_SWITCH_EVENT_COUNT,           // 读取开关机控制事件总次数
    PV_BIZ_CMD_GET_SWITCH_EVENT_RECORD,          // 读取开关机控制事件记录数据块
    PV_BIZ_CMD_GET_ACT_POW_EVENT_COUNT,          // 读取有功功率控制事件总次数
    PV_BIZ_CMD_GET_ACT_POW_EVENT_RECORD,         // 读取有功功率控制事件记录数据块
    PV_BIZ_CMD_GET_REACT_POW_EVENT_COUNT,        // 读取无功功率控制事件总次数
    PV_BIZ_CMD_GET_REACT_POW_EVENT_RECORD,       // 读取无功功率控制事件记录数据块
    PV_BIZ_CMD_GET_POW_FACTOR_EVENT_COUNT,       // 读取功率因数控制事件总次数
    PV_BIZ_CMD_GET_POW_FACTOR_EVENT_RECORD,      // 读取功率因数控制事件记录数据块
    PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_COUNT,   // 读取有功功率时段控制事件总次数
    PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_RECORD,  // 读取有功功率时段控制事件记录数据块
    PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_COUNT,        // 读取电压越限事件总次数
    PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_RECORD,       // 读取电压越限事件记录数据块
    PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_COUNT,    // 读取通信异常事件总次数
    PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_RECORD    // 读取通信异常事件记录数据块

} PV_NORTH3_BIZ_CMD_E;

typedef struct
{
    uint16 msg_seq;                // 北向层生成的消息序号，用来关联业务请求和业务响应
    uint8 protocol;                // 协议类型：PV_NORTH3_PROTOCOL_645 / PV_NORTH3_PROTOCOL_698
    uint8 ctrl_code;               // 主站请求控制码，例如 C_READ_DATA / C_SET_DATA
    uint8 frame_seq;               // 读后续数据帧序号；普通读/写请求为 0
    uint8 dev_no;                  // DI 最低字节：01~0C 表示设备号，FF 表示所有设备
    uint8 addr[6];                 // 645 表地址，北向层组应答时使用，不发给业务层
    uint32 data_id;                // 主站请求的原始 DI，例如 0x02E60101
    uint32 data_id_mask;           // DI 基地址，例如 0x02E60100
    uint16 payload_len;            // DI 后面的原始数据长度
    uint8 password[PV_NORTH3_WRITE_PASSWORD_LEN]; // 写命令密码；读命令无效
    uint8 operator[PV_NORTH3_WRITE_OPERATOR_LEN]; // 写命令操作者代码；读命令无效
    uint8 payload[PV_NORTH3_MAX_PAYLOAD_LEN]; // DI 后面的业务数据；写命令不包含密码
} PV_NORTH3_MASTER_REQ_MSG;

typedef struct
{
    uint16 msg_seq;                // 消息序号，业务层响应时原样带回
    uint8 dev_no;                  // 目标设备号：01~0C 表示单台设备，FF 表示所有设备
    PV_NORTH3_BIZ_CMD_E biz_cmd;   // 发给业务层的业务命令
    uint8 result;                  // 业务处理结果：1 成功， 0 失败
    uint8 err_code;                // 失败时的 645 ERR 字，如无请求数据/其他错误
    uint16 data_len;               // 业务数据长度；读请求通常为 0，写请求/读响应为实际数据长度
    uint8 data[PV_NORTH3_MAX_PAYLOAD_LEN]; // 业务数据；写请求已剥离密码和操作者代码
} PV_NORTH3_BIZ_MSG;

typedef PV_NORTH3_BIZ_MSG PV_NORTH3_BIZ_REQ_MSG;
typedef PV_NORTH3_BIZ_MSG PV_NORTH3_BIZ_RESP_MSG;

typedef struct
{
    uint8 active;
    uint8 protocol;
    uint8 frame_index;
    uint8 has_more;
    uint8 addr[6];
    uint32 data_id;
    uint16 total_len;
    uint16 offset;
    uint8 cache[PV_NORTH3_MAX_PAYLOAD_LEN];
} PV_NORTH3_FRAME_CTX;

typedef struct PV_NORTH3_DI_ITEM_S PV_NORTH3_DI_ITEM;

typedef uint16 (*pv_north3_handler_t)(const PV_NORTH3_DI_ITEM *item,
                                      const PV_NORTH3_MASTER_REQ_MSG *req,
                                      PV_NORTH3_BIZ_RESP_MSG *resp,
                                      Os_Ums_t wait_ms);

struct PV_NORTH3_DI_ITEM_S
{
    uint32 data_id;
    uint8 control_code;
    PV_NORTH3_BIZ_CMD_E biz_cmd;
    pv_north3_handler_t handler;
};

// #define Equ_VolABC                                 0x02E60100u
// #define Equ_CurABC                                 0x02E60200u
// #define Equ_PowABC                                 0x02E60300u
// #define Equ_RePowABC                               0x02E60400u
// #define Equ_PowFacABC                              0x02E60500u
// #define Equ_AllABC                                 0x02E60F00u
// #define MABC                                       0x04E60001u
// #define Equ_Rated_Pow                              0x04E60100u
// #define Equ_Rated_RePow                            0x04E60200u
// #define Equ_OutType                                0x04E60300u
// #define Equ_RunStatus                              0x04E60400u
// #define Equ_PowAdjust                              0x04E60500u
// #define Equ_RePowAdjust                            0x04E60600u
// #define Equ_PowFacAdjust                           0x04E60700u
// #define Equ_PowPerAdjust                           0x04E60800u
// #define Equ_RePowPerAdjust                         0x04E60900u
// #define Equ_DayPowGeneration                       0x04E60A00u
// #define Equ_ActPowPerAdjust                        0x04E60B00u
// #define Equ_ActPowPerAdjustBlock                   0x04E60C00u
// #define Equ_CommAbnormalTriggerThreshold           0x04E63001u
// #define Equ_VolLimitTriggerThreshold               0x04E63002u
// #define Equ_SwitchConlEventTotalCount              0x03E60000u
// #define Equ_SwitchConlEventRecord                  0x03E60100u
// #define Equ_ActPowConlEventTotalCount              0x03E60200u
// #define Equ_ActPowConlEventRecord                  0x03E60300u
// #define Equ_ReActPowConlEventTotalCount            0x03E60400u
// #define Equ_ReActPowConlEventRecord                0x03E60500u
// #define Equ_PowFactorConlEventTotalCount           0x03E60600u
// #define Equ_PowFactorConlEventRecord               0x03E60700u
// #define Equ_ActPowPeriodConlEventTotalCount        0x03E60800u
// #define Equ_ActPowPeriodConlEventRecord            0x03E60900u
// #define VoltageLimitEventTotalCount                0x03E61100u
// #define VoltageLimitEventRecord                    0x03E61100u
// #define Equ_CommAbnormalEventTotalCount            0x03E61200u
// #define Equ_CommAbnormalEventRecord                0x03E61300u


////645数据标识
#define Equ_VolABC                                 0x02E60100u      //光伏逆变器的电压数据块：ABC相电压 XXX.X
#define Equ_CurABC                                 0x02E60200u      //光伏逆变器的电流数据块：ABC相电流 XXXX.XX
#define Equ_PowABC                                 0x02E60300u      //光伏逆变器的瞬时有功功率数据块：ABC相功率 XXXX.XXXX
#define Equ_RePowABC                               0x02E60400u      //光伏逆变器的瞬时无功功率数据块：ABC相功率 XXXX.XXXX
#define Equ_PowFacABC                              0x02E60500u      //光伏逆变器的功率因数数据块：总、A、B、C相功率因数 X.XXX  
#define Equ_AllABC                                 0x02E60F00u      //光伏逆变器的所有变量数据块
#define MABC                                       0x04E60000u      //有效下挂光伏逆变器数量M(M<=12)，协议转换单元Ⅱ型按顺序对应协议转换单元Ⅱ型逻辑地址（01、02、03...）   
#define Equ_Rated_Pow                              0x04E60100u      //光伏逆变器的额定有功功率:XXXX.XXXX
#define Equ_Rated_RePow                            0x04E60200u      //光伏逆变器的额定无功功率
#define Equ_OutType                                0x04E60300u      //光伏逆变器的输出类型
#define Equ_RunStatus                              0x04E60400u      //光伏逆变器的运行状态（0为开机，1为关机）
#define Equ_PowAdjust                              0x04E60500u      //光伏逆变器的有功功率调节
#define Equ_RePowAdjust                            0x04E60600u      //光伏逆变器的无功功率调节 XXXX.XXXX
#define Equ_PowFacAdjust                           0x04E60700u      //光伏逆变器的功率因数调节
#define Equ_PowPerAdjust                           0x04E60800u      //光伏逆变器的有功功率百分比调节 XX.X%
#define Equ_RePowPerAdjust                         0x04E60900u      //光伏逆变器的无功功率百分比调节
#define Equ_DayPowGeneration                       0x04E60A00u      //光伏逆变器的日发电量
#define Equ_ActPowPerAdjust                        0x04E60B00u      //光伏逆变器的有功功率时段调节数据块
#define Equ_ActPowPerAdjustBlock                   0x04E60C00u      //光伏逆变器的有功功率百分比调节数据块
#define Equ_CommAbnormalTriggerThreshold           0x04E63001u      //光伏逆变器通信异常事件触发阈值
#define Equ_VolLimitTriggerThreshold               0x04E63002u      //电压越限事件触发阈值
#define Equ_SwitchConlEventTotalCount              0x03E60000u      //光伏逆变器的开关机控制事件总次数
#define Equ_SwitchConlEventRecord                  0x03E60100u      //光伏逆变器的开关机控制事件数据块（1-50次）
#define Equ_ActPowConlEventTotalCount              0x03E60200u      //光伏逆变器的有功功率控制事件总次数
#define Equ_ActPowConlEventRecord                  0x03E60300u      //光伏逆变器的有功功率控制事件数据块（1-50次）
#define Equ_ReActPowConlEventTotalCount            0x03E60400u      //光伏逆变器的无功功率控制事件总次数
#define Equ_ReActPowConlEventRecord                0x03E60500u      //光伏逆变器的无功功率控制事件数据块（1-50次）
#define Equ_PowFactorConlEventTotalCount           0x03E60600u      //光伏逆变器的功率因数控制事件总次数
#define Equ_PowFactorConlEventRecord               0x03E60700u      //光伏逆变器的功率因数控制事件数据块（1-50次）
#define Equ_ActPowPeriodConlEventTotalCount        0x03E60800u      //光伏逆变器的有功功率时段控制事件总次数
#define Equ_ActPowPeriodConlEventRecord            0x03E60900u      //光伏逆变器的有功功率时段控制事件数据块（1-50次）
#define VoltageLimitEventTotalCount                0x03E61100u      //电压越限事件总次数
#define VoltageLimitEventRecord                    0x03E61100u      //电压越限事件记录  （1-50次）
#define Equ_CommAbnormalEventTotalCount            0x03E61200u      //光伏逆变器的通信异常事件总次数
#define Equ_CommAbnormalEventRecord                0x03E61300u      //光伏逆变器的通信异常事件记录1-50次）
#endif
