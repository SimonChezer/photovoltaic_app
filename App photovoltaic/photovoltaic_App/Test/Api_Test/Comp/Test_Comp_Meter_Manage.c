#define TEST_COMP_METRR_MANAGE_C



#include "Inos_Api.h"
#include "Pub_Test.h"
#include "Test_Comp_Meter_Manage.h"





#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Debug_Buf_Print
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif








/** 
  * @brief 组件基表地址获取测试用例
  * @param[in] 
  * @param[out] 
  * @retval 
  * @note
  * @see
  * @par
  * @code
  *
  * @endcode 
  */
void Test_Api_Comp_Meter_Manage(void)
{
  uint8 MeterAddr[6];
  int8 Result;
  
  TEST_CASE_TIMER_INIT();
  
  while(1)
  {
    if(TEST_CASE_TIMEOUT_CHECK(TEST_Comp_Meter_Manage_TIME))               ///< 获取超时认为异常
    {
      TEST_ASSERT(0);
      break;
    }
    
    Result = Inos_Comp_Meter_GetAddr(MeterAddr, sizeof(MeterAddr));
    if(Result == 1)
    {
      Inos_Print("Test_App：成功获取到基表地址");
      Inos_Print_Hex(MeterAddr,sizeof(MeterAddr), 32);
      break;
    }
  }
  
}









#undef TEST_COMP_METRR_MANAGE_C
