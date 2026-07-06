#include "main.h"
#include "SouthManage.h"

#include "Test_All.h"

#include "pv_south.h"
#include "JinLang.h"
#include "HuaWei.h"
#include "Sungrow.h"
#include "GoodWe.h"


/* 调试测试宏: 定义则编译厂家切换测试代码, 注释则不编译 */
#define PV_SOUTH_TEST_SWITCH

/* 调试测试宏: 定义则编译设置指令测试代码, 注释则不编译 */
//  #define PV_SOUTH_TEST_SET

/* TASK_SDEVICE 南向设备管理任务 配置
 * 包括: 任务优先级 堆栈大小 任务函数体
 */
Os_Task_t SouthDeviceHandle;                                        ///< 任务句柄
#define TASK_SDEVICE_STK_DEPTH  (2*1024)                               ///< 任务堆栈大小
void Task_SDevice_Func( void * pvParameters );                      ///< 函数体申明
DEF_ONE_TASK(Task_SDevice,Task_SDevice_Func,TASK_SDEVICE_STK_DEPTH,INOS_MIN_PRIO,0);   
                                                                ///< Task_SDevice：任务名称
                                                                ///< Task_SDevice_Func：任务的函数体 指针
                                                                ///< 0x400：任务栈深度

Os_Task_t init_Task_SDevice(void)
{
      /* 注册所有厂家驱动 */
  JinLang_Register();
  HuaWei_Register();
  Sungrow_Register();
  GoodWe_Register();

  /* 设置默认厂家ID(后续可通过指令调用PvSouth_SetId动态切换) */
  PvSouth_SetId(PV_SOUTH_ID_SUNGROW);

    SouthDeviceHandle = CREATE_ONE_TASK(Task_SDevice);
    return SouthDeviceHandle;
}

/* Live Watch 调试变量: 在IAR Live Watch窗口中添加 g_watchData 可查看实时数据 */
#ifdef PV_SOUTH_TEST_SWITCH
PvInverterData_t g_watchData;
#endif

/** 
  * @brief 南向设备管理任务
  * @param[in] 
  * @param[out] 
  * @return
  * @note
  * @see
  * @par
  * @code
  * @endcode 
  */
void Task_SDevice_Func(void *pvParameters)
{
  ( void ) pvParameters;

  PvSouth_PollCtrl_t pollCtrl;

#ifdef PV_SOUTH_TEST_SWITCH
  uint8 testID = PV_SOUTH_ID_MAX;
  uint16 printCycleCnt = 0;
#endif

#ifdef PV_SOUTH_TEST_SET
  uint16 setCycleCnt = 0;
  uint8  setWaiting = 0;  /* 标记是否正在等待设置结果 */
#endif

  Inos_Print("Test_App：测试任务1 成功运行");

  // /* 配置485串口: 9600, 无校验, 8数据位, 1停止位 */
  // Inos_Uart_Cfg_t uart_cfg = {
  //   .BaudRate = 6,
  //   .Parity = DEVICE_UART_NONE_PARITY,
  //   .WordLength = 8,
  //   .StopBits = 1,
  //   .ByteDelayMs = 30,
  //   .HwFlowCtl = 0x00,
  // };
  // Inos_Drv_South485Uart_Config(&uart_cfg);

  /* 初始化Modbus状态机 */
  PvSouth_PollInit(&pollCtrl);

  /* 主循环 */
  while (1)
  {
#ifdef PV_SOUTH_TEST_SWITCH
    /* 只切换一次 */
    if (testID == 9)
    {
      PvSouth_SetId(testID);      // 切换厂家ID,业务代码用
      testID = PV_SOUTH_ID_MAX;
      PvSouth_SetDevAddr(0x06);   // 切换从机地址,业务代码用
    }
#endif

    /* Modbus状态机调度(每1000ms调用一次) */
    PvSouth_PollProcess(&pollCtrl);

#ifdef PV_SOUTH_TEST_SWITCH
  if (PvSouth_IsCycleComplete(&pollCtrl))
  {
    printCycleCnt++;
#ifdef PV_SOUTH_TEST_SET
    setCycleCnt++;  
#endif
    {
      const PvInverterData_t *pSrc = PvSouth_GetInverterDataRW();   // 获取逆变器数据,业务代码用
      if (pSrc != NULL)
      {
        /* 拷贝到全局变量供Live Watch查看 */
        memcpy(&g_watchData, pSrc, sizeof(PvInverterData_t));

        Inos_Print("=== 逆变器数据 [第%u轮] ===", printCycleCnt);
        Inos_Print("  A相电压=%u  B相电压=%u  C相电压=%u",
                    g_watchData.uPhaseA, g_watchData.uPhaseB, g_watchData.uPhaseC);
        Inos_Print("  A相电流=%u  B相电流=%u  C相电流=%u",
                    g_watchData.iPhaseA, g_watchData.iPhaseB, g_watchData.iPhaseC);
        Inos_Print("  总有功功率=%d  总无功功率=%d  总功率因数=%d",
                    g_watchData.totalActivePower, g_watchData.totalReactivePower,
                    g_watchData.totalPowerFactor);
        Inos_Print("  日发电量=%u  总发电量=%u",
                    g_watchData.todayEnergy, g_watchData.totalEnergy);
      }
    }
  }
#endif

#ifdef PV_SOUTH_TEST_SET
  /* 设置指令测试: 每2个完整抄读周期提交一条写寄存器指令, 循环执行 */
  if (!pollCtrl.setPending)
  {
    /* 之前有提交过且刚处理完, 打印结果 */
      if (setWaiting)
      {
        const PvSouth_SetResult_t *pResult = PvSouth_GetSetResult(&pollCtrl);   // 获取设置结果,业务代码用
        if (pResult != NULL)
        {
          if (pResult->success == INOS_TRUE)
          {
            Inos_Print("TEST_SET: 设置成功 retryUsed=%u respLen=%u",
                        pResult->retryUsed, pResult->responseLen);
          }
          else if (pResult->responseLen == 0)
          {
            Inos_Print("TEST_SET: 设置超时无应答 retryUsed=%u",
                        pResult->retryUsed);
          }
          else
          {
            Inos_Print("TEST_SET: 设置失败 success=%u retryUsed=%u respLen=%u",
                        pResult->success, pResult->retryUsed, pResult->responseLen);
          }
        }
        setWaiting = 0;
      }

    /* 每2个周期提交一次设置指令: 限功率99.9%
     * 注意: setCycleCnt在PV_SOUTH_TEST_SWITCH块中IsCycleComplete处累加 */
    if (setCycleCnt >= 2)
    {
      uint16 setData[2] = {0x00AA, 0x03E7};
      Os_Ubool_t ret = PvSouth_SubmitSetCmd(&pollCtrl, 0x10, 0x138E, setData, 2);   // 提交设置指令,业务代码用
      Inos_Print("TEST_SET: 提交限功率99.9%% %s", ret ? "成功" : "失败");
      setCycleCnt = 0;
      setWaiting = 1;
    }
  }
  else
  {
    /* 有设置指令在处理中, 不计数, 等待完成 */
  }
#endif

    /* 轮询间隔 */
    Inos_Task_DelayMs(PV_SOUTH_POLL_INTERVAL_MS);

    /* 看门狗和事件处理 */
    Inos_Comp_TaskWdt_Reset();
    Inos_App_Event_Proc(&App_Event_Proc);
  }
}