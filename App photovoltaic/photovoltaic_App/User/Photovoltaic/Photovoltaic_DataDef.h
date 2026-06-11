/**
 ******************************************************************************
 * @file    Photovoltaic_DataDef.h
 * @brief   光伏数据标识(DI) — 数据结构直接映射 (依据协议附录E)
 *
 * 用法:
 *   Photovoltaic.c 里收到 DI, 直接 switch(DI) 找到对应结构体, 读写即可.
 *   不用查表, 不用路由, 一个 DI 对应一个结构体.
 ******************************************************************************
 */

#ifndef PHOTOVOLTAIC_DATA_DEF_H
#define PHOTOVOLTAIC_DATA_DEF_H

#include "Inos_Types.h"

#define PV_INV_MAX   12   /* 最多12台逆变器 */
#define PV_EVT_MAX   50   /* 事件最多存50条 */
#define PV_SLOT_MAX  2    /* 时段调节最多2个时段 */

/* ============================================================================
 *  公共小类型
 * ============================================================================ */

/* BCD时间: YYMMDDhhmmss, 6字节 */
typedef struct {
    uint8_t sec, min, hour, day, month, year;
} PvTime_t;

/* BCD时段: hhmm, 2字节 */
typedef struct {
    uint8_t min, hour;
} PvSlot_t;

/* ============================================================================
 *  02E6 变量类 — 一个结构体就是协议里一个数据块的全部内容
 * ============================================================================ */

/* DI 02E60101~02E6010C: 逆变器1~12 电压数据块 (6字节) */
typedef struct {
    uint16_t Va;  /* A相电压 XXX.X V */
    uint16_t Vb;  /* B相电压 XXX.X V */
    uint16_t Vc;  /* C相电压 XXX.X V */
} Di_02E601_Voltage_t;

/* DI 02E60201~02E6020C: 逆变器1~12 电流数据块 (9字节) */
typedef struct {
    uint8_t Ia[3];  /* A相电流 XXX.XXXX A */
    uint8_t Ib[3];  /* B相电流 XXX.XXXX A */
    uint8_t Ic[3];  /* C相电流 XXX.XXXX A */
} Di_02E602_Current_t;

/* DI 02E60301~02E6030C: 逆变器1~12 瞬时有功功率 (16字节) */
typedef struct {
    uint32_t P_total;  /* 瞬时总有功 XXX.XXXX kW, 最高位正负 */
    uint32_t Pa;       /* 瞬时A有功   XXX.XXXX kW */
    uint32_t Pb;       /* 瞬时B有功   XXX.XXXX kW */
    uint32_t Pc;       /* 瞬时C有功   XXX.XXXX kW */
} Di_02E603_ActivePower_t;

/* DI 02E60401~02E6040C: 逆变器1~12 瞬时无功功率 (16字节) */
typedef struct {
    uint32_t Q_total;  /* 瞬时总无功 XXX.XXXX kvar */
    uint32_t Qa;       /* 瞬时A无功   XXX.XXXX kvar */
    uint32_t Qb;       /* 瞬时B无功   XXX.XXXX kvar */
    uint32_t Qc;       /* 瞬时C无功   XXX.XXXX kvar */
} Di_02E604_ReactivePower_t;

/* DI 02E60501~02E6050C: 逆变器1~12 功率因数 (8字节) */
typedef struct {
    uint16_t PF_total;  /* 总功率因数 X.XXX */
    uint16_t PFa;       /* A相功率因数 X.XXX */
    uint16_t PFb;       /* B相功率因数 X.XXX */
    uint16_t PFc;       /* C相功率因数 X.XXX */
} Di_02E605_PowerFactor_t;

/* DI 02E60F01~02E60F0C: 逆变器1~12 所有变量 (55字节) */
typedef struct {
    Di_02E601_Voltage_t      voltage;       /*  6 字节 */
    Di_02E602_Current_t      current;       /*  9 字节 */
    Di_02E603_ActivePower_t  active_power;  /* 16 字节 */
    Di_02E604_ReactivePower_t reactive_power; /* 16 字节 */
    Di_02E605_PowerFactor_t  power_factor;  /*  8 字节 */
} Di_02E60F_AllVar_t;

/* 内存里存12台逆变器的实时数据, 北向来读直接从这里取 */
typedef struct {
    uint8_t               valid_count;              /* 实际在线的逆变器数 */
    Di_02E60F_AllVar_t    inv[PV_INV_MAX];          /* 逆变器1~12的所有变量 */
    uint8_t               data_valid[PV_INV_MAX];   /* 每台数据是否有效 1=有效 */
} PvRuntime_t;

/* ============================================================================
 *  04E6 参数类
 * ============================================================================ */

/* DI 04E60001: 逆变器白名单 (16字节, 按协议原始格式) */
typedef struct {
    uint8_t  count;                            /* 有效下挂数量 M */
    uint8_t  logic_addr[PV_INV_MAX];           /* 逻辑地址 01~0C */
    uint8_t  comm_addr[PV_INV_MAX][6];         /* 645格式通信地址 */
} Di_04E600_WhiteList_t;

/* DI 04E60101~04E601FF: 额定有功功率 (4字节), 数组[12]存12台 */
typedef uint32_t Di_04E601_RatedActivePower_t;   /* XXXX.XXXX kW */

/* DI 04E60201~04E602FF: 额定无功功率 (4字节) */
typedef uint32_t Di_04E602_RatedReactivePower_t;  /* XXXX.XXXX kvar */

/* DI 04E60301~04E603FF: 输出类型 (1字节) */
typedef uint8_t  Di_04E603_OutputType_t;          /* 0=单相 1=三相 */

/* DI 04E60401~04E604FF: 运行状态 (1字节) */
typedef uint8_t  Di_04E604_RunState_t;            /* 0=开机 1=关机 */

/* DI 04E60501~04E605FF: 有功功率调节值 (4字节) */
typedef uint32_t Di_04E605_ActivePowerSet_t;      /* XXXX.XXXX kW */

/* DI 04E60601~04E606FF: 无功功率调节值 (4字节) */
typedef uint32_t Di_04E606_ReactivePowerSet_t;    /* XXXX.XXXX kvar */

/* DI 04E60701~04E607FF: 功率因数调节值 (2字节) */
typedef uint16_t Di_04E607_PFSet_t;               /* X.XXX */

/* DI 04E60801~04E608FF: 有功百分比调节 (2字节) */
typedef uint16_t Di_04E608_ActivePctSet_t;        /* XXX.X % */

/* DI 04E60901~04E609FF: 无功百分比调节 (2字节) */
typedef uint16_t Di_04E609_ReactivePctSet_t;       /* XXX.X % */

/* DI 04E60A01~04E60AFF: 日发电量 (4字节) */
typedef uint32_t Di_04E60A_DailyGen_t;             /* XXXXXX.XX kWh */

/* DI 04E60B01~04E60BFF: 有功功率时段调节 (16字节) */
typedef struct {
    PvSlot_t  start[PV_SLOT_MAX];  /* 时段开始 hhmm */
    PvSlot_t  end[PV_SLOT_MAX];    /* 时段结束 hhmm */
    uint32_t  value[PV_SLOT_MAX];  /* 调控值 XXXX.XXXX kW */
} Di_04E60B_TimeSlotActive_t;

/* DI 04E60C01~04E60CFF: 有功百分比时段调节 (12字节) */
typedef struct {
    PvSlot_t  start[PV_SLOT_MAX];  /* 时段开始 hhmm */
    PvSlot_t  end[PV_SLOT_MAX];    /* 时段结束 hhmm */
    uint16_t  pct[PV_SLOT_MAX];    /* 百分比 XXX.X % */
} Di_04E60C_TimeSlotPct_t;

/* DI 04E63001: 通信异常事件触发阈值 (9字节) */
typedef struct {
    uint8_t  start[3];     /* 监测起始 hhmmss BCD */
    uint8_t  end[3];       /* 监测结束 hhmmss BCD */
    uint16_t interval;     /* 监测间隔 分钟 */
    uint8_t  max_per_day;  /* 日最大次数 */
} Di_04E630_CommThreshold_t;

/* DI 04E63002: 电压越限事件触发阈值 (5字节) */
typedef struct {
    uint16_t threshold;    /* 阈值 NNN.N V */
    uint8_t  duration[3];  /* 持续时间 NNNNN 秒 BCD */
} Di_04E630_VoltThreshold_t;

/* 参数存 EEPROM, 全部参数放一起方便读写 */
typedef struct {
    Di_04E600_WhiteList_t        whitelist;
    Di_04E601_RatedActivePower_t rated_active[PV_INV_MAX];
    Di_04E602_RatedReactivePower_t rated_reactive[PV_INV_MAX];
    Di_04E603_OutputType_t       output_type[PV_INV_MAX];
    Di_04E604_RunState_t         run_state[PV_INV_MAX];
    Di_04E605_ActivePowerSet_t   active_set[PV_INV_MAX];
    Di_04E606_ReactivePowerSet_t reactive_set[PV_INV_MAX];
    Di_04E607_PFSet_t            pf_set[PV_INV_MAX];
    Di_04E608_ActivePctSet_t     active_pct[PV_INV_MAX];
    Di_04E609_ReactivePctSet_t   reactive_pct[PV_INV_MAX];
    Di_04E60A_DailyGen_t         daily_gen[PV_INV_MAX];
    Di_04E60B_TimeSlotActive_t   timeslot_active[PV_INV_MAX];
    Di_04E60C_TimeSlotPct_t      timeslot_pct[PV_INV_MAX];
    Di_04E630_CommThreshold_t    comm_threshold;
    Di_04E630_VoltThreshold_t    volt_threshold;
} PvParam_t;

/* ============================================================================
 *  03E6 事件类 — 每种事件一个结构体
 * ============================================================================ */

/* DI 03E60001~03E600FF: 开关机控制事件总次数 (3字节) */
typedef uint8_t Di_03E600_SwitchCount_t[3];

/* DI 03E60101~03E60132: 开关机控制事件记录 (上1~50次) */
typedef struct {
    PvTime_t  occur_time;    /* 发生时刻 */
    PvTime_t  end_time;      /* 结束时刻 */
    uint8_t   evt_type;      /* 0=开机 1=关机 */
    uint8_t   result[PV_INV_MAX]; /* 每台调控结果 00成功 01未调 02失败 03不支持 04其他 */
} Di_03E601_SwitchEvent_t;

/* DI 03E60201~03E602FF: 有功功率控制事件总次数 (3字节) */
typedef uint8_t Di_03E602_ActiveRegCount_t[3];

/* DI 03E60301~03E60332: 有功功率控制事件记录 */
typedef struct {
    PvTime_t  occur_time;
    PvTime_t  end_time;
    uint8_t   evt_type;      /* 0=功率值 1=百分比 */
    uint8_t   result[PV_INV_MAX];
    uint32_t  value[PV_INV_MAX]; /* 调控值 kW 或 % */
} Di_03E603_ActiveRegEvent_t;

/* DI 03E60401~03E604FF: 无功功率控制事件总次数 (3字节) */
typedef uint8_t Di_03E604_ReactiveRegCount_t[3];

/* DI 03E60501~03E60532: 无功功率控制事件记录 (同上结构, 复用) */
typedef Di_03E603_ActiveRegEvent_t Di_03E605_ReactiveRegEvent_t;

/* DI 03E60601~03E606FF: 功率因数控制事件总次数 (3字节) */
typedef uint8_t Di_03E606_PFRegCount_t[3];

/* DI 03E60701~03E60732: 功率因数控制事件记录 */
typedef struct {
    PvTime_t  occur_time;
    PvTime_t  end_time;
    uint8_t   unused;
    uint8_t   result[PV_INV_MAX];
    uint16_t  pf_value[PV_INV_MAX];  /* X.XXX */
} Di_03E607_PFRegEvent_t;

/* DI 03E60801~03E608FF: 时段控制事件总次数 (3字节) */
typedef uint8_t Di_03E608_TimeSlotRegCount_t[3];

/* DI 03E60901~03E60932: 时段控制事件记录 */
typedef Di_03E603_ActiveRegEvent_t Di_03E609_TimeSlotRegEvent_t;

/* DI 03E61100: 电压越限事件总次数 (3字节) */
typedef uint8_t Di_03E611_VoltLimitCount_t[3];

/* DI 03E61101~03E61132: 电压越限事件记录 */
typedef struct {
    PvTime_t  occur_time;
    PvTime_t  end_time;
    uint16_t  exceed_Va, exceed_Vb, exceed_Vc;   /* 越限电压 XXX.X V */
    uint16_t  recover_Va, recover_Vb, recover_Vc; /* 恢复电压 XXX.X V */
} Di_03E611_VoltLimitEvent_t;

/* DI 03E61201~03E612FF: 通信异常事件总次数 (3字节) */
typedef uint8_t Di_03E612_CommLostCount_t[3];

/* DI 03E61301~03E61332: 通信异常事件记录 */
typedef struct {
    PvTime_t  occur_time;
    PvTime_t  end_time;
    uint8_t   inv_no;       /* 逆变器号 BCD 1-12 */
} Di_03E613_CommLostEvent_t;

/* ============================================================================
 *  02E601FF~02E605FF: "所有逆变器"聚合数据块
 *
 *  协议中 DI低字节=FF 表示读取所有逆变器对应数据
 *  直接用一个12单元数组存放
 * ============================================================================ */

/* DI 02E601FF: 所有逆变器电压 */
typedef Di_02E601_Voltage_t     Di_02E601FF_AllVoltage_t[PV_INV_MAX];

/* DI 02E602FF: 所有逆变器电流 */
typedef Di_02E602_Current_t     Di_02E602FF_AllCurrent_t[PV_INV_MAX];

/* DI 02E603FF: 所有逆变器瞬时有功 */
typedef Di_02E603_ActivePower_t Di_02E603FF_AllActivePower_t[PV_INV_MAX];

/* DI 02E604FF: 所有逆变器瞬时无功 */
typedef Di_02E604_ReactivePower_t Di_02E604FF_AllReactivePower_t[PV_INV_MAX];

/* DI 02E605FF: 所有逆变器功率因数 */
typedef Di_02E605_PowerFactor_t Di_02E605FF_AllPF_t[PV_INV_MAX];

#endif /* PHOTOVOLTAIC_DATA_DEF_H */
