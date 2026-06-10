#define TEST_DRV_CAN_C

#include "main.h"

#include "Test_Drv_CAN.h"






/** 
  * @brief 扩展模组通信处理
  * @param[in]
  * @param[out]
  * @retval 
  * @note
  * @see
  * @par
  * @code
  * @endcode 
  */
void Test_Api_Drv_CAN(void)
{
  int16 Result = 0;
  Inos_CAN_Msg_t CanMsg;

  memset(G.SendCANBuf, 0, sizeof(G.SendCANBuf));
  memset(G.RecCANBuf, 0, sizeof(G.RecCANBuf));
  
  CanMsg.pucBuf = G.RecCANBuf;
  CanMsg.usBytes = sizeof(G.RecCANBuf);
  Result = Inos_Drv_SouthCAN_Rec(&CanMsg);
  if(Result > 0)
  {
    Inos_Print("CAN_Rec  Result:%d  Data:", Result);
    Inos_Print_Hex((uint8*)CanMsg.pucBuf, Result, 32);
        
    CanMsg.usBytes = Result;
    Result = Inos_Drv_SouthCAN_Send(&CanMsg);
    Inos_Print("CAN_Send  Result:%d  Data:", Result);
    Inos_Print_Hex((uint8*)CanMsg.pucBuf, CanMsg.usBytes, 32);
    
  }
  
}







#undef TEST_DRV_CAN_C
