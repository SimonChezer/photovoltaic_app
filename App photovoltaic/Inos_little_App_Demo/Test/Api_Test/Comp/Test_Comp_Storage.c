#define TEST_COMP_STORAGE_C



#include "main.h"

#include "Test_Comp_Storage.h"





/** 
  * @brief 组件EEPROM储存测试用例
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
static void Test_Api_Comp_Storage_0(void)
{
  uint32 StorageSize = 0;
  uint16 Size = 256;
  int8 Result;

  StorageSize = Inos_Comp_Storage_GetSize(STORA_DEVICE_0);

  if(StorageSize <= 0)
  {
    ASSERT_FAILED();
  }
  
  memset(G.RecBuf, 0x00, sizeof(G.RecBuf));
  memset(G.SendBuf, 0x98, sizeof(G.SendBuf));
  
  Result = Inos_Comp_Storage_Write(STORA_DEVICE_0, 0, G.SendBuf, Size);
  if(Result <= 0)
  {
    ASSERT_FAILED();
  }

  Result = Inos_Comp_Storage_Read(STORA_DEVICE_0, 0, G.RecBuf, sizeof(G.RecBuf), Size);
  if(Result <= 0)
  {
    ASSERT_FAILED();
  }

  if(memcmp(G.SendBuf, G.RecBuf, Size) != 0)
  {
    ASSERT_FAILED();
  }
}


/** 
  * @brief 组件FLASH储存测试用例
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
static void Test_Api_Comp_Storage_1(void)
{
  uint32 StorageSize = 0;
  uint16 Size = 256;
  int8 Result;

  StorageSize = Inos_Comp_Storage_GetSize(STORA_DEVICE_1);

  if(StorageSize <= 0)
  {
    ASSERT_FAILED();
  }
  
  memset(G.RecBuf, 0x00, sizeof(G.RecBuf));
  memset(G.SendBuf, 0x89, sizeof(G.SendBuf));
  
  Result = Inos_Comp_Storage_Write(STORA_DEVICE_1, 0, G.SendBuf, Size);
  if(Result <= 0)
  {
    ASSERT_FAILED();
  }

  Result = Inos_Comp_Storage_Read(STORA_DEVICE_1, 0, G.RecBuf, sizeof(G.RecBuf),Size);
  if(Result <= 0)
  {
    ASSERT_FAILED();
  }

  if(memcmp(G.SendBuf, G.RecBuf, Size) != 0)
  {
    ASSERT_FAILED();
  }
  
}

/** 
  * @brief 组件储存测试用例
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
void Test_Api_Comp_Storage(void)
{
  
  Test_Api_Comp_Storage_0();
  Test_Api_Comp_Storage_1();
  
}







#undef TEST_COMP_STORAGE_C
