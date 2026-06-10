#define TEST_COMP_STORAGE_C



#include "Inos_Api.h"
#include "Pub_Test.h"
#include "Test_Comp_Storage.h"





#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Debug_Buf_Print
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif






typedef struct
{
  uint8 *pucReadBuf;
  uint8 *pucWriteBuf;
}S_Comp_Storage_Pool;
static S_Comp_Storage_Pool CompStoragePool = {(void *)0,(void *)0};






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
  static uint32 Offset = 0;
  uint32 StorageSize = 0;
  uint16 Size;
  static uint8 i = 0;
  int8 Result;

  StorageSize = Inos_Comp_Storage_GetSize(STORA_DEVICE_0);

  TEST_ASSERT(StorageSize > 0);
  
  if(StorageSize - Offset > TEST_COMP_STORAGE_BUF_SIZE)
  {
    Size = TEST_COMP_STORAGE_BUF_SIZE;
  }
  else
  {
    Size = StorageSize - Offset;
  }

  memset(CompStoragePool.pucReadBuf, 0x00, TEST_COMP_STORAGE_BUF_SIZE);
  memset(CompStoragePool.pucWriteBuf, i, TEST_COMP_STORAGE_BUF_SIZE);
  
  Result = Inos_Comp_Storage_Write(STORA_DEVICE_0,  Offset, CompStoragePool.pucWriteBuf, Size);
  TEST_ASSERT(Result == 1);

  Result = Inos_Comp_Storage_Read(STORA_DEVICE_0,  Offset, CompStoragePool.pucReadBuf, TEST_COMP_STORAGE_BUF_SIZE,Size);
  TEST_ASSERT(Result == 1);

  TEST_ASSERT(memcmp(CompStoragePool.pucWriteBuf, CompStoragePool.pucReadBuf, Size)==0);

  i++;
  if(i == 123)
  {
    i = 0;
  }
  Offset = Offset + Size;
  if(Offset >= StorageSize)
  {
    Offset = 0;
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
  static uint32 Offset = 0;
  uint32 StorageSize = 0;
  uint16 Size;
  static uint8 i = 0;
  int8 Result;

  StorageSize = Inos_Comp_Storage_GetSize(STORA_DEVICE_1);

  TEST_ASSERT(StorageSize > 0);
  
  if(StorageSize - Offset > TEST_COMP_STORAGE_BUF_SIZE)
  {
    Size = TEST_COMP_STORAGE_BUF_SIZE;
  }
  else
  {
    Size = StorageSize - Offset;
  }

  memset(CompStoragePool.pucReadBuf, 0x00, TEST_COMP_STORAGE_BUF_SIZE);
  memset(CompStoragePool.pucWriteBuf, i, TEST_COMP_STORAGE_BUF_SIZE);
  
  Result = Inos_Comp_Storage_Write(STORA_DEVICE_1,  Offset, CompStoragePool.pucWriteBuf, Size);
  TEST_ASSERT(Result == 1);

  Result = Inos_Comp_Storage_Read(STORA_DEVICE_1,  Offset, CompStoragePool.pucReadBuf, TEST_COMP_STORAGE_BUF_SIZE,Size);
  TEST_ASSERT(Result == 1);

  TEST_ASSERT(memcmp(CompStoragePool.pucWriteBuf, CompStoragePool.pucReadBuf, Size)==0);

  i++;
  if(i == 123)
  {
    i = 0;
  }
  Offset = Offset + Size;
  if(Offset >= StorageSize)
  {
    Offset = 0;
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
  
  TEST_CASE_TIMER_INIT();
  
  CompStoragePool.pucReadBuf = Inos_Mem_Alloc(TEST_COMP_STORAGE_BUF_SIZE);  //申请读动态内存，开发者可以选择用全局缓冲区
  CompStoragePool.pucWriteBuf = Inos_Mem_Alloc(TEST_COMP_STORAGE_BUF_SIZE); //申请写动态内存，开发者可以选择用全局缓冲区
  TEST_ASSERT(CompStoragePool.pucReadBuf != (void *)0);
  TEST_ASSERT(CompStoragePool.pucWriteBuf != (void *)0);

  while(1)
  {
    if(TEST_CASE_TIMEOUT_CHECK(TEST_Comp_Storage_TIME)) 
      break;
    
    Test_Api_Comp_Storage_0();
    Test_Api_Comp_Storage_1();
    
  }
  Inos_Mem_Free(CompStoragePool.pucReadBuf); 
  Inos_Mem_Free(CompStoragePool.pucWriteBuf);
}









#undef TEST_COMP_STORAGE_C
