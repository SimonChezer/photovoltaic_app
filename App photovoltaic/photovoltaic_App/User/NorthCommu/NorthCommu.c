#include "main.h"
#include "NorthCommu.h"
#include "Pv_North3_Biz.h"




Os_Task_t NorthCommuHandle;
#define TASK_NCOMMU_STK_DEPTH (16 * 1024)
#define NORTHCOMMU_APP_WAIT_MS ((Os_Ums_t)500)
#define NORTHCOMMU_BIZ_WAIT_MS ((Os_Ums_t)1000)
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
 *   3. 填入北向业务消息, 通过 Common_MsgList 通道发送
 *   4. 等待 Photovoltaic 的应答, 封装645应答帧, 用 Inos_App_Message_Send 返回
 *
 * @param pvParameters 系统传入参数 (未使用)
 */
void Task_NCommu_Func(void *pvParameters)
{
    (void)pvParameters;

    Inos_Task_DelayMs(500);

    Inos_Print("PV_App：Task_NCommu_Func NorthCommu task started, will send test DIs...");

    while (1)
    {
        Pv_North3_Biz_Main_Proc(NORTHCOMMU_APP_WAIT_MS,
                                NORTHCOMMU_BIZ_WAIT_MS);
        Inos_Comp_TaskWdt_Reset();
        Inos_App_Event_Proc(&App_Event_Proc);
    }
}
