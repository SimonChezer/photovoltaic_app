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
#include "SouthManage/pv_south.h"
#include "CommonUnits/Com_MsgList.h"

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
 *  模拟逆变器数据
 *
 *  Demo 阶段硬编码填充。实际部署后由 SouthManage 通过 RS485/CAN 采集更新。
 *  数据格式见 PvInverterData_t (pv_south.h):
 *    - 电压      0.1V   (2200 = 220.0V)
 *    - 电流      0.01A  (500  = 5.00A)
 *    - 功率      1W     (3300 = 3300W)
 *    - 功率因数  ×1000  (950  = 0.950)
 * ============================================================================ */

/** 12 台逆变器实时数据缓存 */
static PvInverterData_t g_inv_data[PV_INV_MAX];

/**
 * @brief  初始化逆变器数据（Demo 模拟值）
 *
 * 无论 Demo 开关状态，始终为 12 台逆变器填充差异化模拟值：
 * 电压 220.0~231.0V，电流 5.00~1.70A，有功 3.3~0.55kW，功率因数 0.950~0.730。
 *
 * 实际部署后由 SouthManage 通过 RS485/CAN 采集更新 g_inv_data。
 */
static void pv_inv_data_init(void)
{
    uint8_t i;
    for (i = 0; i < PV_INV_MAX; i++)
    {
        uint16 base_volt = 2200 + i * 10;
        uint16 base_curr = 500  - i * 30;
        int32  base_pow  = 3300 - i * 250;
        int16  base_pf   = 950  - i * 20;

        g_inv_data[i].uPhaseA = base_volt;
        g_inv_data[i].uPhaseB = base_volt;
        g_inv_data[i].uPhaseC = base_volt;

        g_inv_data[i].iPhaseA = base_curr;
        g_inv_data[i].iPhaseB = base_curr;
        g_inv_data[i].iPhaseC = base_curr;

        g_inv_data[i].totalActivePower = base_pow;
        g_inv_data[i].activePowerA      = base_pow / 3;
        g_inv_data[i].activePowerB      = base_pow / 3;
        g_inv_data[i].activePowerC      = base_pow - base_pow / 3 * 2;

        g_inv_data[i].totalReactivePower = base_pow / 6;
        g_inv_data[i].reactivePowerA      = base_pow / 18;
        g_inv_data[i].reactivePowerB      = base_pow / 18;
        g_inv_data[i].reactivePowerC      = base_pow / 18;

        g_inv_data[i].totalPowerFactor = base_pf;
        g_inv_data[i].powerFactorA     = base_pf;
        g_inv_data[i].powerFactorB     = base_pf;
        g_inv_data[i].powerFactorC     = base_pf;
    }
}


/* ============================================================================
 *  Biz 指令分发
 *
 *  北向发来的 PV_NORTH3_BIZ_REQ_MSG 中 biz_cmd 已设置好，
 *  本模块只做 switch 分发：读 → 从 g_inv_data 取数据，写 → 解析 data[]。
 * ============================================================================ */

static const char *biz_cmd_name(PV_NORTH3_BIZ_CMD_E cmd);

/**
 * @brief  打印 PV_NORTH3_BIZ_MSG 全部字段（Hex 方式，方便人眼查看）
 * @param label  标签（REQ / RESP）
 * @param msg    消息指针
 */
static void pv_dump_biz_msg(const char *label, const PV_NORTH3_BIZ_MSG *msg)
{
    uint16_t i;
    uint16_t dump_len = (msg->data_len < 64) ? msg->data_len : 64;

    Inos_Print("PV: [DUMP] === %s ===", label);
    Inos_Print("PV: [DUMP]   msg_seq  = %d",   msg->msg_seq);
    Inos_Print("PV: [DUMP]   dev_no   = %d",   msg->dev_no);
    Inos_Print("PV: [DUMP]   biz_cmd  = %s(%d)", biz_cmd_name(msg->biz_cmd), msg->biz_cmd);
    Inos_Print("PV: [DUMP]   data_len = %d",   msg->data_len);

    if (dump_len > 0)
    {
        /* 每行打印 16 字节 Hex */
        for (i = 0; i < dump_len; i += 16)
        {
            uint8_t n = (dump_len - i < 16) ? (dump_len - i) : 16;
            uint8_t j;
            /* 用简单循环逐个打印 — Inos_Print 不支持格式化，直接打位置和值 */
            for (j = 0; j < n; j++)
            {
                /* 简化为每字节单独打印: offset:val */
            }
            /* 由于 Inos_Print 限制，这里用一行打印前8字节的关键值 */
            if (i == 0)
            {
                Inos_Print("PV: [DUMP]   data[0~7] = %02X %02X %02X %02X %02X %02X %02X %02X",
                           msg->data[0], msg->data[1], msg->data[2], msg->data[3],
                           msg->data[4], msg->data[5], msg->data[6], msg->data[7]);
            }
            if (dump_len > 8 && i == 0)
            {
                Inos_Print("PV: [DUMP]   data[8~15]= %02X %02X %02X %02X %02X %02X %02X %02X",
                           msg->data[8], msg->data[9], msg->data[10], msg->data[11],
                           msg->data[12], msg->data[13], msg->data[14], msg->data[15]);
            }
        }
        if (msg->data_len > 64)
        {
            Inos_Print("PV: [DUMP]   ... (%d bytes total, first 64 shown)", msg->data_len);
        }
    }
    else
    {
        Inos_Print("PV: [DUMP]   data[]   = (empty)");
    }
    Inos_Print("PV: [DUMP] === %s END ===", label);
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
                uint16_t *v = (uint16_t *)resp->data;
                Inos_Print("PV:   => Va= %d.%dV  Vb= %d.%dV  Vc= %d.%dV",
                           v[0]/10, v[0]%10, v[1]/10, v[1]%10, v[2]/10, v[2]%10);
            }
            break;

        case PV_BIZ_CMD_GET_CUR_ABC:
            if (len >= 6) {
                uint16_t *c = (uint16_t *)resp->data;
                Inos_Print("PV:   => Ia= %d.%02dA  Ib= %d.%02dA  Ic= %d.%02dA",
                           c[0]/100, c[0]%100, c[1]/100, c[1]%100, c[2]/100, c[2]%100);
            }
            break;

        case PV_BIZ_CMD_GET_POW_ABC:
            if (len >= 16) {
                int32_t *p = (int32_t *)resp->data;
                Inos_Print("PV:   => P_total=%dW  Pa=%dW  Pb=%dW  Pc=%dW",
                           p[0], p[1], p[2], p[3]);
            }
            break;

        case PV_BIZ_CMD_GET_REPOW_ABC:
            if (len >= 16) {
                int32_t *q = (int32_t *)resp->data;
                Inos_Print("PV:   => Q_total=%dvar  Qa=%dvar  Qb=%dvar  Qc=%dvar",
                           q[0], q[1], q[2], q[3]);
            }
            break;

        case PV_BIZ_CMD_GET_POWFAC_ABC:
            if (len >= 8) {
                int16_t *pf = (int16_t *)resp->data;
                Inos_Print("PV:   => PF_total=0.%03d  PFa=0.%03d  PFb=0.%03d  PFc=0.%03d",
                           pf[0], pf[1], pf[2], pf[3]);
            }
            break;

        case PV_BIZ_CMD_GET_ALL_ABC:
            if (len >= (int16_t)(sizeof(PvInverterData_t) - 16)) {
                PvInverterData_t *inv = (PvInverterData_t *)resp->data;
                Inos_Print("PV:   => Va=%d.%dV  Ia=%d.%02dA  P=%dW  PF=0.%03d",
                           inv->uPhaseA/10, inv->uPhaseA%10,
                           inv->iPhaseA/100, inv->iPhaseA%100,
                           inv->totalActivePower, inv->totalPowerFactor);
            }
            break;

        case PV_BIZ_CMD_GET_RUN_STATUS:
            if (len >= 1)
                Inos_Print("PV:   => run_status=%d (%s)",
                           resp->data[0], resp->data[0]==0 ? "ON" : "OFF");
            break;

        case PV_BIZ_CMD_GET_RATED_POW:
            if (len >= 4)
                Inos_Print("PV:   => rated_power=%d W", *(uint32_t *)resp->data);
            break;

        case PV_BIZ_CMD_GET_RATED_REPOW:
            if (len >= 4)
                Inos_Print("PV:   => rated_reactive_power=%d var", *(uint32_t *)resp->data);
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
                Inos_Print("PV:   => active_power_set=%d W", *(uint32_t *)resp->data);
            break;

        case PV_BIZ_CMD_GET_REPOW:
            if (len >= 4)
                Inos_Print("PV:   => reactive_power_set=%d var", *(uint32_t *)resp->data);
            break;

        case PV_BIZ_CMD_GET_POWFAC:
            if (len >= 2)
                Inos_Print("PV:   => power_factor_set=0.%03d", *(uint16_t *)resp->data);
            break;

        case PV_BIZ_CMD_GET_POW_PERCENT:
            if (len >= 2) {
                uint16_t v = *(uint16_t *)resp->data;
                Inos_Print("PV:   => active_power_percent=%d.%d%%", v/10, v%10);
            }
            break;

        case PV_BIZ_CMD_GET_REPOW_PERCENT:
            if (len >= 2) {
                uint16_t v = *(uint16_t *)resp->data;
                Inos_Print("PV:   => reactive_power_percent=%d.%d%%", v/10, v%10);
            }
            break;

        case PV_BIZ_CMD_GET_DAY_POWER:
            if (len >= 4) {
                uint32_t v = *(uint32_t *)resp->data;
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
 * - 读：从 g_inv_data[] 取数据填入 resp->data[]，设 resp->data_len
 * - 写：从 req->data[] 取参数，Demo 阶段仅打印 (no-op)
 *
 * @param req   北向业务请求消息 (biz_cmd 已设置)
 * @param resp  业务应答消息 (调用者提供缓冲区，由本函数填充 data_len + data[])
 */
void pv_north3_biz_dispatch(const PV_NORTH3_BIZ_REQ_MSG *req,
                            PV_NORTH3_BIZ_RESP_MSG *resp)
{
    PV_NORTH3_BIZ_CMD_E cmd = req->biz_cmd;
    uint8_t dev_idx;
    PvInverterData_t *inv;

    /* 初始化应答：拷贝请求头字段，后续只改 data_len 和 data[] */
    memset(resp, 0, sizeof(PV_NORTH3_BIZ_RESP_MSG));
    resp->msg_seq = req->msg_seq;
    resp->dev_no  = req->dev_no;
    resp->biz_cmd = cmd;

    dev_idx = req->dev_no;
    if (dev_idx == PV_NORTH3_DEV_ALL)
    {
        resp->biz_cmd = PV_BIZ_CMD_NONE;
        Inos_Print("PV: dev_no=0xFF (all) not supported in demo");
        return;
    }
    if (dev_idx < PV_NORTH3_DEV_MIN || dev_idx > PV_NORTH3_DEV_MAX)
    {
        resp->biz_cmd = PV_BIZ_CMD_NONE;
        Inos_Print("PV: invalid dev_no=%d", dev_idx);
        return;
    }
    dev_idx -= 1;
    inv = &g_inv_data[dev_idx];

    switch (cmd)
    {
        /* ---- 变量类：读实时数据 ---- */

        case PV_BIZ_CMD_GET_VOL_ABC:
        {
            uint16_t *p = (uint16_t *)resp->data;
            p[0] = inv->uPhaseA;
            p[1] = inv->uPhaseB;
            p[2] = inv->uPhaseC;
            resp->data_len = 6;
            break;
        }

        case PV_BIZ_CMD_GET_CUR_ABC:
        {
            uint16_t *p = (uint16_t *)resp->data;
            p[0] = inv->iPhaseA;
            p[1] = inv->iPhaseB;
            p[2] = inv->iPhaseC;
            resp->data_len = 6;
            break;
        }

        case PV_BIZ_CMD_GET_POW_ABC:
        {
            int32_t *p = (int32_t *)resp->data;
            p[0] = inv->totalActivePower;
            p[1] = inv->activePowerA;
            p[2] = inv->activePowerB;
            p[3] = inv->activePowerC;
            resp->data_len = 16;
            break;
        }

        case PV_BIZ_CMD_GET_REPOW_ABC:
        {
            int32_t *p = (int32_t *)resp->data;
            p[0] = inv->totalReactivePower;
            p[1] = inv->reactivePowerA;
            p[2] = inv->reactivePowerB;
            p[3] = inv->reactivePowerC;
            resp->data_len = 16;
            break;
        }

        case PV_BIZ_CMD_GET_POWFAC_ABC:
        {
            int16_t *p = (int16_t *)resp->data;
            p[0] = inv->totalPowerFactor;
            p[1] = inv->powerFactorA;
            p[2] = inv->powerFactorB;
            p[3] = inv->powerFactorC;
            resp->data_len = 8;
            break;
        }

        case PV_BIZ_CMD_GET_ALL_ABC:
        {
            uint16_t sz = sizeof(PvInverterData_t) - sizeof(inv->reserved);
            memcpy(resp->data, inv, sz);
            resp->data_len = sz;
            break;
        }

        /* ---- 参数类：读配置（Demo 返回固定值） ---- */

        case PV_BIZ_CMD_GET_RUN_STATUS:
            resp->data[0] = 0;
            resp->data_len = 1;
            break;

        case PV_BIZ_CMD_GET_RATED_POW:
            *(uint32_t *)resp->data = 5000;
            resp->data_len = 4;
            break;

        case PV_BIZ_CMD_GET_OUT_TYPE:
            resp->data[0] = 1;
            resp->data_len = 1;
            break;

        case PV_BIZ_CMD_GET_M:
            resp->data[0] = PV_INV_MAX;
            resp->data_len = 1;
            break;

        case PV_BIZ_CMD_GET_POW:
            *(uint32_t *)resp->data = 0;
            resp->data_len = 4;
            break;

        case PV_BIZ_CMD_GET_POW_PERCENT:
            *(uint16_t *)resp->data = 1000;
            resp->data_len = 2;
            break;

        case PV_BIZ_CMD_GET_DAY_POWER:
            *(uint32_t *)resp->data = 12345;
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

        /* ---- 参数类：写配置（Demo 仅打印，no-op） ---- */

        case PV_BIZ_CMD_SET_RUN_STATUS:
            if (req->data_len >= 1)
                Inos_Print("PV: [DEMO] SET_RUN_STATUS dev=%d val=%d (no-op)",
                           req->dev_no, req->data[0]);
            resp->data_len = 0;
            break;

        case PV_BIZ_CMD_SET_POW:
        case PV_BIZ_CMD_SET_REPOW:
        case PV_BIZ_CMD_SET_POWFAC:
        case PV_BIZ_CMD_SET_POW_PERCENT:
            Inos_Print("PV: [DEMO] SET cmd=%d dev=%d (no-op)", cmd, req->dev_no);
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
 *  → 超时 3 秒则 Demo 自发 → 喂狗 → Inos_Task_DelayMs(100) 防忙等待
 *
 *  同事对接前：超时触发 Demo，自发自收闭环验证框架
 *  同事对接后：真实消息持续到达，超时不再发生，无缝切换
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
#endif

    pv_inv_data_init();

    Inos_Print("PV_App: Photovoltaic task started (North3 framework)");

#if PV_DEMO_ENABLE
    last_demo_ms = Inos_MsCount_Get();
#endif

    while (1)
    {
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

            if (resp.biz_cmd != PV_BIZ_CMD_NONE && resp.data_len > 0)
            {
                pv_print_resp_summary(&resp);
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
