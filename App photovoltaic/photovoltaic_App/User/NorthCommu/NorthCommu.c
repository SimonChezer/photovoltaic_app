/**
 ******************************************************************************
 * @file    NorthCommu.c
 * @brief   北向通信任务 — 接收主站645帧, 提取DI发给Photovoltaic
 *
 * ┌─────────── 真实场景下的完整数据流 ───────────┐
 * │                                              │
 * │  主站/集中器                                  │
 * │     │ 698/645帧 (载波通道/计量单元)           │
 * │     ▼                                         │
 * │  Inos_App_Message_Rec()  ← 接收APP层消息      │
 * │     │                                         │
 * │     ▼                                         │
 * │  645帧解析: 提取 地址域 + 控制码 + 数据标识   │
 * │     │                                         │
 * │     ▼                                         │
 * │  填入 PvMsg_NorthToPv_t 结构体                │
 * │     │                                         │
 * │     ▼                                         │
 * │  Inos_Task_Message_Send(g_msg_north_to_pv)    │
 * │     │                                         │
 * │     ▼                                         │
 * │  Photovoltaic 任务处理 → 应答                 │
 * │     │                                         │
 * │     ▼                                         │
 * │  Inos_App_Message_Send() → 返回给主站         │
 * │                                              │
 * └──────────────────────────────────────────────┘
 *
 * 当前 Demo 阶段: 模拟收到645读数据帧, 轮流发送测试DI.
 * 后续接入真实通信时, 替换 while(1) 中的模拟代码为真实帧解析.
 ******************************************************************************
 */

#include "main.h"
#include "NorthCommu.h"

/* ============================================================================
 *  Task_NCommu 任务定义
 *
 *  栈深 2KB — 北向任务只做帧解析和消息转发, 不需要大缓冲区.
 *  优先级 INOS_MIN_PRIO — 最低, 让 Photovoltaic 优先处理.
 *
 *  注意: 如果北向任务需要处理大帧(如文件传输), 需要增大栈深.
 * ============================================================================ */
Os_Task_t NorthCommuHandle;
#define TASK_NCOMMU_STK_DEPTH (2 * 1024)
void Task_NCommu_Func(void *pvParameters);
DEF_ONE_TASK(Task_NCommu, Task_NCommu_Func, TASK_NCOMMU_STK_DEPTH, INOS_MIN_PRIO, 0);


/**
 * @brief  创建北向通信任务 (由 Task_PVStart 调用)
 *
 * DEF_ONE_TASK 宏定义了任务的静态属性 (名称/函数/栈深/优先级/时间片),
 * CREATE_ONE_TASK 宏在运行时创建任务实例并启动调度.
 *
 * @return 任务句柄, 用于后续可能的任务管理 (删除/挂起等)
 */
Os_Task_t init_Task_NCommu(void)
{
    NorthCommuHandle = CREATE_ONE_TASK(Task_NCommu);
    return NorthCommuHandle;
}


/**
 * @brief  北向通信任务主函数
 *
 * Demo模式: 每3秒从测试数组中取一个DI, 构造消息发送到光伏任务.
 *
 * 真实模式替换步骤:
 *   1. 用 Inos_App_Message_Rec 接收APP层消息 (来自载波通道或计量单元)
 *   2. 解析消息中的645帧: 调用 Get_DLT645_Addr_PID_Ctrl_Proc 提取地址/DI/控制码
 *   3. 填入 PvMsg_NorthToPv_t, 调用 Inos_Task_Message_Send 发送
 *   4. 等待 Photovoltaic 的应答, 封装645应答帧, 用 Inos_App_Message_Send 返回
 *
 * @param pvParameters 系统传入参数 (未使用)
 */
void Task_NCommu_Func(void *pvParameters)
{
    (void)pvParameters;

    /*
     * 测试用DI数组 — 模拟主站依次读取以下数据:
     *   0x02E60101  光伏逆变器1的电压 (A/B/C三相, 共6字节)
     *   0x02E60201  光伏逆变器1的电流 (A/B/C三相, 共9字节)
     *   0x02E60301  光伏逆变器1的瞬时有功功率 (总+A/B/C, 共16字节)
     *   0x02E60F01  光伏逆变器1的所有变量 (电压+电流+有功+无功+功率因数, 55字节)
     *   0x04E60001  光伏逆变器白名单 (数量+12台地址)
     *   0x04E60401  光伏逆变器1的运行状态 (1字节: 0=开机, 1=关机)
     *
     * 完整DI定义参见: Photovoltaic_DataDef.h / 协议附录E
     */
    static const uint32_t test_di[] = {
        0x02E60101, /* 光伏逆变器1的电压 */
        0x02E60201, /* 光伏逆变器1的电流 */
        0x02E60301, /* 光伏逆变器1的瞬时有功功率 */
        0x02E60F01, /* 光伏逆变器1的所有变量 */
        0x04E60001, /* 光伏逆变器白名单 */
        0x04E60401, /* 光伏逆变器1的运行状态 */
    };
    uint8_t  test_idx = 0;  /* 当前发送到第几个测试DI */
    uint16_t ret;            /* Inos_Task_Message_Send 返回值 */

    /*
     * 延时500ms — 确保 Task_PVStart 里的 Inos_Task_Message_Create
     * 已经执行完毕. 如果队列还未创建就发送, 会因为句柄无效而失败.
     *
     * 更健壮的做法: 等待一个"队列就绪"事件标志, 这里简化处理.
     */
    Inos_Task_DelayMs(500);

    Inos_Print("PV_App: NorthCommu task started, will send test DIs...");

    while (1)
    {
        /* ================================================================
         *  第1步: 构造消息
         *
         *  消息内容:
         *    di       — DLT645数据标识 (4字节)
         *    ctrl_code— DLT645控制码 (1字节)
         *
         *  DLT645控制码定义 (详见 DLT645.h):
         *    0x11 = 读数据 (主站请求读电能表数据)
         *    0x14 = 写数据 (主站请求设置数据)
         *    0x1C = 控制命令 (拉合闸等)
         * ================================================================ */
        PvMsg_NorthToPv_t msg;
        msg.di        = test_di[test_idx];
        msg.ctrl_code = 0x11;  /* 0x11 = DLT645 读数据请求 */

        /* ================================================================
         *  第2步: 发送到消息队列
         *
         *  Inos_Task_Message_Send 参数:
         *    g_msg_north_to_pv      — 目标队列句柄
         *    &msg                   — 要发送的数据指针
         *    sizeof(PvMsg_NorthToPv_t) — 数据长度 (5字节)
         *    100                    — 队列满时最多等100ms
         *
         *  返回值:
         *    实际测试: 成功时返回入队字节数 (8).  失败时返回 INOS_FALSE(0).
         *    注意: 文档写返回 INOS_TRUE/INOS_FALSE, 但实际返回的是字节数.
         *    所以用 ret != INOS_FALSE 判断成功, 而非 ret == INOS_TRUE.
         *
         *  性能考虑:
         *    100ms 超时 — 如果 Photovoltaic 消费太慢导致队列满,
         *    宁可通过超时丢包也不无限阻塞, 避免北向任务被卡死.
         * ================================================================ */
        ret = Inos_Task_Message_Send(g_msg_north_to_pv,
                                      (void *)&msg,
                                      sizeof(PvMsg_NorthToPv_t),
                                      100);
        if (ret != INOS_FALSE)
        {
            Inos_Print("North: >>> SEND DI=0x%08X  OK (ret=%d)", msg.di, ret);
        }
        else
        {
            /*
             * 队列满 — 说明 Photovoltaic 处理不过来.
             * 可能原因: 数据量太大 / 任务优先级太低 / 处理函数太慢.
             * 排查方向: 增大 PV_MSG_QUEUE_SIZE / 提高 PV 任务优先级.
             */
            Inos_Print("North: >>> SEND DI=0x%08X  FAIL (ret=%d, queue full)", msg.di, ret);
        }

        /* ================================================================
         *  第3步: 切换到下一个测试DI
         *
         *  注意: 不管发送成功还是失败, idx都递增.
         *  如果发送失败, 可以在这里加重试逻辑:
         *    if (ret == INOS_FALSE) { continue; } // 不递增, 重试当前DI
         * ================================================================ */
        test_idx++;
        if (test_idx >= sizeof(test_di) / sizeof(test_di[0]))
        {
            test_idx = 0;  /* 轮完一圈, 回到第一个 */
        }

        /*
         * 延时3秒 — 模拟主站轮询间隔.
         * 真实场景: 主站轮询间隔由主站决定, 北向任务只需被动接收.
         * 这里用主动延时模拟.
         */
        Inos_Task_DelayMs(3000);

        /*
         * ===== 系统级任务要求 (每条任务循环必须调用) =====
         *
         * Inos_Comp_TaskWdt_Reset():
         *   喂任务看门狗. 系统为每个任务维护一个计数器,
         *   如果超过15秒未喂狗, 系统判定任务死锁并重启任务.
         *   约定: 每条子任务15秒内至少调用一次.
         *
         * Inos_App_Event_Proc(&App_Event_Proc):
         *   处理系统通知事件 (掉电/复位/杀死).
         *   系统要求每个子任务的主循环都必须调用此函数.
         */
        Inos_Comp_TaskWdt_Reset();
        Inos_App_Event_Proc(&App_Event_Proc);
    }
}
