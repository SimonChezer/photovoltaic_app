/**
 ******************************************************************************
 * @file    main.c
 * @brief   APP入口 — 系统启动, 创建消息队列, 启动三个子任务
 *
 * 这是光伏协议转换APP的主文件, 负责:
 *   1. main()           → 初始化内存池, 启动 Task_PVStart
 *   2. Task_PVStart_Func → 创建消息队列, 依次启动 NorthCommu / Photovoltaic / SouthManage
 *   3. App_Event_Proc    → 处理系统事件 (掉电/复位/杀死)
 *
 * 任务拓扑:
 *   main()
 *     └─ Task_PVStart       (启动任务, 优先级最低)
 *          ├─ Task_NCommu    (北向通信: 接收主站645帧 → 提取DI → 发消息队列)
 *          ├─ Task_Photovoltaic (核心处理: 收请求 → biz_cmd分发 → 读PvInverterData → 应答)
 *          └─ Task_SDevice   (南向管理: 通过RS485/CAN采集逆变器数据)
 *
 * 消息队列:
 *   双向通信统一使用 Common_MsgList 封装 (CommonUnits/Com_MsgList.h),
 *   按 COM_ID_NORTH / COM_ID_PVFUN / COM_ID_SOUTH 三元组自动路由.
 *   (后续扩展: pv_to_south / south_to_pv 两条南向链路)
 ******************************************************************************
 */

#include "main.h"
#include "NorthCommu/NorthCommu.h"
#include "Photovoltaic/Photovoltaic.h"
#include "SouthManage/SouthManage.h"
#include "CommonUnits/Com_MsgList.h"

/* 等待超时(ms), 用于非关键等待场景 */
#define MODULE_TASK_WAIT_MS ((Os_Ums_t)200)

/* ============================================================================
 *  消息队列
 *
 *  双向通信已统一使用 Common_MsgList 封装接口 (位于 CommonUnits/Com_MsgList.h):
 *    - Common_MsgList_Receive: 北向→PV（接收 biz_cmd）
 *    - Common_MsgList_Send:    PV→北向（应答处理结果）
 *
 *  Common_MsgList 底层在 Com_MsgList_Init() 中自动创建 4 个消息队列,
 *  按 COM_ID_NORTH / COM_ID_PVFUN / COM_ID_SOUTH 三元组路由.
 * ============================================================================ */

/* ============================================================================
 *  Task_PVStart 任务定义
 *
 * 这是APP的第一个用户任务, 负责初始化整个系统.
 * 栈深 16KB — 因为需要在栈上创建 16KB 的动态内存池.
 * 优先级 INOS_MIN_PRIO — 最低, 让其他任务优先执行.
 * ============================================================================ */
Os_Task_t PVStartHandle;
#define TASK_PVSTART_STK_DEPTH (16 * 1024)
void Task_PVStart_Func(void *pvParameters);
DEF_ONE_TASK(Task_PVStart, Task_PVStart_Func, TASK_PVSTART_STK_DEPTH, INOS_MIN_PRIO, 0);

/* ============================================================================
 *  动态内存池
 *
 *  电鸿丝路系统要求: 使用 Inos_Mem_Alloc 等函数前, 必须先调用
 *  Inos_Mem_Init 初始化内存池. PoolMutex 用于多任务并发保护.
 *
 *  注意: 小APP不能使用动态内存 (见系统调用手册 1.6节).
 *        本APP为大APP, APP_RAM_SIZE=64KB, 可以使用.
 * ============================================================================ */
uint8 Pool[16 * 1024];                     /* 16KB 内存池 */
Os_MutexSem_t PoolMutex = INOS_HANDLE_ERR; /* 内存池互斥锁 */

/**
 * @brief  系统事件回调函数
 *
 * 电鸿丝路系统要求每个子任务的主循环中调用 Inos_App_Event_Proc(&App_Event_Proc).
 * 当系统发生特定事件时, 会回调此函数通知APP.
 *
 * 三个事件的处理原则:
 *   - INOS_EVENT_PD (掉电): 尽快保存关键数据到 EEPROM/Flash
 *   - INOS_EVENT_RST (复位): 同上, 准备复位
 *   - INOS_EVENT_KILL (杀死): APP被系统终止前做清理
 *
 * @param ulEventBits 事件标志位, 用 & 运算判断具体事件
 */
void App_Event_Proc(Os_Ueventbits_t ulEventBits)
{
    Inos_Print("APP event callback, user handles event...");

    if (ulEventBits & INOS_EVENT_PD)
    {
        /*
         * 掉电事件: 电容还能撑几十毫秒, 抓紧把运行时数据写入Flash.
         * TODO: 调 Pv_SaveRuntimeToFlash() 保存 g_runtime 快照.
         */
        Inos_Print("PowerDown event");
    }

    if (ulEventBits & INOS_EVENT_RST)
    {
        /* 复位事件: 系统即将复位, 同上保存数据. */
        Inos_Print("Reset event");
    }

    if (ulEventBits & INOS_EVENT_KILL)
    {
        /* APP杀死事件: 系统要终止本APP, 做最后的清理工作. */
        Inos_Print("Kill event");
    }

    return;
}

/**
 * @brief  APP入口函数 (由系统调用, 类似于裸机的 main)
 *
 * 只做两件事:
 *   1. 初始化动态内存 (Inos_Mem_Init)
 *   2. 创建启动任务 (CREATE_ONE_TASK)
 *
 * 注意: main 中不能做耗时操作, 所有初始化放到 Task_PVStart 中.
 *
 * @param pvParameters 系统传入参数 (本APP未使用)
 * @return 0
 */
int main(void *pvParameters)
{
    (void)pvParameters;
    Inos_Print("PV_App: main() entered");

    /* 创建内存池互斥锁 */
    PoolMutex = Inos_Task_MutexSem_Create();

    /*
     * 初始化动态内存池.
     * 参数: Pool      — 内存池起始地址
     *       sizeof    — 内存池大小
     *       PoolMutex — 互斥锁句柄 (多任务保护)
     */
    Inos_Mem_Init(Pool, sizeof(Pool), PoolMutex);

    /* 配置485串口: 9600, 无校验, 8数据位, 1停止位 */
    Inos_Uart_Cfg_t uart_cfg = {
        .BaudRate = 6,
        .Parity = DEVICE_UART_NONE_PARITY,
        .WordLength = 8,
        .StopBits = 1,
        .ByteDelayMs = 30,
        .HwFlowCtl = 0x00,
    };
    Inos_Drv_South485Uart_Config(&uart_cfg);

    /* 创建 APP 启动任务 */
    PVStartHandle = CREATE_ONE_TASK(Task_PVStart);

    return 0;
}

/**
 * @brief  APP启动任务 — 消息队列初始化 + 子任务创建
 *
 * 执行顺序非常重要:
 *   1. 创建消息队列 (必须最先, 子任务启动后立即要用)
 *   2. 启动 NorthCommu  (北向通信)
 *   3. 启动 Photovoltaic (核心光伏处理)
 *   4. 启动 SouthManage  (南向设备管理)
 *
 * @param pvParameters 系统传入参数 (未使用)
 */
void Task_PVStart_Func(void *pvParameters)
{
    (void)pvParameters;
    Os_Task_t TaskNorth = 0;
    Os_Task_t TaskPV = 0;
    Os_Task_t TaskSouth = 0;

    Inos_Print("PV_App: Task_PVStart running...");

    /*
     * ===== 第1步: 创建消息队列 =====
     *
     * 消息队列通过 Common_MsgList 封装 (CommonUnits/Com_MsgList.h),
     * Com_MsgList_Init() 内部创建 4 个消息队列:
     *   N->PV / PV->N / S->PV / PV->S
     * 队列必须在子任务启动前创建，否则子任务访问时句柄无效.
     */

    Com_MsgList_Init();

    /*
     * ===== 第2步: 按顺序启动三个子任务 =====
     *
     * 每个 init_Task_xxx() 函数内部:
     *   - 调用 CREATE_ONE_TASK 创建任务
     *   - 返回任务句柄
     *
     * CREATE_ONE_TASK 是宏, 展开后调用 Inos 内核的任务创建函数.
     * 任务一旦创建就开始运行 (抢占式调度).
     */

    /* 北向通信任务: 接收主站645/698帧 → 提取DI → 发消息队列 */
    TaskNorth = init_Task_NCommu();
    Inos_Print("PV_App: NorthCommu task started, handle=%X", TaskNorth);

    /* 光伏核心处理任务: 收DI → 路由到对应数据 → 读写 → 应答 */
    TaskPV = init_Task_Photovoltaic();
    Inos_Print("PV_App: Photovoltaic task started, handle=%X", TaskPV);

    /* 南向设备管理任务: 通过RS485/CAN采集逆变器实际数据 */
    TaskSouth = init_Task_SDevice();
    Inos_Print("PV_App: SouthManage task started, handle=%X", TaskSouth);

    /*
     * ===== 第3步: 空闲循环 =====
     *
     * Task_PVStart 启动完子任务后进入空闲状态.
     * 必须循环调用:
     *   - Inos_Comp_TaskWdt_Reset() 喂狗 (否则15秒后系统判定任务死锁)
     *   - Inos_App_Event_Proc()     处理系统事件
     */
    while (1)
    {
        Inos_Task_DelayMs(1000);              /* 1秒循环一次即可 */
        Inos_Comp_TaskWdt_Reset();            /* 喂任务看门狗 */
        Inos_App_Event_Proc(&App_Event_Proc); /* 处理掉电/复位/杀死事件 */
    }
}
