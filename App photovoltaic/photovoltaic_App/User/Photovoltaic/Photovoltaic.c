/**
 ******************************************************************************
 * @file    Photovoltaic.c
 * @brief   光伏协议转换核心 — DI路由处理 + 数据存储 + 事件管理
 *
 * ┌────────────────── 本文件的结构 ──────────────────┐
 * │                                                   │
 * │  1. 全局数据定义     (运行时缓存/参数/事件记录)     │
 * │  2. 任务定义         (Task_Photovoltaic)           │
 * │  3. 工具函数         (di_to_idx)                  │
 * │  4. Pv_ReadData()    — 北向读数据入口             │
 * │  5. Pv_WriteData()   — 北向写数据入口             │
 * │  6. Pv_UpdateInvData — 南向数据更新               │
 * │  7. 事件记录函数     (7种事件)                    │
 * │  8. Pv_DataInit()    — 模块初始化                 │
 * │  9. 任务主循环       — 收消息→处理→应答           │
 * │                                                   │
 * └───────────────────────────────────────────────────┘
 *
 * DI编码规则 (关键知识):
 *   DI = 0x[类别] [E6] [数据项] [索引]
 *   例: 0x02E60103 → 02=变量类, E6=光伏, 01=电压, 03=逆变器3
 *
 *   类别: 02=变量类(只读, 内存缓存)
 *        04=参数类(可读写, EEPROM存储)
 *        03=事件类(历史记录, Flash FIFO)
 *
 *   索引: 01~0C = 逆变器1~12, FF = 所有逆变器
 *
 * 参考文档:
 *   - 智能网关电能表扩展协议--光伏接入场景 附录E
 *   - Photovoltaic_DataDef.h (数据结构定义)
 *   - DLT645.h (控制码定义)
 ******************************************************************************
 */

#include "main.h"
#include "Photovoltaic.h"
#include "Photovoltaic_DataDef.h"

/* ============================================================================
 *  第1部分: 全局数据定义
 *
 *  这些全局变量是光伏APP的数据中心:
 *    g_runtime  — 内存中的实时数据 (掉电丢失, 南向采集更新)
 *    g_param    — EEPROM 持久化参数 (掉电不丢, 北向读写)
 *    g_evt_xxx  — Flash FIFO 事件记录 (循环覆盖, 最多50条)
 * ============================================================================ */

/*
 * 运行时数据缓存 (内存, 约800字节).
 *
 * 数据来源: 南向任务通过 RS485/CAN 采集逆变器实际数据,
 *          调用 Pv_UpdateInvData() 写入此缓存.
 *
 * 数据消费: 北向读请求 → Pv_ReadData() → 从这里直接 memcpy.
 *
 * 掉电保护: 应周期性写入 Flash 快照, 上电后恢复.
 *           (TODO: 在掉电事件中调用 Pv_SaveRuntimeToFlash)
 */
static PvRuntime_t g_runtime;

/*
 * 参数存储 (EEPROM, 约2KB).
 *
 * 包含所有配置类数据: 白名单/额定功率/输出类型/运行状态/调节值/阈值等.
 *
 * EEPROM特性: 掉电不丢失, 但擦写次数有限 (典型10万~100万次).
 *             参数修改频率低, 适合存EEPROM.
 *
 * 使用 Inos_Comp_Storage_Read/Write(STORA_DEVICE_0, ...) 读写.
 */
static PvParam_t g_param;

/*
 * 事件记录缓冲区 (内存, 约几KB).
 *
 * 每种事件类型一个 FIFO 数组, 最多存 50 条 (PV_EVT_MAX=50).
 * 新事件写入时覆盖最旧的那条 (wr % PV_EVT_MAX).
 *
 * 后续应改为 Flash 持久化存储, 支持掉电不丢.
 */
static Di_03E601_SwitchEvent_t       g_evt_switch[PV_EVT_MAX];       /* 开关机事件 */
static Di_03E603_ActiveRegEvent_t    g_evt_active_reg[PV_EVT_MAX];   /* 有功调节事件 */
static Di_03E605_ReactiveRegEvent_t  g_evt_reactive_reg[PV_EVT_MAX]; /* 无功调节事件 */
static Di_03E607_PFRegEvent_t        g_evt_pf_reg[PV_EVT_MAX];       /* 功率因数事件 */
static Di_03E609_TimeSlotRegEvent_t  g_evt_timeslot_reg[PV_EVT_MAX]; /* 时段调节事件 */
static Di_03E611_VoltLimitEvent_t    g_evt_volt_limit[PV_EVT_MAX];   /* 电压越限事件 */
static Di_03E613_CommLostEvent_t     g_evt_comm_lost[PV_EVT_MAX];    /* 通信异常事件 */

/*
 * 事件写指针 — 每种事件独立计数.
 *
 * 每次写事件后 +1. 读取时用 (ptr % PV_EVT_MAX) 确定数组位置.
 * 不记录总计数 (可从读写指针推算), 简化设计.
 */
static uint8_t g_evt_switch_wr;
static uint8_t g_evt_active_reg_wr;
static uint8_t g_evt_reactive_reg_wr;
static uint8_t g_evt_pf_reg_wr;
static uint8_t g_evt_timeslot_reg_wr;
static uint8_t g_evt_volt_limit_wr;
static uint8_t g_evt_comm_lost_wr;

/* ============================================================================
 *  第2部分: 任务定义
 *
 *  DEF_ONE_TASK 宏展开后定义任务的静态属性.
 *  参数: (任务名, 任务函数, 栈深度, 优先级, 时间片)
 *
 *  栈深 2KB — 光伏任务主要是数据拷贝和开关判断, 不需要深调用栈.
 *  优先级 INOS_MIN_PRIO — 同级别, 靠时间片轮转.
 *
 *  如果后续发现数据处理太慢导致队列堆积, 提高此任务优先级.
 * ============================================================================ */
Os_Task_t PhotovoltaicHandle;
#define TASK_PHOTOVOLTAIC_STK_DEPTH (2 * 1024)
void Task_Photovoltaic_Func(void *pvParameters);
DEF_ONE_TASK(Task_Photovoltaic, Task_Photovoltaic_Func, TASK_PHOTOVOLTAIC_STK_DEPTH, INOS_MIN_PRIO, 0);


/**
 * @brief 创建光伏处理任务 (由 Task_PVStart 调用)
 */
Os_Task_t init_Task_Photovoltaic(void)
{
    PhotovoltaicHandle = CREATE_ONE_TASK(Task_Photovoltaic);
    return PhotovoltaicHandle;
}


/* ============================================================================
 *  第3部分: 工具函数
 * ============================================================================ */

/**
 * @brief  从DI中提取逆变器索引
 *
 * DI 低字节编码:
 *   0x01~0x0C → 逆变器1~12, 返回索引 0~11
 *   0xFF      → 所有逆变器, 返回 0xFF (特殊标记)
 *   其他值     → 返回 0xFF (无效, 当所有处理)
 *
 * 用法示例:
 *   idx = di_to_idx(0x02E60103);  // DI低字节=03, 返回2 (逆变器3)
 *   if (idx == 0xFF) { ... }      // FF分支: 所有逆变器
 *
 * @param di  完整的4字节数据标识
 * @return  0~11 = 逆变器1~12,  0xFF = 所有/无效
 */
static uint8_t di_to_idx(uint32_t di)
{
    uint8_t lo = (uint8_t)(di & 0xFF);  /* 取 DI 最低字节 */

    if (lo == 0xFF || lo > PV_INV_MAX)
        return 0xFF;                     /* FF = "所有逆变器"标记 */
    return lo - 1;                       /* 01→0, 02→1, ..., 0C→11 */
}


/* ============================================================================
 *  第4部分: 北向读数据 — Pv_ReadData()
 *
 *  这是北向 "读数据" 请求的统一入口.
 *
 *  调用方式 (在任务主循环中):
 *    PvMsg_NorthToPv_t msg;
 *    Inos_Task_Message_Rec(..., &msg, ...);
 *    // msg.di = 0x02E60103, msg.ctrl_code = 0x11
 *    uint8_t rsp[256];
 *    int16_t len = Pv_ReadData(msg.di, rsp, sizeof(rsp));
 *    // rsp 中的数据格式与协议定义一致, 直接封装645应答帧返回
 *
 *  数据来源自动判断:
 *    02E6xxxx → g_runtime (内存缓存, 南向采集填入)
 *    04E6xxxx → g_param    (EEPROM, 上电加载)
 *    03E6xxxx → g_evt_xxx  (事件记录数组)
 *
 *  返回值:
 *    >0      读出字节数 (buf中有效数据长度)
 *    -1      DI未匹配 (不在协议定义范围内)
 *    -2      缓冲区太小 (buf_len不够)
 *    -3      数据源错误
 *
 *  未初始化的数据: 返回全 FF (协议约定: 无效数据填0xFF)
 * ============================================================================ */
int16_t Pv_ReadData(uint32_t di, uint8_t *buf, uint16_t buf_len)
{
    uint8_t  idx = di_to_idx(di);  /* 逆变器索引 */
    uint8_t  i;
    uint16_t off = 0;              /* 拼接偏移 (FF聚合模式使用) */

    /*
     * ============================================================
     *  02E6xxxx 变量类 — 从内存缓存 g_runtime 读取
     *
     *  DI范围说明:
     *    xx01~xx0C  → 读单台逆变器
     *    xxFF       → 读所有逆变器 (逐台拼接输出)
     *
     *  无效数据填FF: 协议约定, 当逆变器不在线或未采集到数据时,
     *                 对应位置填 0xFF.
     * ============================================================
     */

    /* ---- DI 02E60101~02E6010C: 单台逆变器电压 (6字节) ---- */
    if (di >= 0x02E60101 && di <= 0x02E6010C)
    {
        if (idx >= PV_INV_MAX || !g_runtime.data_valid[idx])
            goto fill_ff;                     /* 数据无效 → 填 FF */
        if (buf_len < 6) return -1;           /* 缓冲区不够 */
        memcpy(buf, &g_runtime.inv[idx].voltage, 6);
        return 6;
    }

    /* ---- DI 02E601FF: 所有逆变器电压 (6×N字节) ---- */
    if (di == 0x02E601FF)
    {
        for (i = 0; i < g_runtime.valid_count && off + 6 <= buf_len; i++)
        {
            if (g_runtime.data_valid[i])
            {
                memcpy(buf + off, &g_runtime.inv[i].voltage, 6);
                off += 6;
            }
            /* 无效的逆变器跳过不输出 */
        }
        return off;
    }

    /* ---- DI 02E60201~02E6020C: 单台逆变器电流 (9字节) ---- */
    if (di >= 0x02E60201 && di <= 0x02E6020C)
    {
        if (idx >= PV_INV_MAX || !g_runtime.data_valid[idx])
            goto fill_ff;
        if (buf_len < 9) return -1;
        memcpy(buf, &g_runtime.inv[idx].current, 9);
        return 9;
    }

    /* ---- DI 02E602FF: 所有逆变器电流 ---- */
    if (di == 0x02E602FF)
    {
        for (i = 0; i < g_runtime.valid_count && off + 9 <= buf_len; i++)
        {
            if (g_runtime.data_valid[i])
            {
                memcpy(buf + off, &g_runtime.inv[i].current, 9);
                off += 9;
            }
        }
        return off;
    }

    /* ---- DI 02E60301~02E6030C: 单台瞬时有功功率 (16字节) ---- */
    if (di >= 0x02E60301 && di <= 0x02E6030C)
    {
        if (idx >= PV_INV_MAX || !g_runtime.data_valid[idx])
            goto fill_ff;
        if (buf_len < 16) return -1;
        memcpy(buf, &g_runtime.inv[idx].active_power, 16);
        return 16;
    }

    /* ---- DI 02E603FF: 所有逆变器瞬时有功功率 ---- */
    if (di == 0x02E603FF)
    {
        for (i = 0; i < g_runtime.valid_count && off + 16 <= buf_len; i++)
        {
            if (g_runtime.data_valid[i])
            {
                memcpy(buf + off, &g_runtime.inv[i].active_power, 16);
                off += 16;
            }
        }
        return off;
    }

    /* ---- DI 02E60401~02E6040C: 单台瞬时无功功率 (16字节) ---- */
    if (di >= 0x02E60401 && di <= 0x02E6040C)
    {
        if (idx >= PV_INV_MAX || !g_runtime.data_valid[idx])
            goto fill_ff;
        if (buf_len < 16) return -1;
        memcpy(buf, &g_runtime.inv[idx].reactive_power, 16);
        return 16;
    }

    /* ---- DI 02E604FF: 所有逆变器瞬时无功功率 ---- */
    if (di == 0x02E604FF)
    {
        for (i = 0; i < g_runtime.valid_count && off + 16 <= buf_len; i++)
        {
            if (g_runtime.data_valid[i])
            {
                memcpy(buf + off, &g_runtime.inv[i].reactive_power, 16);
                off += 16;
            }
        }
        return off;
    }

    /* ---- DI 02E60501~02E6050C: 单台功率因数 (8字节) ---- */
    if (di >= 0x02E60501 && di <= 0x02E6050C)
    {
        if (idx >= PV_INV_MAX || !g_runtime.data_valid[idx])
            goto fill_ff;
        if (buf_len < 8) return -1;
        memcpy(buf, &g_runtime.inv[idx].power_factor, 8);
        return 8;
    }

    /* ---- DI 02E605FF: 所有逆变器功率因数 ---- */
    if (di == 0x02E605FF)
    {
        for (i = 0; i < g_runtime.valid_count && off + 8 <= buf_len; i++)
        {
            if (g_runtime.data_valid[i])
            {
                memcpy(buf + off, &g_runtime.inv[i].power_factor, 8);
                off += 8;
            }
        }
        return off;
    }

    /* ---- DI 02E60F01~02E60F0C: 单台所有变量 (55字节, 整结构体) ---- */
    if (di >= 0x02E60F01 && di <= 0x02E60F0C)
    {
        if (idx >= PV_INV_MAX || !g_runtime.data_valid[idx])
            goto fill_ff;
        if (buf_len < sizeof(Di_02E60F_AllVar_t)) return -1;
        memcpy(buf, &g_runtime.inv[idx], sizeof(Di_02E60F_AllVar_t));
        return sizeof(Di_02E60F_AllVar_t);
    }

    /*
     * ============================================================
     *  04E6xxxx 参数类 — 从 EEPROM g_param 读取
     *
     *  参数存储在 EEPROM, 上电时加载到 g_param, 修改时写回.
     *  单台读: DI低字节 01~0C
     *  批量读: DI低字节 FF — 返回12台逆变器的完整数组
     * ============================================================
     */

    /* ---- DI 04E60001: 逆变器白名单 ---- */
    if (di == 0x04E60001)
    {
        if (buf_len < sizeof(Di_04E600_WhiteList_t)) return -1;
        memcpy(buf, &g_param.whitelist, sizeof(Di_04E600_WhiteList_t));
        return sizeof(Di_04E600_WhiteList_t);
    }

    /* ---- DI 04E60101~04E601FF: 额定有功功率 (4字节/台) ---- */
    if ((di >= 0x04E60101 && di <= 0x04E6010C) || di == 0x04E601FF)
    {
        if (di == 0x04E601FF)
        {
            /* 批量读: 返回12台全部 */
            if (buf_len < sizeof(uint32_t) * PV_INV_MAX) return -1;
            memcpy(buf, g_param.rated_active, sizeof(uint32_t) * PV_INV_MAX);
            return sizeof(uint32_t) * PV_INV_MAX;
        }
        /* 单台读 */
        if (buf_len < 4) return -1;
        memcpy(buf, &g_param.rated_active[idx], 4);
        return 4;
    }

    /* ---- DI 04E60201~04E602FF: 额定无功功率 ---- */
    if ((di >= 0x04E60201 && di <= 0x04E6020C) || di == 0x04E602FF)
    {
        if (di == 0x04E602FF)
        {
            if (buf_len < sizeof(uint32_t) * PV_INV_MAX) return -1;
            memcpy(buf, g_param.rated_reactive, sizeof(uint32_t) * PV_INV_MAX);
            return sizeof(uint32_t) * PV_INV_MAX;
        }
        if (buf_len < 4) return -1;
        memcpy(buf, &g_param.rated_reactive[idx], 4);
        return 4;
    }

    /* ---- DI 04E60301~04E603FF: 输出类型 (1字节/台, 0=单相 1=三相) ---- */
    if ((di >= 0x04E60301 && di <= 0x04E6030C) || di == 0x04E603FF)
    {
        if (di == 0x04E603FF)
        {
            if (buf_len < PV_INV_MAX) return -1;
            memcpy(buf, g_param.output_type, PV_INV_MAX);
            return PV_INV_MAX;
        }
        if (buf_len < 1) return -1;
        buf[0] = g_param.output_type[idx];
        return 1;
    }

    /* ---- DI 04E60401~04E604FF: 运行状态 (1字节/台, 0=开机 1=关机) ---- */
    if ((di >= 0x04E60401 && di <= 0x04E6040C) || di == 0x04E604FF)
    {
        if (di == 0x04E604FF)
        {
            if (buf_len < PV_INV_MAX) return -1;
            memcpy(buf, g_param.run_state, PV_INV_MAX);
            return PV_INV_MAX;
        }
        if (buf_len < 1) return -1;
        buf[0] = g_param.run_state[idx];
        return 1;
    }

    /* ---- DI 04E60501~04E605FF: 有功功率调节值 (4字节/台) ---- */
    if ((di >= 0x04E60501 && di <= 0x04E6050C) || di == 0x04E605FF)
    {
        if (di == 0x04E605FF)
        {
            memcpy(buf, g_param.active_set, sizeof(uint32_t) * PV_INV_MAX);
            return sizeof(uint32_t) * PV_INV_MAX;
        }
        if (buf_len < 4) return -1;
        memcpy(buf, &g_param.active_set[idx], 4);
        return 4;
    }

    /* ---- DI 04E60601~04E606FF: 无功功率调节值 ---- */
    if ((di >= 0x04E60601 && di <= 0x04E6060C) || di == 0x04E606FF)
    {
        if (di == 0x04E606FF)
        {
            memcpy(buf, g_param.reactive_set, sizeof(uint32_t) * PV_INV_MAX);
            return sizeof(uint32_t) * PV_INV_MAX;
        }
        if (buf_len < 4) return -1;
        memcpy(buf, &g_param.reactive_set[idx], 4);
        return 4;
    }

    /* ---- DI 04E60701~04E607FF: 功率因数调节值 (2字节/台) ---- */
    if ((di >= 0x04E60701 && di <= 0x04E6070C) || di == 0x04E607FF)
    {
        if (di == 0x04E607FF)
        {
            memcpy(buf, g_param.pf_set, sizeof(uint16_t) * PV_INV_MAX);
            return sizeof(uint16_t) * PV_INV_MAX;
        }
        if (buf_len < 2) return -1;
        memcpy(buf, &g_param.pf_set[idx], 2);
        return 2;
    }

    /* ---- DI 04E60801~04E608FF: 有功百分比调节 (2字节/台) ---- */
    if ((di >= 0x04E60801 && di <= 0x04E6080C) || di == 0x04E608FF)
    {
        if (di == 0x04E608FF)
        {
            memcpy(buf, g_param.active_pct, sizeof(uint16_t) * PV_INV_MAX);
            return sizeof(uint16_t) * PV_INV_MAX;
        }
        if (buf_len < 2) return -1;
        memcpy(buf, &g_param.active_pct[idx], 2);
        return 2;
    }

    /* ---- DI 04E60901~04E609FF: 无功百分比调节 (2字节/台) ---- */
    if ((di >= 0x04E60901 && di <= 0x04E6090C) || di == 0x04E609FF)
    {
        if (di == 0x04E609FF)
        {
            memcpy(buf, g_param.reactive_pct, sizeof(uint16_t) * PV_INV_MAX);
            return sizeof(uint16_t) * PV_INV_MAX;
        }
        if (buf_len < 2) return -1;
        memcpy(buf, &g_param.reactive_pct[idx], 2);
        return 2;
    }

    /* ---- DI 04E60A01~04E60AFF: 日发电量 (4字节/台) ---- */
    if ((di >= 0x04E60A01 && di <= 0x04E60A0C) || di == 0x04E60AFF)
    {
        if (di == 0x04E60AFF)
        {
            memcpy(buf, g_param.daily_gen, sizeof(uint32_t) * PV_INV_MAX);
            return sizeof(uint32_t) * PV_INV_MAX;
        }
        if (buf_len < 4) return -1;
        memcpy(buf, &g_param.daily_gen[idx], 4);
        return 4;
    }

    /* ---- DI 04E60B01~04E60BFF: 有功功率时段调节 (24字节/台) ---- */
    if ((di >= 0x04E60B01 && di <= 0x04E60B0C) || di == 0x04E60BFF)
    {
        if (di == 0x04E60BFF)
        {
            memcpy(buf, g_param.timeslot_active,
                   sizeof(Di_04E60B_TimeSlotActive_t) * PV_INV_MAX);
            return sizeof(Di_04E60B_TimeSlotActive_t) * PV_INV_MAX;
        }
        if (buf_len < sizeof(Di_04E60B_TimeSlotActive_t)) return -1;
        memcpy(buf, &g_param.timeslot_active[idx],
               sizeof(Di_04E60B_TimeSlotActive_t));
        return sizeof(Di_04E60B_TimeSlotActive_t);
    }

    /* ---- DI 04E60C01~04E60CFF: 有功百分比时段调节 (20字节/台) ---- */
    if ((di >= 0x04E60C01 && di <= 0x04E60C0C) || di == 0x04E60CFF)
    {
        if (di == 0x04E60CFF)
        {
            memcpy(buf, g_param.timeslot_pct,
                   sizeof(Di_04E60C_TimeSlotPct_t) * PV_INV_MAX);
            return sizeof(Di_04E60C_TimeSlotPct_t) * PV_INV_MAX;
        }
        if (buf_len < sizeof(Di_04E60C_TimeSlotPct_t)) return -1;
        memcpy(buf, &g_param.timeslot_pct[idx],
               sizeof(Di_04E60C_TimeSlotPct_t));
        return sizeof(Di_04E60C_TimeSlotPct_t);
    }

    /* ---- DI 04E63001: 通信异常事件触发阈值 (14字节) ---- */
    if (di == 0x04E63001)
    {
        if (buf_len < sizeof(Di_04E630_CommThreshold_t)) return -1;
        memcpy(buf, &g_param.comm_threshold,
               sizeof(Di_04E630_CommThreshold_t));
        return sizeof(Di_04E630_CommThreshold_t);
    }

    /* ---- DI 04E63002: 电压越限事件触发阈值 (10字节) ---- */
    if (di == 0x04E63002)
    {
        if (buf_len < sizeof(Di_04E630_VoltThreshold_t)) return -1;
        memcpy(buf, &g_param.volt_threshold,
               sizeof(Di_04E630_VoltThreshold_t));
        return sizeof(Di_04E630_VoltThreshold_t);
    }

    /*
     * ============================================================
     *  03E6xxxx 事件类 — 从事件记录数组读取
     *
     *  事件总次数: DI低字节 01~0C 或 FF
     *  事件记录:   DI低字节 01~32 (十进制) = 上第1~50次事件
     *
     *  当前简化实现: 事件次数返回0, 事件记录从FIFO数组读取.
     *  TODO: 事件次数存EEPROM并递增, 事件记录存Flash.
     * ============================================================
     */

    /* ---- DI 03E60001~03E600FF: 开关机事件次数 (3字节) ---- */
    if ((di >= 0x03E60001 && di <= 0x03E6000C) || di == 0x03E600FF)
    {
        if (buf_len < 3) return -1;
        /* TODO: 从EEPROM读实际计数器 */
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E60101~03E60132: 开关机事件记录 上N次 ---- */
    if (di >= 0x03E60101 && di <= 0x03E60132)
    {
        uint8_t n = (uint8_t)(di & 0xFF);
        if (n == 0 || n > PV_EVT_MAX) return -1;
        n = n - 1;  /* DI=01表示最近第1次→数组索引0 */
        if (buf_len < sizeof(Di_03E601_SwitchEvent_t)) return -1;
        memcpy(buf, &g_evt_switch[n], sizeof(Di_03E601_SwitchEvent_t));
        return sizeof(Di_03E601_SwitchEvent_t);
    }

    /* ---- DI 03E60201~03E602FF: 有功控制事件次数 ---- */
    if ((di >= 0x03E60201 && di <= 0x03E6020C) || di == 0x03E602FF)
    {
        if (buf_len < 3) return -1;
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E60301~03E60332: 有功控制事件记录 ---- */
    if (di >= 0x03E60301 && di <= 0x03E60332)
    {
        uint8_t n = (uint8_t)(di & 0xFF) - 1;
        if (n >= PV_EVT_MAX) return -1;
        if (buf_len < sizeof(Di_03E603_ActiveRegEvent_t)) return -1;
        memcpy(buf, &g_evt_active_reg[n], sizeof(Di_03E603_ActiveRegEvent_t));
        return sizeof(Di_03E603_ActiveRegEvent_t);
    }

    /* ---- DI 03E60401~03E604FF: 无功控制事件次数 ---- */
    if ((di >= 0x03E60401 && di <= 0x03E6040C) || di == 0x03E604FF)
    {
        if (buf_len < 3) return -1;
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E60501~03E60532: 无功控制事件记录 ---- */
    if (di >= 0x03E60501 && di <= 0x03E60532)
    {
        uint8_t n = (uint8_t)(di & 0xFF) - 1;
        if (n >= PV_EVT_MAX) return -1;
        if (buf_len < sizeof(Di_03E605_ReactiveRegEvent_t)) return -1;
        memcpy(buf, &g_evt_reactive_reg[n],
               sizeof(Di_03E605_ReactiveRegEvent_t));
        return sizeof(Di_03E605_ReactiveRegEvent_t);
    }

    /* ---- DI 03E60601~03E606FF: 功率因数事件次数 ---- */
    if ((di >= 0x03E60601 && di <= 0x03E6060C) || di == 0x03E606FF)
    {
        if (buf_len < 3) return -1;
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E60701~03E60732: 功率因数事件记录 ---- */
    if (di >= 0x03E60701 && di <= 0x03E60732)
    {
        uint8_t n = (uint8_t)(di & 0xFF) - 1;
        if (n >= PV_EVT_MAX) return -1;
        if (buf_len < sizeof(Di_03E607_PFRegEvent_t)) return -1;
        memcpy(buf, &g_evt_pf_reg[n], sizeof(Di_03E607_PFRegEvent_t));
        return sizeof(Di_03E607_PFRegEvent_t);
    }

    /* ---- DI 03E60801~03E608FF: 时段控制事件次数 ---- */
    if ((di >= 0x03E60801 && di <= 0x03E6080C) || di == 0x03E608FF)
    {
        if (buf_len < 3) return -1;
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E60901~03E60932: 时段控制事件记录 ---- */
    if (di >= 0x03E60901 && di <= 0x03E60932)
    {
        uint8_t n = (uint8_t)(di & 0xFF) - 1;
        if (n >= PV_EVT_MAX) return -1;
        if (buf_len < sizeof(Di_03E609_TimeSlotRegEvent_t)) return -1;
        memcpy(buf, &g_evt_timeslot_reg[n],
               sizeof(Di_03E609_TimeSlotRegEvent_t));
        return sizeof(Di_03E609_TimeSlotRegEvent_t);
    }

    /* ---- DI 03E61100: 电压越限事件总次数 ---- */
    if (di == 0x03E61100)
    {
        if (buf_len < 3) return -1;
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E61101~03E61132: 电压越限事件记录 ---- */
    if (di >= 0x03E61101 && di <= 0x03E61132)
    {
        uint8_t n = (uint8_t)(di & 0xFF) - 1;
        if (n >= PV_EVT_MAX) return -1;
        if (buf_len < sizeof(Di_03E611_VoltLimitEvent_t)) return -1;
        memcpy(buf, &g_evt_volt_limit[n],
               sizeof(Di_03E611_VoltLimitEvent_t));
        return sizeof(Di_03E611_VoltLimitEvent_t);
    }

    /* ---- DI 03E61201~03E612FF: 通信异常事件次数 ---- */
    if ((di >= 0x03E61201 && di <= 0x03E6120C) || di == 0x03E612FF)
    {
        if (buf_len < 3) return -1;
        memset(buf, 0, 3);
        return 3;
    }

    /* ---- DI 03E61301~03E61332: 通信异常事件记录 ---- */
    if (di >= 0x03E61301 && di <= 0x03E61332)
    {
        uint8_t n = (uint8_t)(di & 0xFF) - 1;
        if (n >= PV_EVT_MAX) return -1;
        if (buf_len < sizeof(Di_03E613_CommLostEvent_t)) return -1;
        memcpy(buf, &g_evt_comm_lost[n], sizeof(Di_03E613_CommLostEvent_t));
        return sizeof(Di_03E613_CommLostEvent_t);
    }

    /* DI 未匹配任何已知范围 */
    return -1;

    /*
     * fill_ff: 数据无效时, 将输出缓冲区全部填 0xFF.
     *
     * 协议约定: 当某台逆变器不在线或数据未采集到时,
     * 对应位置填 FF 表示"不存在该项信息".
     * 例如: 读单相逆变器的B相电压, B/C相返回 FF FF.
     */
fill_ff:
    memset(buf, 0xFF, buf_len);
    return buf_len;
}


/* ============================================================================
 *  第5部分: 北向写数据 — Pv_WriteData()
 *
 *  处理 "写数据" 请求 (DLT645 控制码 0x14).
 *
 *  三类DI的处理方式不同:
 *    - 纯配置类 (额定功率/输出类型/阈值):  写 g_param → 写 EEPROM
 *    - 调节类 (功率调节/百分比/时段):      写 g_param → 还要通知南向下发到逆变器
 *    - 白名单 (04E60001):                 写 g_param → 写 EEPROM → 触发设备扫描
 *
 *  返回值: >0 = 写入字节数, -1 = DI未匹配, -2 = 数据长度不够
 * ============================================================================ */
int16_t Pv_WriteData(uint32_t di, const uint8_t *data, uint16_t len)
{
    uint8_t idx = di_to_idx(di);

    /* ---- DI 04E60101~04E6010C: 额定有功功率 ---- */
    if (di >= 0x04E60101 && di <= 0x04E6010C)
    {
        if (len < 4) return -1;
        memcpy(&g_param.rated_active[idx], data, 4);

        /*
         * 写入 EEPROM 持久化.
         * 地址计算: 白名单之前的数据 + 逆变器偏移.
         * Inos_Comp_Storage_Write(设备, 地址, 数据, 长度)
         */
        Inos_Comp_Storage_Write(STORA_DEVICE_0,
                                 sizeof(Di_04E600_WhiteList_t) + idx * 4,
                                 (void *)data, 4);
        return 4;
    }

    /* ---- DI 04E60201~04E6020C: 额定无功功率 ---- */
    if (di >= 0x04E60201 && di <= 0x04E6020C)
    {
        if (len < 4) return -1;
        memcpy(&g_param.rated_reactive[idx], data, 4);
        /* TODO: 写 EEPROM */
        return 4;
    }

    /* ---- DI 04E60301~04E6030C: 输出类型 ---- */
    if (di >= 0x04E60301 && di <= 0x04E6030C)
    {
        g_param.output_type[idx] = data[0];
        /* TODO: 写 EEPROM */
        return 1;
    }

    /* ---- DI 04E60401~04E6040C: 运行状态 ---- */
    if (di >= 0x04E60401 && di <= 0x04E6040C)
    {
        g_param.run_state[idx] = data[0];
        /* TODO: 写 EEPROM */
        return 1;
    }

    /*
     * ---- DI 04E60501~04E6050C: 有功功率调节值 ----
     *
     * 重要: 这类DI不仅要写EEPROM, 还需要通知南向模块
     * 通过 RS485/CAN 将调节值下发到逆变器.
     * 当前只写本地参数, 通知南向的逻辑待后续实现.
     */
    if (di >= 0x04E60501 && di <= 0x04E6050C)
    {
        if (len < 4) return -1;
        memcpy(&g_param.active_set[idx], data, 4);
        /* TODO: 通过消息队列通知南向模块下发到逆变器 */
        return 4;
    }

    /* ---- DI 04E60601~04E6060C: 无功功率调节值 (同上) ---- */
    if (di >= 0x04E60601 && di <= 0x04E6060C)
    {
        if (len < 4) return -1;
        memcpy(&g_param.reactive_set[idx], data, 4);
        return 4;
    }

    /* ---- DI 04E60701~04E6070C: 功率因数调节值 ---- */
    if (di >= 0x04E60701 && di <= 0x04E6070C)
    {
        if (len < 2) return -1;
        memcpy(&g_param.pf_set[idx], data, 2);
        return 2;
    }

    /* ---- DI 04E60801~04E6080C: 有功百分比调节 ---- */
    if (di >= 0x04E60801 && di <= 0x04E6080C)
    {
        if (len < 2) return -1;
        memcpy(&g_param.active_pct[idx], data, 2);
        return 2;
    }

    /* ---- DI 04E60901~04E6090C: 无功百分比调节 ---- */
    if (di >= 0x04E60901 && di <= 0x04E6090C)
    {
        if (len < 2) return -1;
        memcpy(&g_param.reactive_pct[idx], data, 2);
        return 2;
    }

    /* ---- DI 04E60A01~04E60A0C: 日发电量 ---- */
    if (di >= 0x04E60A01 && di <= 0x04E60A0C)
    {
        if (len < 4) return -1;
        memcpy(&g_param.daily_gen[idx], data, 4);
        return 4;
    }

    /* ---- DI 04E60B01~04E60B0C: 有功功率时段调节 (完整结构体) ---- */
    if (di >= 0x04E60B01 && di <= 0x04E60B0C)
    {
        if (len < sizeof(Di_04E60B_TimeSlotActive_t)) return -1;
        memcpy(&g_param.timeslot_active[idx], data,
               sizeof(Di_04E60B_TimeSlotActive_t));
        return sizeof(Di_04E60B_TimeSlotActive_t);
    }

    /* ---- DI 04E60C01~04E60C0C: 有功百分比时段调节 ---- */
    if (di >= 0x04E60C01 && di <= 0x04E60C0C)
    {
        if (len < sizeof(Di_04E60C_TimeSlotPct_t)) return -1;
        memcpy(&g_param.timeslot_pct[idx], data,
               sizeof(Di_04E60C_TimeSlotPct_t));
        return sizeof(Di_04E60C_TimeSlotPct_t);
    }

    /* ---- DI 04E63001: 通信异常阈值 (全局, 不分逆变器) ---- */
    if (di == 0x04E63001)
    {
        if (len < sizeof(Di_04E630_CommThreshold_t)) return -1;
        memcpy(&g_param.comm_threshold, data,
               sizeof(Di_04E630_CommThreshold_t));
        return sizeof(Di_04E630_CommThreshold_t);
    }

    /* ---- DI 04E63002: 电压越限阈值 (全局, 不分逆变器) ---- */
    if (di == 0x04E63002)
    {
        if (len < sizeof(Di_04E630_VoltThreshold_t)) return -1;
        memcpy(&g_param.volt_threshold, data,
               sizeof(Di_04E630_VoltThreshold_t));
        return sizeof(Di_04E630_VoltThreshold_t);
    }

    /* ---- DI 04E60001: 白名单 (需要重新扫描设备) ---- */
    if (di == 0x04E60001)
    {
        if (len < sizeof(Di_04E600_WhiteList_t)) return -1;
        memcpy(&g_param.whitelist, data, sizeof(Di_04E600_WhiteList_t));
        /*
         * TODO: 白名单更新后, 需要通知南向模块重新扫描逆变器.
         * 之前的采集数据可能失效, g_runtime.data_valid 应清0.
         */
        return sizeof(Di_04E600_WhiteList_t);
    }

    /* DI 未匹配 */
    return -1;
}


/* ============================================================================
 *  第6部分: 南向数据更新 — Pv_UpdateInvData()
 *
 *  南向任务通过 RS485/CAN 采集到逆变器数据后, 调用此函数写入缓存.
 *
 *  自动更新:
 *    1. 将全部变量写入 g_runtime.inv[inv_idx]
 *    2. 标记 data_valid = 1 (北向来读时以此判断数据是否有效)
 *    3. 更新在线逆变器数量
 *
 *  TODO: 在这里加上告警检查, 如电压越限 → 自动记录事件
 *        if (data->voltage.Va > g_param.volt_threshold.threshold)
 *            Pv_RecordVoltLimitEvent(...)
 *
 * ============================================================================ */
void Pv_UpdateInvData(uint8_t inv_idx, const Di_02E60F_AllVar_t *data)
{
    if (inv_idx >= PV_INV_MAX)
        return;  /* 索引越界防护 */

    /* 全部变量直接拷贝 — 一个 memcpy 搞定55字节 */
    memcpy(&g_runtime.inv[inv_idx], data, sizeof(Di_02E60F_AllVar_t));
    g_runtime.data_valid[inv_idx] = 1;  /* 标记有效, 北向可读 */

    /* 更新在线逆变器计数 (当新增更靠后的逆变器时) */
    if (inv_idx + 1 > g_runtime.valid_count)
    {
        g_runtime.valid_count = inv_idx + 1;
    }
}


/* ============================================================================
 *  第7部分: 事件记录
 *
 *  每种事件一个记录函数, 采用 FIFO 循环覆盖策略.
 *
 *  写入方式:
 *    memcpy(&g_evt_xxx[wr % PV_EVT_MAX], evt, size);
 *    wr++;
 *
 *  读取方式 (北向):
 *    DI低字节 N → 数组索引 N-1, 直接 memcpy 读出.
 *
 *  注意: 写指针无限递增 (uint8_t 溢出后绕回), 模除 PV_EVT_MAX 确定位置.
 *        这意味着超过50次后, 最旧的事件被覆盖.
 * ============================================================================ */

void Pv_RecordSwitchEvent(const Di_03E601_SwitchEvent_t *evt)
{
    memcpy(&g_evt_switch[g_evt_switch_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E601_SwitchEvent_t));
    g_evt_switch_wr++;
}

void Pv_RecordActiveRegEvent(const Di_03E603_ActiveRegEvent_t *evt)
{
    memcpy(&g_evt_active_reg[g_evt_active_reg_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E603_ActiveRegEvent_t));
    g_evt_active_reg_wr++;
}

void Pv_RecordReactiveRegEvent(const Di_03E605_ReactiveRegEvent_t *evt)
{
    memcpy(&g_evt_reactive_reg[g_evt_reactive_reg_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E605_ReactiveRegEvent_t));
    g_evt_reactive_reg_wr++;
}

void Pv_RecordPFRegEvent(const Di_03E607_PFRegEvent_t *evt)
{
    memcpy(&g_evt_pf_reg[g_evt_pf_reg_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E607_PFRegEvent_t));
    g_evt_pf_reg_wr++;
}

void Pv_RecordTimeSlotRegEvent(const Di_03E609_TimeSlotRegEvent_t *evt)
{
    memcpy(&g_evt_timeslot_reg[g_evt_timeslot_reg_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E609_TimeSlotRegEvent_t));
    g_evt_timeslot_reg_wr++;
}

void Pv_RecordVoltLimitEvent(const Di_03E611_VoltLimitEvent_t *evt)
{
    memcpy(&g_evt_volt_limit[g_evt_volt_limit_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E611_VoltLimitEvent_t));
    g_evt_volt_limit_wr++;
}

void Pv_RecordCommLostEvent(const Di_03E613_CommLostEvent_t *evt)
{
    memcpy(&g_evt_comm_lost[g_evt_comm_lost_wr % PV_EVT_MAX],
           evt, sizeof(Di_03E613_CommLostEvent_t));
    g_evt_comm_lost_wr++;
}


/* ============================================================================
 *  第8部分: 模块初始化 — Pv_DataInit()
 *
 *  APP启动时调用一次. 负责:
 *   1. 清空运行时缓存 (上电后数据无效, 等南向采集才有效)
 *   2. 从 EEPROM 加载参数配置 (掉电前保存的)
 *   3. (TODO) 从 Flash 恢复事件记录和运行时快照
 *
 *  注意: Inos_Comp_Storage_Read 的第2个参数是虚拟地址 (从0开始),
 *        Inos 组件已将 EEPROM/Flash 做统一编址.
 *        STORA_DEVICE_0 = 板载 EEPROM, STORA_DEVICE_1 = 板载 DataFlash.
 * ============================================================================ */
void Pv_DataInit(void)
{
    /* 清空运行时缓存 — 所有逆变器初始化为0 (data_valid=0) */
    memset(&g_runtime, 0, sizeof(g_runtime));

    /*
     * 从EEPROM加载参数.
     * 参数 g_param 整体读入: sizeof(PvParam_t) 约 600+ 字节.
     *
     * 注意: 首次上电时EEPROM为全FF, 需要在本函数后面做"出厂默认值"初始化.
     * TODO: 判断关键字段 (如 whitelist.count > 12) 决定是否写默认值.
     */
    Inos_Comp_Storage_Read(STORA_DEVICE_0, 0,
                            (void *)&g_param, sizeof(PvParam_t),
                            sizeof(PvParam_t));

    /*
     * TODO: 从Flash恢复事件记录和运行数据快照.
     *
     * 掉电恢复流程:
     *   Inos_Comp_Storage_Read(STORA_DEVICE_1, PV_FLASH_SNAPSHOT,
     *                           &g_runtime, sizeof(PvRuntime_t),
     *                           sizeof(PvRuntime_t));
     *   然后校验 g_runtime.head/tail 判断快照是否有效.
     */
}


/* ============================================================================
 *  第9部分: 任务主循环
 *
 *  这是 Photovoltaic 任务的核心 — 阻塞等待消息, 收到后处理.
 *
 *  循环结构:
 *    while(1) {
 *        rec = Inos_Task_Message_Rec(...);  // 阻塞, 有消息才往下走
 *        处理 rec;
 *        喂狗 + 事件处理;
 *    }
 *
 *  INOS_MAX_DELAY_MS (0xFFFFFFFF): 无限等待, 任务在有消息到达前一直睡眠,
 *  不占用CPU. 这是最节能的方式.
 *
 *  真实业务扩展:
 *    目前 Demo 只打日志. 完整流程:
 *
 *    收到 msg → 判断 ctrl_code:
 *      case 0x11(读数据):
 *        rsp_len = Pv_ReadData(msg.di, rsp_buf, sizeof(rsp_buf));
 *        通过消息队列把 rsp_buf 发回 NorthCommu
 *      case 0x14(写数据):
 *        Pv_WriteData(msg.di, payload_data, payload_len);
 *        写 EEPROM → 通知南向 → 构造应答消息发回
 *      case 0x1C(控制):
 *        解析控制命令 → 通知南向下发 → 记录事件
 * ============================================================================ */
void Task_Photovoltaic_Func(void *pvParameters)
{
    (void)pvParameters;
    PvMsg_NorthToPv_t msg;   /* 接收消息缓冲区 */
    int16_t rec_len;          /* 接收到的字节数 */

    /* ---- 初始化: 加载参数, 恢复状态 ---- */
    Pv_DataInit();

    Inos_Print("PV_App: Photovoltaic task started, waiting for DI...");

    while (1)
    {
        /*
         * ---- 第1步: 阻塞接收北向消息 ----
         *
         * Inos_Task_Message_Rec 参数:
         *   g_msg_north_to_pv          — 队列句柄
         *   &msg                       — 接收缓冲区
         *   sizeof(PvMsg_NorthToPv_t)  — 缓冲区大小(必须 >= 队列中最大消息)
         *   INOS_MAX_DELAY_MS          — 无限等待 (无消息时任务睡眠)
         *
         * 返回值: >0 = 收到的字节数, -1 = 缓冲区NULL.
         * 正常情况应该返回 sizeof(PvMsg_NorthToPv_t) = 5.
         *
         * 注意: 如果收到的大小不等于 sizeof(PvMsg_NorthToPv_t),
         *       说明消息格式不匹配 (可能是旧版本消息或其他模块发来的).
         */
        rec_len = Inos_Task_Message_Rec(g_msg_north_to_pv,
                                         (void *)&msg,
                                         sizeof(PvMsg_NorthToPv_t),
                                         INOS_MAX_DELAY_MS);

        /* ---- 第2步: 校验消息 ---- */
        if (rec_len == sizeof(PvMsg_NorthToPv_t))
        {
            /*
             * 消息完整 — 打印DI和控制码.
             *
             * 实际业务这里应该是:
             *   uint8_t rsp[256];
             *   int16_t len;
             *   if (msg.ctrl_code == 0x11) {
             *       len = Pv_ReadData(msg.di, rsp, sizeof(rsp));
             *   } else if (msg.ctrl_code == 0x14) {
             *       len = Pv_WriteData(msg.di, msg.data, msg.data_len);
             *   }
             *   // 把 rsp 发回 NorthCommu...
             */
            Inos_Print("Photo: <<< RECV DI=0x%08X  Ctrl=0x%02X",
                       msg.di, msg.ctrl_code);
        }
        else if (rec_len > 0)
        {
            /* 收到消息但大小不对 — 可能是协议版本不匹配 */
            Inos_Print("Photo: <<< RECV unknown size=%d (expected %d)",
                       rec_len, sizeof(PvMsg_NorthToPv_t));
        }
        else
        {
            /* 接收错误 (rec_len = -1, 缓冲区为NULL) */
            Inos_Print("Photo: <<< RECV error=%d", rec_len);
        }

        /* ---- 第3步: 系统维护 (每条循环必须调用) ---- */

        /*
         * 喂任务看门狗 — Photovoltaic 任务可能长时间阻塞在 Rec 上
         * (INOS_MAX_DELAY_MS), 但只要收到消息后调用此函数即可.
         * 约定: 15秒内至少调用一次. 如果主站轮询间隔 >15秒,
         * 需要额外机制 (如定时器事件) 定期喂狗.
         */
        Inos_Comp_TaskWdt_Reset();

        /*
         * 系统事件处理 — 掉电/复位/杀死 通知.
         *
         * 当收到 INOS_EVENT_PD (掉电) 时, 应在此处或回调中:
         *   1. 将 g_runtime 写入 Flash 快照
         *   2. 将 g_evt_xxx 中的最新事件写入 Flash
         *
         * 注意: 掉电后电容供电时间有限 (几十毫秒),
         *       只保存最关键的数据, 不要做擦除操作.
         */
        Inos_App_Event_Proc(&App_Event_Proc);
    }
}
