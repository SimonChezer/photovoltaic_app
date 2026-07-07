/**
 ******************************************************************************
 * @file    Photovoltaic.c
 * @brief   光伏协议转换核心 — North3 业务指令分发与数据处理
 *
 * @details
 * ## 消息队列
 *   双向均使用 Common_MsgList 封装接口：
 *   - Common_MsgList_Receive: 北向→PV，biz_cmd 已由北向设置
 *   - Common_MsgList_Send:    PV→北向，业务处理完后 data_len/data[] 被更新回传
 *
 * ## 结构
 *   1. 任务定义
 *   2. 逆变器数据缓存 (g_inv_data)
 *   3. Biz 指令分发 (pv_north3_biz_dispatch)
 *   4. Demo 自发自收 (由 PV_DEMO_ENABLE 宏控制)
 *   5. 任务主循环
 *
 * ## Demo 自发自收
 *   #define PV_DEMO_ENABLE  1 开启, 0 关闭.
 *   开启后: 超时 3 秒无真实消息 → pv_demo_send_request() 构造请求
 *   → pv_north3_biz_dispatch() 分发 → 打印 → Common_MsgList_Send 应答.
 ******************************************************************************
 */

#include "main.h"
#include "Photovoltaic.h"
#include "Photovoltaic_DataDef.h"
#include "pv_south.h"
#include "CommonUnits/Com_MsgList.h"
#include <string.h>

/* ============================================================================
 *  Demo 自发自收开关
 *
 *  1 → 启用 Demo（上电无真实消息时自动触发自发自收闭环验证）
 *  0 → 关闭 Demo（正式测试 / 部署时使用）
 * ============================================================================ */
#define PV_DEMO_ENABLE  0

/* ============================================================================
 *  任务定义
 * ============================================================================ */

Os_Task_t PhotovoltaicHandle;

#define TASK_PHOTOVOLTAIC_STK_DEPTH (2 * 1024)

void Task_Photovoltaic_Func(void *pvParameters);
DEF_ONE_TASK(Task_Photovoltaic, Task_Photovoltaic_Func,
             TASK_PHOTOVOLTAIC_STK_DEPTH, INOS_MIN_PRIO, 0);

/**
 * @brief  创建光伏处理任务
 * @return 任务句柄
 */
Os_Task_t init_Task_Photovoltaic(void)
{
    PhotovoltaicHandle = CREATE_ONE_TASK(Task_Photovoltaic);
    return PhotovoltaicHandle;
}


/* ============================================================================
 *  逆变器数据
 *
 *  Demo 阶段由 pv_inv_data_init() 填充模拟值。
 *  实际部署后由 SouthManage 通过 RS485/CAN 采集更新，
 *  Photovoltaic 任务每轮循环从 PvSouth_GetInverterDataRW() 同步。
 * ============================================================================ */

/** 当前逆变器实时数据缓存（由 SouthManage 采集填充，全局可见，Debug 窗口可实时查看） */
PvInverterData_t g_inv_data;


/* ============================================================================
 *  Biz 指令分发
 *
 *  北向发来的 PV_NORTH3_BIZ_REQ_MSG 中 biz_cmd 已设置好，
 *  本模块只做 switch 分发：读 → 从 g_inv_data 取数据，写 → 解析 data[]。
 *
 *  数据格式：按 645 协议要求，数值类字段使用 BCD 码（低字节在前）写入 resp->data[]。
 *  例如电压 220.0V (raw=2200) → BCD 字节 {0x00, 0x22}。
 * ============================================================================ */

static const char *biz_cmd_name(PV_NORTH3_BIZ_CMD_E cmd);

/*
 * BCD 编解码辅助函数
 * 将内部原始数值（raw integer）与 645 协议 BCD 字节流互转。
 * 645 数据域中多字节数值约定：低字节在前（LSB first），每字节内高半字节是十位、低半字节是个位。
 */

/** 写 uint16 为 2 字节 BCD（低字节在前） */
static void pv_put_bcd16(uint8 *buf, uint16 raw)
{
    buf[0] = (uint8)(((raw / 10)   % 10) << 4 |  (raw % 10));
    buf[1] = (uint8)(((raw / 1000) % 10) << 4 | ((raw / 100) % 10));
}

/** 写 uint32 为 4 字节 BCD（低字节在前） */
static void pv_put_bcd32(uint8 *buf, uint32 raw)
{
    buf[0] = (uint8)(((raw / 10)      % 10) << 4 |  (raw % 10));
    buf[1] = (uint8)(((raw / 1000)    % 10) << 4 | ((raw / 100)     % 10));
    buf[2] = (uint8)(((raw / 100000)  % 10) << 4 | ((raw / 10000)   % 10));
    buf[3] = (uint8)(((raw / 10000000) % 10) << 4 | ((raw / 1000000) % 10));
}

/** 写 uint32 为 3 字节 BCD（低字节在前） */
static void pv_put_bcd24(uint8 *buf, uint32 raw)
{
    buf[0] = (uint8)(((raw / 10)    % 10) << 4 |  (raw % 10));
    buf[1] = (uint8)(((raw / 1000)  % 10) << 4 | ((raw / 100)   % 10));
    buf[2] = (uint8)(((raw / 100000) % 10) << 4 | ((raw / 10000) % 10));
}

/** 读 2 字节 BCD（低字节在前）还原为 uint16 */
static uint16 pv_get_bcd16(const uint8 *buf)
{
    return ((buf[1] >> 4) & 0xF) * 1000 + (buf[1] & 0xF) * 100 +
           ((buf[0] >> 4) & 0xF) * 10   + (buf[0] & 0xF);
}

/** 读 4 字节 BCD（低字节在前）还原为 uint32 */
static uint32 pv_get_bcd32(const uint8 *buf)
{
    return ((buf[3] >> 4) & 0xF) * 10000000u + (buf[3] & 0xF) * 1000000u +
           ((buf[2] >> 4) & 0xF) * 100000u   + (buf[2] & 0xF) * 10000u +
           ((buf[1] >> 4) & 0xF) * 1000u     + (buf[1] & 0xF) * 100u +
           ((buf[0] >> 4) & 0xF) * 10u       + (buf[0] & 0xF);
}

/** 读 3 字节 BCD（低字节在前）还原为 uint32 */
static uint32 pv_get_bcd24(const uint8 *buf)
{
    return ((buf[2] >> 4) & 0xF) * 100000u + (buf[2] & 0xF) * 10000u +
           ((buf[1] >> 4) & 0xF) * 1000u   + (buf[1] & 0xF) * 100u +
           ((buf[0] >> 4) & 0xF) * 10u     + (buf[0] & 0xF);
}

/* South 未采集字段常为 0xFF 填充值，这里统一归零避免编码成异常 BCD。 */
static uint16 pv_sanitize_u16(uint16 v)
{
    return (v == 0xFFFFu) ? 0u : v;
}

static uint32 pv_sanitize_u32(uint32 v)
{
    if ((v == 0xFFFFFFFFu) || (v == 0x0000FFFFu))
    {
        return 0u;
    }
    return v;
}

static int16 pv_sanitize_s16(int16 v)
{
    return (v == -1) ? 0 : v;
}

static int32 pv_sanitize_s32(int32 v)
{
    return (v == -1) ? 0 : v;
}

/**
 * @brief  打印 PV_NORTH3_BIZ_MSG 全部字段（Hex 方式，方便人眼查看）
 * @param label  标签（REQ / RESP）
 * @param msg    消息指针
 */
static void pv_dump_biz_msg(const char *label, const PV_NORTH3_BIZ_MSG *msg)
{
    uint16_t i;
    uint16_t line;
    uint16_t dump_len = msg->data_len;
    uint16_t lines;

    if (dump_len > PV_NORTH3_MAX_PAYLOAD_LEN)
        dump_len = PV_NORTH3_MAX_PAYLOAD_LEN;

    Inos_Print("PV: [DUMP] ====== %s ======", label);
    Inos_Print("PV: [DUMP]   msg_seq  = %d",   msg->msg_seq);
    Inos_Print("PV: [DUMP]   dev_no   = %d (0x%02X)", msg->dev_no, msg->dev_no);
    Inos_Print("PV: [DUMP]   biz_cmd  = %s (%d)", biz_cmd_name(msg->biz_cmd), msg->biz_cmd);
    Inos_Print("PV: [DUMP]   result   = %d",   msg->result);
    Inos_Print("PV: [DUMP]   err_code = 0x%02X", msg->err_code);
    Inos_Print("PV: [DUMP]   data_len = %d",   dump_len);
    Inos_Print("PV: [DUMP]   --------------------------");

    if (dump_len == 0)
    {
        Inos_Print("PV: [DUMP]   data[] = (empty)");
    }
    else
    {
        /* 每行打印 8 字节，格式: data[00~07]= XX XX XX XX XX XX XX XX */
        lines = (dump_len + 7) / 8;
        for (line = 0; line < lines; line++)
        {
            uint16_t off = line * 8;
            uint8_t n = (dump_len - off < 8) ? (dump_len - off) : 8;

            if (n >= 8)
            {
                Inos_Print("PV: [DUMP]   data[%02d~%02d]= %02X %02X %02X %02X  %02X %02X %02X %02X",
                           off, off + 7,
                           msg->data[off + 0], msg->data[off + 1],
                           msg->data[off + 2], msg->data[off + 3],
                           msg->data[off + 4], msg->data[off + 5],
                           msg->data[off + 6], msg->data[off + 7]);
            }
            else if (n == 4)
            {
                Inos_Print("PV: [DUMP]   data[%02d~%02d]= %02X %02X %02X %02X",
                           off, off + 3,
                           msg->data[off + 0], msg->data[off + 1],
                           msg->data[off + 2], msg->data[off + 3]);
            }
            else if (n == 2)
            {
                Inos_Print("PV: [DUMP]   data[%02d~%02d]= %02X %02X",
                           off, off + 1,
                           msg->data[off + 0], msg->data[off + 1]);
            }
            else
            {
                /* n=1,3,5,6,7: 逐字节打 */
                uint8_t j;
                for (j = 0; j < n; j++)
                {
                    Inos_Print("PV: [DUMP]   data[%02d]= %02X",
                               off + j, msg->data[off + j]);
                }
            }
        }
    }

    Inos_Print("PV: [DUMP] ====== %s END ======", label);
}

/**
 * @brief  获取 biz_cmd 名称字符串
 * @param cmd  业务指令枚举值
 * @return 名称字符串（日志用）
 */
static const char *biz_cmd_name(PV_NORTH3_BIZ_CMD_E cmd)
{
    switch (cmd)
    {
        case PV_BIZ_CMD_GET_VOL_ABC:       return "GET_VOL_ABC";
        case PV_BIZ_CMD_GET_CUR_ABC:       return "GET_CUR_ABC";
        case PV_BIZ_CMD_GET_POW_ABC:       return "GET_POW_ABC";
        case PV_BIZ_CMD_GET_REPOW_ABC:     return "GET_REPOW_ABC";
        case PV_BIZ_CMD_GET_POWFAC_ABC:    return "GET_POWFAC_ABC";
        case PV_BIZ_CMD_GET_ALL_ABC:       return "GET_ALL_ABC";
        case PV_BIZ_CMD_GET_M:             return "GET_M";
        case PV_BIZ_CMD_SET_M:             return "SET_M";
        case PV_BIZ_CMD_GET_RATED_POW:     return "GET_RATED_POW";
        case PV_BIZ_CMD_GET_OUT_TYPE:      return "GET_OUT_TYPE";
        case PV_BIZ_CMD_GET_RUN_STATUS:    return "GET_RUN_STATUS";
        case PV_BIZ_CMD_SET_RUN_STATUS:    return "SET_RUN_STATUS";
        case PV_BIZ_CMD_GET_POW:           return "GET_POW";
        case PV_BIZ_CMD_SET_POW:           return "SET_POW";
        case PV_BIZ_CMD_GET_POW_PERCENT:   return "GET_POW_PERCENT";
        case PV_BIZ_CMD_GET_DAY_POWER:     return "GET_DAY_POWER";
        default:                           return "UNKNOWN";
    }
}

/**
 * @brief  打印应答数据摘要
 *
 * 按 biz_cmd 类型解析 data[] 并打印全部字段的实际值。
 *
 * @param resp  应答消息
 */
static void pv_print_resp_summary(const PV_NORTH3_BIZ_RESP_MSG *resp)
{
    uint16_t len = resp->data_len;

    Inos_Print("PV: <<< RESP ==========================================");
    Inos_Print("PV:   msg_seq =%d  dev_no=%d  cmd=%s(%d)  data_len=%d",
               resp->msg_seq, resp->dev_no,
               biz_cmd_name(resp->biz_cmd), resp->biz_cmd, len);

    /* ---- Hex 前 16 字节 ---- */
    if (len >= 1) {
        uint8_t n8 = (len < 8) ? len : 8;
        Inos_Print("PV:   data[0~%d]= %02X %02X %02X %02X %02X %02X %02X %02X",
                   n8 - 1,
                   resp->data[0], resp->data[1], resp->data[2], resp->data[3],
                   resp->data[4], resp->data[5], resp->data[6], resp->data[7]);
    }
    if (len >= 9) {
        uint8_t n16 = (len < 16) ? len : 16;
        Inos_Print("PV:   data[8~%d]= %02X %02X %02X %02X %02X %02X %02X %02X",
                   n16 - 1,
                   resp->data[8], resp->data[9], resp->data[10], resp->data[11],
                   resp->data[12], resp->data[13], resp->data[14], resp->data[15]);
    }
    if (len > 16) {
        Inos_Print("PV:   ... (%d bytes total, first 16 shown above)", len);
    }

    /* ---- 按 cmd 类型解析实际值 ---- */
    switch (resp->biz_cmd)
    {
        case PV_BIZ_CMD_GET_VOL_ABC:
            if (len >= 6) {
                uint16 vc = pv_get_bcd16(resp->data + 0);
                uint16 vb = pv_get_bcd16(resp->data + 2);
                uint16 va = pv_get_bcd16(resp->data + 4);
                Inos_Print("PV:   => Va= %d.%dV  Vb= %d.%dV  Vc= %d.%dV",
                           va/10, va%10, vb/10, vb%10, vc/10, vc%10);
            }
            break;

        case PV_BIZ_CMD_GET_CUR_ABC:
            if (len >= 9) {
                uint32 ic = pv_get_bcd24(resp->data + 0);
                uint32 ib = pv_get_bcd24(resp->data + 3);
                uint32 ia = pv_get_bcd24(resp->data + 6);
                Inos_Print("PV:   => Ia= %d.%02dA  Ib= %d.%02dA  Ic= %d.%02dA",
                           ia/100, ia%100, ib/100, ib%100, ic/100, ic%100);
            }
            break;

        case PV_BIZ_CMD_GET_POW_ABC:
            if (len >= 16) {
                uint32 pc = pv_get_bcd32(resp->data + 0);
                uint32 pb = pv_get_bcd32(resp->data + 4);
                uint32 pa = pv_get_bcd32(resp->data + 8);
                uint32 pt = pv_get_bcd32(resp->data + 12);
                Inos_Print("PV:   => P_total=%dW  Pa=%dW  Pb=%dW  Pc=%dW",
                           pt, pa, pb, pc);
            }
            break;

        case PV_BIZ_CMD_GET_REPOW_ABC:
            if (len >= 16) {
                uint32 qc = pv_get_bcd32(resp->data + 0);
                uint32 qb = pv_get_bcd32(resp->data + 4);
                uint32 qa = pv_get_bcd32(resp->data + 8);
                uint32 qt = pv_get_bcd32(resp->data + 12);
                Inos_Print("PV:   => Q_total=%dvar  Qa=%dvar  Qb=%dvar  Qc=%dvar",
                           qt, qa, qb, qc);
            }
            break;

        case PV_BIZ_CMD_GET_POWFAC_ABC:
            if (len >= 8) {
                uint16 pfc = pv_get_bcd16(resp->data + 0);
                uint16 pfb = pv_get_bcd16(resp->data + 2);
                uint16 pfa = pv_get_bcd16(resp->data + 4);
                uint16 pft = pv_get_bcd16(resp->data + 6);
                Inos_Print("PV:   => PF_total=0.%03d  PFa=0.%03d  PFb=0.%03d  PFc=0.%03d",
                           pft, pfa, pfb, pfc);
            }
            break;

        case PV_BIZ_CMD_GET_ALL_ABC:
            if (len >= 55) {
                uint16 va  = pv_get_bcd16(resp->data + 4);
                uint32 ia  = pv_get_bcd24(resp->data + 12);
                uint32 p   = pv_get_bcd32(resp->data + 27);
                uint16 pf  = pv_get_bcd16(resp->data + 53);
                Inos_Print("PV:   => Va=%d.%dV  Ia=%d.%02dA  P=%dW  PF=0.%03d",
                           va/10, va%10, ia/100, ia%100, p, pf);
            }
            break;

        case PV_BIZ_CMD_GET_RUN_STATUS:
            if (len >= 1)
                Inos_Print("PV:   => run_status=%d (%s)",
                           resp->data[0], resp->data[0]==0 ? "ON" : "OFF");
            break;

        case PV_BIZ_CMD_GET_RATED_POW:
            if (len >= 4)
                Inos_Print("PV:   => rated_power=%d W", pv_get_bcd32(resp->data));
            break;

        case PV_BIZ_CMD_GET_RATED_REPOW:
            if (len >= 4)
                Inos_Print("PV:   => rated_reactive_power=%d var", pv_get_bcd32(resp->data));
            break;

        case PV_BIZ_CMD_GET_OUT_TYPE:
            if (len >= 1)
                Inos_Print("PV:   => output_type=%d (%s)",
                           resp->data[0], resp->data[0]==0 ? "SinglePhase" : "ThreePhase");
            break;

        case PV_BIZ_CMD_GET_M:
            if (len >= 1)
                Inos_Print("PV:   => inverter_count=%d", resp->data[0]);
            break;

        case PV_BIZ_CMD_GET_POW:
            if (len >= 4)
                Inos_Print("PV:   => active_power_set=%d W", pv_get_bcd32(resp->data));
            break;

        case PV_BIZ_CMD_GET_REPOW:
            if (len >= 4)
                Inos_Print("PV:   => reactive_power_set=%d var", pv_get_bcd32(resp->data));
            break;

        case PV_BIZ_CMD_GET_POWFAC:
            if (len >= 2)
                Inos_Print("PV:   => power_factor_set=0.%03d", pv_get_bcd16(resp->data));
            break;

        case PV_BIZ_CMD_GET_POW_PERCENT:
            if (len >= 2) {
                uint16_t v = pv_get_bcd16(resp->data);
                Inos_Print("PV:   => active_power_percent=%d.%d%%", v/10, v%10);
            }
            break;

        case PV_BIZ_CMD_GET_REPOW_PERCENT:
            if (len >= 2) {
                uint16_t v = pv_get_bcd16(resp->data);
                Inos_Print("PV:   => reactive_power_percent=%d.%d%%", v/10, v%10);
            }
            break;

        case PV_BIZ_CMD_GET_DAY_POWER:
            if (len >= 4) {
                uint32_t v = pv_get_bcd32(resp->data);
                Inos_Print("PV:   => daily_generation=%d.%02d kWh", v/100, v%100);
            }
            break;

        case PV_BIZ_CMD_GET_ACT_POW_PERIOD:
            if (len >= 16)
                Inos_Print("PV:   => timeslot_active_power block (%d bytes)", len);
            break;

        case PV_BIZ_CMD_GET_ACT_POW_PERCENT_BLOCK:
            if (len >= 12)
                Inos_Print("PV:   => timeslot_percent block (%d bytes)", len);
            break;

        case PV_BIZ_CMD_GET_COMM_ABNORMAL_THRESHOLD:
            if (len >= 9)
                Inos_Print("PV:   => comm_abnormal_threshold (%d bytes)", len);
            break;

        case PV_BIZ_CMD_GET_VOL_LIMIT_THRESHOLD:
            if (len >= 5)
                Inos_Print("PV:   => voltage_limit_threshold (%d bytes)", len);
            break;

        case PV_BIZ_CMD_SET_M:
        case PV_BIZ_CMD_SET_RUN_STATUS:
        case PV_BIZ_CMD_SET_POW:
        case PV_BIZ_CMD_SET_REPOW:
        case PV_BIZ_CMD_SET_POWFAC:
        case PV_BIZ_CMD_SET_POW_PERCENT:
        case PV_BIZ_CMD_SET_REPOW_PERCENT:
        case PV_BIZ_CMD_SET_ACT_POW_PERIOD:
        case PV_BIZ_CMD_SET_ACT_POW_PERCENT_BLOCK:
        case PV_BIZ_CMD_SET_COMM_ABNORMAL_THRESHOLD:
        case PV_BIZ_CMD_SET_VOL_LIMIT_THRESHOLD:
            Inos_Print("PV:   => SET OK (data_len=%d)", len);
            break;

        case PV_BIZ_CMD_GET_SWITCH_EVENT_COUNT:
        case PV_BIZ_CMD_GET_ACT_POW_EVENT_COUNT:
        case PV_BIZ_CMD_GET_REACT_POW_EVENT_COUNT:
        case PV_BIZ_CMD_GET_POW_FACTOR_EVENT_COUNT:
        case PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_COUNT:
        case PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_COUNT:
        case PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_COUNT:
            if (len >= 3)
                Inos_Print("PV:   => event_count = %d", resp->data[0]
                           | ((uint16_t)resp->data[1] << 8)
                           | ((uint32_t)resp->data[2] << 16));
            break;

        case PV_BIZ_CMD_GET_SWITCH_EVENT_RECORD:
        case PV_BIZ_CMD_GET_ACT_POW_EVENT_RECORD:
        case PV_BIZ_CMD_GET_REACT_POW_EVENT_RECORD:
        case PV_BIZ_CMD_GET_POW_FACTOR_EVENT_RECORD:
        case PV_BIZ_CMD_GET_ACT_POW_PERIOD_EVENT_RECORD:
        case PV_BIZ_CMD_GET_VOL_LIMIT_EVENT_RECORD:
        case PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_RECORD:
            Inos_Print("PV:   => event_record (%d bytes, all zeros in demo)", len);
            break;

        default:
            Inos_Print("PV:   => (unknown cmd, raw data %d bytes)", len);
            break;
    }
    Inos_Print("PV: <<< RESP END ======================================");
}

/**
 * @brief  核心业务分发
 *
 * 北向已将 645 帧转为 biz_cmd 并填入 PV_NORTH3_BIZ_REQ_MSG，
 * 本函数按 biz_cmd 分发：
 * - 读：从 g_inv_data（由 PvSouth_GetInverterDataRW 实时同步）取数据
 * - 写：从 req->data[] 取参数
 *
 * dev_no 仅做合法性校验；实际逆变器切换由 SouthManage 层通过 PvSouth_SetDevAddr 完成。
 *
 * @param req   北向业务请求消息 (biz_cmd 已设置)
 * @param resp  业务应答消息 (调用者提供缓冲区，由本函数填充 data_len + data[])
 */
void pv_north3_biz_dispatch(const PV_NORTH3_BIZ_REQ_MSG *req,
                            PV_NORTH3_BIZ_RESP_MSG *resp)
{
    PV_NORTH3_BIZ_CMD_E cmd = req->biz_cmd;
    PvInverterData_t *inv = &g_inv_data;
    uint16 v_a, v_b, v_c;
    uint32 i_a, i_b, i_c;
    int32 p_total, p_a, p_b, p_c;
    int32 q_total, q_a, q_b, q_c;
    int16 pf_total, pf_a, pf_b, pf_c;

    /* 初始化应答：拷贝请求头字段，后续只改 data_len 和 data[] */
    memset(resp, 0, sizeof(PV_NORTH3_BIZ_RESP_MSG));
    resp->msg_seq = req->msg_seq;
    resp->dev_no  = req->dev_no;
    resp->biz_cmd = cmd;

    v_a = pv_sanitize_u16(inv->uPhaseA);
    v_b = pv_sanitize_u16(inv->uPhaseB);
    v_c = pv_sanitize_u16(inv->uPhaseC);

    i_a = pv_sanitize_u32((uint32)inv->iPhaseA);
    i_b = pv_sanitize_u32((uint32)inv->iPhaseB);
    i_c = pv_sanitize_u32((uint32)inv->iPhaseC);

    p_total = pv_sanitize_s32(inv->totalActivePower);
    p_a = pv_sanitize_s32((inv->activePowerA == -1) ? p_total : inv->activePowerA);
    p_b = pv_sanitize_s32((inv->activePowerB == -1) ? p_total : inv->activePowerB);
    p_c = pv_sanitize_s32((inv->activePowerC == -1) ? p_total : inv->activePowerC);

    q_total = pv_sanitize_s32(inv->totalReactivePower);
    q_a = pv_sanitize_s32((inv->reactivePowerA == -1) ? q_total : inv->reactivePowerA);
    q_b = pv_sanitize_s32((inv->reactivePowerB == -1) ? q_total : inv->reactivePowerB);
    q_c = pv_sanitize_s32((inv->reactivePowerC == -1) ? q_total : inv->reactivePowerC);

    pf_total = pv_sanitize_s16(inv->totalPowerFactor);
    pf_a = pv_sanitize_s16((inv->powerFactorA == -1) ? pf_total : inv->powerFactorA);
    pf_b = pv_sanitize_s16((inv->powerFactorB == -1) ? pf_total : inv->powerFactorB);
    pf_c = pv_sanitize_s16((inv->powerFactorC == -1) ? pf_total : inv->powerFactorC);

    /* dev_no 合法性校验（全局指令如 GET_M/SET_M 不受 dev_no 限制） */
    {
        uint8_t dv = req->dev_no;
        if (cmd != PV_BIZ_CMD_GET_M && cmd != PV_BIZ_CMD_SET_M)
        {
            if (dv == PV_NORTH3_DEV_ALL)
            {
                resp->biz_cmd = PV_BIZ_CMD_NONE;
                Inos_Print("PV: dev_no=0xFF (all) not supported");
                return;
            }
            if (dv < PV_NORTH3_DEV_MIN || dv > PV_NORTH3_DEV_MAX)
            {
                resp->biz_cmd = PV_BIZ_CMD_NONE;
                Inos_Print("PV: invalid dev_no=%d", dv);
                return;
            }
        }
    }

    switch (cmd)
    {
        /* ---- 变量类：读实时数据 ---- */

        case PV_BIZ_CMD_GET_VOL_ABC:
        {
            pv_put_bcd16(resp->data + 0, v_c);
            pv_put_bcd16(resp->data + 2, v_b);
            pv_put_bcd16(resp->data + 4, v_a);
            resp->data_len = 6;
            break;
        }

        case PV_BIZ_CMD_GET_CUR_ABC:
        {
            pv_put_bcd24(resp->data + 0, i_c);
            pv_put_bcd24(resp->data + 3, i_b);
            pv_put_bcd24(resp->data + 6, i_a);
            resp->data_len = 9;
            break;
        }

        case PV_BIZ_CMD_GET_POW_ABC:
        {
            pv_put_bcd32(resp->data + 0,  (uint32)p_c);
            pv_put_bcd32(resp->data + 4,  (uint32)p_b);
            pv_put_bcd32(resp->data + 8,  (uint32)p_a);
            pv_put_bcd32(resp->data + 12, (uint32)p_total);
            resp->data_len = 16;
            break;
        }

        case PV_BIZ_CMD_GET_REPOW_ABC:
        {
            pv_put_bcd32(resp->data + 0,  (uint32)q_c);
            pv_put_bcd32(resp->data + 4,  (uint32)q_b);
            pv_put_bcd32(resp->data + 8,  (uint32)q_a);
            pv_put_bcd32(resp->data + 12, (uint32)q_total);
            resp->data_len = 16;
            break;
        }

        case PV_BIZ_CMD_GET_POWFAC_ABC:
        {
            pv_put_bcd16(resp->data + 0, (uint16)pf_c);
            pv_put_bcd16(resp->data + 2, (uint16)pf_b);
            pv_put_bcd16(resp->data + 4, (uint16)pf_a);
            pv_put_bcd16(resp->data + 6, (uint16)pf_total);
            resp->data_len = 8;
            break;
        }

        case PV_BIZ_CMD_GET_ALL_ABC:
        {
            uint8 *p = resp->data;
            /* 按现场工具校验顺序：C, B, A */
            pv_put_bcd16(p + 0,  v_c);
            pv_put_bcd16(p + 2,  v_b);
            pv_put_bcd16(p + 4,  v_a);
            pv_put_bcd24(p + 6,  i_c);
            pv_put_bcd24(p + 9,  i_b);
            pv_put_bcd24(p + 12, i_a);
            /* 有功/无功/功率因数按 C, B, A, Total */
            pv_put_bcd32(p + 15, (uint32)p_c);
            pv_put_bcd32(p + 19, (uint32)p_b);
            pv_put_bcd32(p + 23, (uint32)p_a);
            pv_put_bcd32(p + 27, (uint32)p_total);
            pv_put_bcd32(p + 31, (uint32)q_c);
            pv_put_bcd32(p + 35, (uint32)q_b);
            pv_put_bcd32(p + 39, (uint32)q_a);
            pv_put_bcd32(p + 43, (uint32)q_total);
            pv_put_bcd16(p + 47, (uint16)pf_c);
            pv_put_bcd16(p + 49, (uint16)pf_b);
            pv_put_bcd16(p + 51, (uint16)pf_a);
            pv_put_bcd16(p + 53, (uint16)pf_total);
            resp->data_len = 55;
            break;
        }

        /* ---- 参数类：读配置（Demo 返回固定值） ---- */

        case PV_BIZ_CMD_GET_RUN_STATUS:
            resp->data[0] = 0;
            resp->data_len = 1;
            break;

        case PV_BIZ_CMD_GET_RATED_POW:
            pv_put_bcd32(resp->data, 5000);
            resp->data_len = 4;
            break;

        case PV_BIZ_CMD_GET_OUT_TYPE:
            resp->data[0] = 1;
            resp->data_len = 1;
            break;

        case PV_BIZ_CMD_GET_M:
        {
            uint8_t M = PV_INV_MAX;  /* 有效下挂逆变器数量 M ≤ 12 */
            uint8_t i;
            uint8_t *p = resp->data;

            /* count = 有效下挂数量 M */
            p[0] = M;

            /* M 个通信地址（按逻辑地址 01/02/... 顺序，各 6 字节）：
             *   第 1 台 = 01 00 00 00 00 00
             *   其余   = FF FF FF FF FF FF（默认未配置） */
            {
                uint8_t *ca = p + 1;                /* 跳过 count */
                memset(ca, 0xFF, M * 6);            /* 全部默认 FF */
                ca[0] = 0x01;                       /* 第 1 台首字节 = 01 */
                memset(ca + 1, 0x00, 5);            /* 第 1 台后 5 字节清零 */
            }

            resp->data_len = 1 + M * 6;  /* 1 + 6*M */
            break;
        }

        case PV_BIZ_CMD_GET_POW:
            pv_put_bcd32(resp->data, 0);
            resp->data_len = 4;
            break;

        case PV_BIZ_CMD_GET_POW_PERCENT:
            pv_put_bcd16(resp->data, 1000);
            resp->data_len = 2;
            break;

        case PV_BIZ_CMD_GET_DAY_POWER:
            pv_put_bcd32(resp->data, 12345);
            resp->data_len = 4;
            break;

        case PV_BIZ_CMD_GET_COMM_ABNORMAL_THRESHOLD:
            memset(resp->data, 0, 9);
            resp->data_len = 9;
            break;

        case PV_BIZ_CMD_GET_VOL_LIMIT_THRESHOLD:
            memset(resp->data, 0, 5);
            resp->data_len = 5;
            break;

        /* ---- 参数类：写配置 ---- */

        case PV_BIZ_CMD_SET_M:
        {
            uint8_t i;
            uint8_t count = (req->data_len >= 1) ? req->data[0] : 0;

            resp->result = 1;  /* 写命令：成功 */

            Inos_Print("PV: SET_M: count=%d, data_len=%d", count, req->data_len);

            if (count > PV_INV_MAX)
                count = PV_INV_MAX;

            /* 打印 count 个通信地址（按逻辑地址 01/02/... 顺序，各 6 字节） */
            {
                for (i = 0; i < count; i++) {
                    uint16_t off = 1 + (uint16_t)i * 6;  /* 跳过 count */
                    if (req->data_len >= off + 6) {
                        Inos_Print("PV: SET_M: comm[%d]=%02X%02X%02X%02X%02X%02X",
                                   i,
                                   req->data[off + 0], req->data[off + 1],
                                   req->data[off + 2], req->data[off + 3],
                                   req->data[off + 4], req->data[off + 5]);
                    }
                }
            }

            Inos_Print("PV: SET_M: OK");
            resp->data_len = 0;
            break;
        }

        case PV_BIZ_CMD_SET_RUN_STATUS:
            if (req->data_len >= 1)
                Inos_Print("PV: SET_RUN_STATUS dev=%d val=%d",
                           req->dev_no, req->data[0]);
            resp->result   = 1;
            resp->data_len = 0;
            break;

        case PV_BIZ_CMD_SET_POW:
        case PV_BIZ_CMD_SET_REPOW:
        case PV_BIZ_CMD_SET_POWFAC:
        case PV_BIZ_CMD_SET_POW_PERCENT:
        case PV_BIZ_CMD_SET_REPOW_PERCENT:
        case PV_BIZ_CMD_SET_ACT_POW_PERIOD:
        case PV_BIZ_CMD_SET_ACT_POW_PERCENT_BLOCK:
        case PV_BIZ_CMD_SET_COMM_ABNORMAL_THRESHOLD:
        case PV_BIZ_CMD_SET_VOL_LIMIT_THRESHOLD:
            Inos_Print("PV: SET cmd=%s(%d) dev=%d data_len=%d",
                       biz_cmd_name(cmd), cmd, req->dev_no, req->data_len);
            resp->result   = 1;
            resp->data_len = 0;
            break;

        /* ---- 事件类：Demo 返回空记录 ---- */

        case PV_BIZ_CMD_GET_SWITCH_EVENT_COUNT:
        case PV_BIZ_CMD_GET_ACT_POW_EVENT_COUNT:
        case PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_COUNT:
            memset(resp->data, 0, 3);
            resp->data_len = 3;
            break;

        case PV_BIZ_CMD_GET_SWITCH_EVENT_RECORD:
        case PV_BIZ_CMD_GET_ACT_POW_EVENT_RECORD:
        case PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_RECORD:
            memset(resp->data, 0, 64);
            resp->data_len = 64;
            break;

        /* ---- 未匹配 ---- */

        case PV_BIZ_CMD_NONE:
        default:
            Inos_Print("PV: unknown cmd=%d dev=%d", cmd, req->dev_no);
            resp->biz_cmd = PV_BIZ_CMD_NONE;
            resp->data_len = 0;
            break;
    }
}


#if PV_DEMO_ENABLE
/* ============================================================================
 *  Demo 自发自收
 *
 *  构造 PV_NORTH3_BIZ_REQ_MSG (biz_cmd 直接设置)
 *  → 直接调用 pv_north3_biz_dispatch() 分发处理
 *  → 打印 → Common_MsgList_Send 应答到北向
 * ============================================================================ */

/** Demo 测试条目：biz_cmd + dev_no */
typedef struct {
    PV_NORTH3_BIZ_CMD_E cmd;     /**< 业务指令 */
    uint8_t             dev_no;  /**< 设备号 1~12 */
    const char         *desc;    /**< 描述标签 */
} demo_test_item_t;

/** Demo 测试序列 */
static demo_test_item_t demo_test_list[] = {
    { PV_BIZ_CMD_GET_VOL_ABC,      1, "Inv1 Voltage"        },
    { PV_BIZ_CMD_GET_CUR_ABC,      1, "Inv1 Current"        },
    { PV_BIZ_CMD_GET_POW_ABC,      1, "Inv1 Active Power"   },
    { PV_BIZ_CMD_GET_REPOW_ABC,    2, "Inv2 Reactive Power" },
    { PV_BIZ_CMD_GET_POWFAC_ABC,   3, "Inv3 Power Factor"   },
    { PV_BIZ_CMD_GET_ALL_ABC,      1, "Inv1 All Variables"  },
    { PV_BIZ_CMD_GET_RUN_STATUS,   5, "Inv5 Run Status"     },
    { PV_BIZ_CMD_GET_RATED_POW,    1, "Inv1 Rated Power"    },
    { PV_BIZ_CMD_GET_M,            0, "Whitelist M"         },
    { PV_BIZ_CMD_GET_POW_PERCENT,  3, "Inv3 Power Percent"  },
    { PV_BIZ_CMD_GET_DAY_POWER,    2, "Inv2 Daily Gen"      },
};

#define DEMO_TEST_CNT  (sizeof(demo_test_list) / sizeof(demo_test_list[0]))

/**
 * @brief  Demo：构造 PV_NORTH3_BIZ_REQ_MSG 并直接分发处理
 *
 * 当任务主循环超时无真实消息时调用，形成自发自收闭环。
 * 构造请求 → 业务分发 → 打印应答 → Common_MsgList_Send 发送应答到北向。
 * 同事的 NorthCommu 部署后真实消息持续到达，超时不再触发，自动退出 Demo。
 *
 * @param p_test_idx  当前测试索引（输入输出）
 * @param p_seq       消息序列号（输入输出，递增）
 */
static void pv_demo_send_request(uint8_t *p_test_idx, uint8_t *p_seq)
{
    const demo_test_item_t *item = &demo_test_list[*p_test_idx];
    PV_NORTH3_BIZ_REQ_MSG  req;
    PV_NORTH3_BIZ_RESP_MSG resp;
    uint8_t ret;

    memset(&req, 0, sizeof(req));
    req.msg_seq  = ++(*p_seq);
    req.dev_no   = item->dev_no;
    req.biz_cmd  = item->cmd;
    req.data_len = 0;

    Inos_Print("PV: >>> DEMO [%s] cmd=%s(%d) dev=%d seq=%d",
               item->desc, biz_cmd_name(item->cmd), item->cmd,
               item->dev_no, req.msg_seq);

    /* 直接业务分发（Demo 无需通过消息队列自发自收） */
    pv_north3_biz_dispatch(&req, &resp);
    pv_dump_biz_msg("RESP", (const PV_NORTH3_BIZ_MSG *)&resp);

    if (resp.biz_cmd != PV_BIZ_CMD_NONE && resp.data_len > 0)
    {
        pv_print_resp_summary(&resp);
    }
    else
    {
        Inos_Print("PV: --- NACK (cmd not supported)");
    }

    /* 通过 Common_MsgList 发送应答到北向 */
    ret = Common_MsgList_Send(COM_ID_NORTH,
                              (void *)&resp,
                              sizeof(PV_NORTH3_BIZ_RESP_MSG));
    if (ret == COM_MSG_SUCCESS)
    {
        Inos_Print("PV: >>> DEMO RESP to north OK");
    }
    else
    {
        Inos_Print("PV: >>> DEMO RESP FAIL (status=0x%02X)", ret);
    }

    (*p_test_idx)++;
    if (*p_test_idx >= DEMO_TEST_CNT)
    {
        *p_test_idx = 0;
        Inos_Print("PV: === Demo cycle complete, restarting... ===");
    }
}
#endif /* PV_DEMO_ENABLE */


/* ============================================================================
 *  任务主循环
 *
 *  Common_MsgList_Receive 非阻塞轮询 → 收到则 dispatch+打印+应答
 *  → 每轮同步 PvSouth_GetInverterDataRW() 更新 g_inv_data
 *  → 喂狗 → Inos_Task_DelayMs(100) 防忙等待
 *
 *  Demo 已关闭（PV_DEMO_ENABLE=0），由 SouthManage 通过 Modbus 采集逆变器数据。
 * ============================================================================ */

void Task_Photovoltaic_Func(void *pvParameters)
{
    (void)pvParameters;

    PV_NORTH3_BIZ_REQ_MSG  req;
    PV_NORTH3_BIZ_RESP_MSG resp;
    uint8_t  status;
    uint16_t source_id;
    uint16_t recv_len;
#if PV_DEMO_ENABLE
    uint8_t  demo_idx     = 0;
    uint8_t  seq          = 0;
    uint8_t  demo_printed = 0;
    uint64_t last_demo_ms;

    pv_inv_data_init();
#endif

    Inos_Print("PV_App: Photovoltaic task started (North3 framework)");

    /* 上电初始化逆变器数据全零 */
    memset(&g_inv_data, 0, sizeof(g_inv_data));

#if PV_DEMO_ENABLE
    last_demo_ms = Inos_MsCount_Get();
#endif

    while (1)
    {
        /* 从 SouthManage 中间层同步逆变器实时数据 */
        {
            const PvInverterData_t *pSrc = PvSouth_GetInverterDataRW();
            if (pSrc != NULL)
            {
                memcpy(&g_inv_data, pSrc, sizeof(g_inv_data));
            }
        }

        source_id = 0;
        recv_len  = 0;
        memset(&req, 0, sizeof(req));

        status = Common_MsgList_Receive(&source_id,
                                        (void *)&req,
                                        &recv_len,
                                        sizeof(PV_NORTH3_BIZ_REQ_MSG));

        if (status == COM_MSG_SUCCESS &&
            recv_len == sizeof(PV_NORTH3_BIZ_REQ_MSG))
        {
            Inos_Print("PV: <<< RECV from 0x%04X cmd=%s(%d) dev=%d seq=%d",
                       source_id,
                       biz_cmd_name(req.biz_cmd), req.biz_cmd,
                       req.dev_no, req.msg_seq);
            pv_dump_biz_msg("REQ", (const PV_NORTH3_BIZ_MSG *)&req);

            pv_north3_biz_dispatch(&req, &resp);

            pv_dump_biz_msg("RESP", (const PV_NORTH3_BIZ_MSG *)&resp);

            /* SET 类命令 data_len=0 是合法的成功应答，不是 NACK */
            if (resp.biz_cmd != PV_BIZ_CMD_NONE)
            {
                if (resp.data_len > 0 || resp.result == 1)
                {
                    pv_print_resp_summary(&resp);
                }
                else
                {
                    Inos_Print("PV: --- NACK (cmd not supported)");
                }
            }
            else
            {
                Inos_Print("PV: --- NACK (cmd not supported)");
            }

            /* 通过 Common_MsgList 发送应答到北向 */
            status = Common_MsgList_Send(source_id,
                                         (void *)&resp,
                                         sizeof(PV_NORTH3_BIZ_RESP_MSG));
            if (status == COM_MSG_SUCCESS)
            {
                Inos_Print("PV: >>> RESP to 0x%04X OK", source_id);
            }
            else
            {
                Inos_Print("PV: >>> RESP FAIL (status=0x%02X)", status);
            }

#if PV_DEMO_ENABLE
            /* 收到真实消息，重置 Demo 计时器 */
            last_demo_ms = Inos_MsCount_Get();
#endif
        }
#if PV_DEMO_ENABLE
        else
        {
            /* 超时 3 秒无真实消息 → 触发 Demo 自发自收 */
            uint64_t now = Inos_MsCount_Get();
            if ((now - last_demo_ms) >= 3000)
            {
                if (!demo_printed)
                {
                    Inos_Print("PV: [DEMO] No real messages, "
                               "starting self-send/recv loop...");
                    Inos_Print("PV: [DEMO] %d test items in rotation, "
                               "interval=3s",
                               DEMO_TEST_CNT);
                    demo_printed = 1;
                }
                pv_demo_send_request(&demo_idx, &seq);
                last_demo_ms = now;
            }
        }
#endif

        Inos_Comp_TaskWdt_Reset();
        Inos_App_Event_Proc(&App_Event_Proc);
        Inos_Task_DelayMs(100);   /* 防止忙等待，100ms 轮询间隔 */
    }
}
