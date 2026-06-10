#include "main.h"
#include "Test_All.h"



void LittleApp_Func(uint8 InitFlag,uint32 EventFlag,void* argv)
{
  uint64 Temp_Timer = 0;
  uint16 AppType = APP_TYPE;
  
  if(InitFlag == 0)                         ///< APP初始化，执行变量的初始化等操作
  {
    G.Data1 = 0;
    G.Data2 = 0;
    G.HeartTimer = 0;
    G.SendTimer = 0;
    Inos_Print("-------InitFlag: %d -----------EventFlag: %d ----argv:0x%x", InitFlag ,EventFlag, (uint32)argv);
    
  }
  else
  {
    Temp_Timer = Inos_MsCount_Get();
    if(Temp_Timer -  G.HeartTimer > 500)
    {
      G.HeartTimer = Temp_Timer;
      
      G.Data1 += 10;
      G.Data2 += 20;
      Inos_Print("AppType:0x%x Data1: %d -----------Data2: %d----------EventFlag: 0x%x-------------------------------------------------->",AppType, G.Data1, G.Data2, EventFlag);

    }
    
    Test_Api_App_Message();                   ///< APP级消息队列测试
    //Test_Api_Comp_Storage();
    //Test_Api_Drv_CAN();
    Inos_Comp_TaskWdt_Reset();
  }
  
  if(EventFlag == 1)          ///< 掉电事件处理
  {
    
  }
}




int main(int argc, char** argv)
{
  LittleApp_Func((*(uint8 *)argv[0]), (*(uint32 *)argv[1]), (void*)argv[2]);
  return 0;
}






