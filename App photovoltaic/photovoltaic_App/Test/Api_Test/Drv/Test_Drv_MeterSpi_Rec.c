#define TEST_DRV_METERSPI_REC_C


#include "Inos_Api.h"
#include "DLT645.h"
#include "Pub_Test.h"
#include "main.h"



#undef DEBUG_PRINT_EN
#define DEBUG_PRINT_EN

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Inos_Print
#define DEBUG_BUF_PRINT Debug_Buf_Print
#else
#define DEBUG_PRINT(...)
#define DEBUG_BUF_PRINT(...)
#endif





#define TEST_Drv_MeterSpi_Rec_TIME 100000                         //每次测试时长1000ms



uint8 Spi_Meter_Para_flag = 0;

S_Spi_Meter_Para Spi_Meter_Para = {0};



uint8_t Spi_Meter_Data_Recv(uint8_t *buf, uint32_t len)
{
  uint16_t data_len = 0;
  
  //判断帧头帧尾
  if (buf[0] != 0x68 || buf[len-1] != 0x16)
  {
    //Inos_Print("Spi_Meter_Data_Recv err: buf[0]:%02x, buf[7]:%02x, buf[len-1]:%02x \r\n", buf[0], buf[7], buf[len-1]);
    return 2;
  }
  //校验
  uint32_t num = 0,SumTemp = 0;
  for (int i=1; i<len-5; i++)
  {
    num += buf[i];
  }
  
  memcpy(&SumTemp, (buf + len - 5), 4);
  if (num != SumTemp)
  {
    //Inos_Print("Spi_Meter_Data_Recv err: num:%d, SumTemp:%d, FrameNo:%d\r\n", num, SumTemp, buf[4]);
    //Inos_Print_Hex(buf, len, 32);
    return 3;
  }
  //判断数据长度
  data_len = buf[2] + (buf[3] << 8);
  if ((data_len +2) != len)
  {
    return 4;
  }
  
  return 0;
}

uint8_t Spi_Meter_Data_Recv1(uint8_t *buf, uint32_t len)
{
  uint16_t data_len = 0;
  
  //判断帧头帧尾
  if (buf[0] != 0x68 || buf[len-1] != 0x16)
  {
    //Inos_Print("Spi_Meter_Data_Recv err: buf[0]:%02x, buf[7]:%02x, buf[len-1]:%02x \r\n", buf[0], buf[7], buf[len-1]);
    return 2;
  }
  //校验
  uint32_t num = 0,SumTemp = 0;
  for (int i=1; i<len-5; i++)
  {
    num += buf[i];
  }
  
  memcpy(&SumTemp, (buf + len - 5), 4);
  if (num != SumTemp)
  {
    Inos_Print("ASSERT Spi_Meter_Data_Recv err: num:%d, SumTemp:%d \r\n", num, SumTemp);
    Inos_Print_Hex(buf, len, 32);
    return 3;
  }
  //判断数据长度
  data_len = buf[2] + (buf[3] << 8);
  if ((data_len +2) != len)
  {
    return 4;
  }
  
  return 0;
}




static uint8 spi_data[DRV_METER_SPI_REVBUF_SIZE] = {0};

void Spi_Data_Func1(void)
{
  uint16 usSpiRecBufOff = 0;   //读SPI索引
  uint16 i = 0;
  uint8  first_flag = 1;
  uint16 meter_frame_len;
  uint8  Prev = 0, PrevTemp = 0;
  int32 ret, SearchLen;
  uint32 ulCwp;
  uint8 TestFlag = 0;
    
  
  while(1)
  {
    #if (APP_PROD_ID == 0x04 || APP_PROD_ID == 0x05)
      ret = Inos_Drv_MeterSpi_Rec_GetCwp(spi_data, usSpiRecBufOff, sizeof(spi_data), &ulCwp);
      // 计算本次可搜帧有效长度
      if(ulCwp > usSpiRecBufOff)
        SearchLen = ulCwp - usSpiRecBufOff;
      else
        SearchLen = (DRV_METER_SPI_REVBUF_SIZE - usSpiRecBufOff) + ulCwp;
    #else
      ret = Inos_Drv_MeterSpi_Rec(spi_data, usSpiRecBufOff, sizeof(spi_data));
      SearchLen = sizeof(spi_data);
    #endif
        
    if (ret <= 0)
    {
      continue;
    }
    
    for (i = 0; i < SearchLen; i++)
    {
      if (i + 2314 -1 >= SearchLen)
      {
        //Inos_Print("剩余不足一帧数据 i：%d", i);
        break;
      }
      
      if (spi_data[i] == 0x68 && ((spi_data[i+1]) == 0x31 || (spi_data[i+1]) == 0x33 || (spi_data[i+1]) == 0x34 || (spi_data[i+1]) == 0x35))//帧头
      {
        meter_frame_len = spi_data[i+2] + spi_data[i+3]*256;
        if(meter_frame_len > 5000 || meter_frame_len < 256)         //再大也不可能5K
        {
//          INOS_ASSERT_FAILED();
//          Inos_Print("frame_len:%d, FrameNo:%d",meter_frame_len,*(spi_data+i+4));
          continue;
        }
        meter_frame_len += 2;
        if(spi_data[i+ meter_frame_len -1] == 0x16)//帧尾
        {
          //解帧
          //数据处理  1个周期一个数据包  50Hz          
          ret = Spi_Meter_Data_Recv(spi_data+i, meter_frame_len);
          if (0 != ret)
          {
//            INOS_ASSERT_FAILED();
            continue;
          }
          //算这次序号和上次的差
          if (first_flag == 1)//第一次进入直接赋值
          {
            first_flag = 0;
            Prev = *(spi_data+i+4) - 1;
          }
          
          PrevTemp = Prev + 1;
          if((PrevTemp != *(spi_data+i+4)) && (TestFlag == 0))
          {
//            Inos_Print("usSpiRecBufOff:%d,ulCwp:%d,SearchLen%d",usSpiRecBufOff,ulCwp,SearchLen);
//            INOS_ASSERT_FAILED();
            TestFlag = 1;
            break;
          }
          TestFlag = 0;
          
//          Inos_Print("usSpiRecBufOff:%d,ulCwp:%d,SearchLen%d",usSpiRecBufOff,ulCwp,SearchLen);
          Inos_Print("Test_App：Meter_Spi FrameLen:%d, FrameNo:%d", meter_frame_len, *(spi_data+i+4));
          Prev = *(spi_data+i+4);
          if(PrevTemp != *(spi_data+i+4))
          {
            INOS_ASSERT_FAILED();
          }
          
          //读数据指针增加
          usSpiRecBufOff += meter_frame_len;
          if(usSpiRecBufOff >= DRV_METER_SPI_REVBUF_SIZE)
          {
            usSpiRecBufOff -= DRV_METER_SPI_REVBUF_SIZE;
          }
          
          i+=(meter_frame_len-1);
        }
      }
    }
    
  }
  
}











#undef TEST_DRV_METERSPI_REC_C

