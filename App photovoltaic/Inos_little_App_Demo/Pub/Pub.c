#define PUB_C

#include "Inos_Api.h"
#include "Pub.h"


#ifdef COMP_REDEF_EN
#ifndef COMP_REDEF_DIS
#line __LINE__ "INOS_PUB_C"
#endif
#endif

#ifdef DEBUG_PRINT_EN
#define DEBUG_PRINT Debug_Print
#else
#define DEBUG_PRINT(...)
#endif

//软件日期时间，用于版本号
const char App_Soft_Version_Date[] = __DATE__;
const char App_Soft_Version_Time[] = __TIME__;

extern const char App_Soft_Version;


const uint16 Crc_Table0[16]={0x0000,0x1021,0x2042,0x3063,0x4084,0x50a5,0x60c6,0x70e7,
                                0x8108,0x9129,0xa14a,0xb16b,0xc18c,0xd1ad,0xe1ce,0xf1ef};

const uint16 Crc_Table1[256]={ 
  0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
  0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
  0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
  0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
  0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
  0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
  0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
  0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
  0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
  0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
  0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
  0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
  0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
  0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
  0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
  0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
  0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
  0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
  0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
  0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
  0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
  0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
  0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
  0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
  0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
  0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
  0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
  0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
  0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
  0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
  0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
  0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0};


//BCDBCD,BCD10
uint8 Check_BCD_Data(void* pBCD, uint16 Len)
{
  uint16 i;
  uint8* p;

  p = (uint8 *) pBCD;

  for(i = 0; i < Len; i++)
  {
    if(!((p[i] & 0x0F) < 0x0A && (p[i] & 0xF0) < 0xA0))
    {
      return 0;
    }
  }
  return 1;
}


//遍历整个缓冲区，如果找到任何非零字节，就立即返回0。如果遍历完整个缓冲区都没有找到非零字节，那么就返回1，表示缓冲区全为0。
uint8 IsBufferAllZero(uint8 *buffer, uint32 length) {  
    for (size_t i = 0; i < length; i++) {  
        if (buffer[i] != 0) {  
            return 0;  
        }  
    }  
    return 1;  
}

//HexBCD
//Data
//pDst
//LenBCD
//pDst_StartDstLenpDstLenΧ:
//ASSERT(pDst>=pDst_Start && pDst+Len<=pDst_Start+DstLen);
void Hex2Bcd(uint32 Data, uint8* pDst, uint16 Len, uint8* pDst_Start, uint16 DstLen)
{
  uint8 Temp, i;

  if(!(pDst >= pDst_Start && pDst + Len <= pDst_Start + DstLen))//ж
  {
    ASSERT_FAILED();
    return;
  }

  i = 0;
  mem_set(pDst, 0, Len, pDst_Start, DstLen);//0
  while(Data != 0 && i < Len)
  {
    Temp = (uint8) (Data % 10);
    pDst[i] |= Temp;
    Temp = (uint8) ((Data / 10) % 10);
    pDst[i] |= (Temp << 4);
    Data = Data / 100;
    i++;
  }
}

//зHexBCD
//Data
//pDst
//LenBCD
//pDst_StartDstLenpDstLenΧ:
//ASSERT(pDst>=pDst_Start && pDst+Len<=pDst_Start+DstLen);
void S_Hex2Bcd(int32 Data, uint8* pDst, uint16 Len, uint8* pDst_Start, uint16 DstLen)
{
  uint8 Temp, i;
  uint8 S_Flag = 0;

  if(!(pDst >= pDst_Start && pDst + Len <= pDst_Start + DstLen))//ж
  {
    ASSERT_FAILED();
    return;
  }

  i = 0;
  if(Data < 0)
  {
    Data = 0 - Data;
    S_Flag = 1;//
  }

  mem_set(pDst, 0, Len, pDst_Start, DstLen);//0
  while(Data != 0 && i < Len)
  {
    Temp = Data % 10;
    pDst[i] |= Temp;
    Temp = (Data / 10) % 10;
    pDst[i] |= (Temp << 4);
    Data = Data / 100;
    i++;
  }
  if(1 EQ S_Flag)
  {
    *(pDst + Len - 1) |= 0x80;
  }//λ1
}

//BCDзλλ
int32 S_Bcd2Hex(uint8 Src[], uint8 SrcLen)
{
  int32 S_Data;
  uint8 Sign = 0, Temp;

  Temp = Src[SrcLen - 1];
  if((Src[SrcLen - 1] & 0x80) != 0)//?
  {
    Sign = 1;
  }

  Src[SrcLen - 1] = Src[SrcLen - 1] & 0x7F;//λ0

  S_Data = (int32) Bcd2Hex(Src, SrcLen);
  if(Sign EQ 1)
  {
    S_Data = 0 - S_Data;
  }
  Src[SrcLen - 1] = Temp;

  return S_Data;
}

//BCDHEX
//SrcBCD
//SrcLenBCD,SrcLen<=5BCDС0x9999999999
//HEX
uint32 Bcd2Hex(uint8 Src[], uint8 SrcLen)
{
  uint32 Data, i;
  uint8 Re;

  if(SrcLen > 5)//жSrcLen
    ASSERT_FAILED();
  Re = Check_BCD_Data(Src, SrcLen);
  if(Re EQ 0)//BCD
    ASSERT_FAILED();

  Data = 0;
  i = 0;
  while(i < SrcLen)
  {
    Data = Data * 100;
    Data += (Src[SrcLen - i - 1] & 0x0F) + ((Src[SrcLen - i - 1] & 0xF0) >> 4) * 10;
    i++;
  }
  return Data;
}

//Hex2Bcd
uint8 Hex2Bcd_Byte(uint8 Byte)
{
  if(Byte >= 100)
    ASSERT_FAILED();

  return (Byte % 10) + ((Byte / 10) << 4);
}

//Hex2Bcd
uint8 Bcd2Hex_Byte(uint8 Byte)
{
  uint8 Re;
  Re = Check_BCD_Data(&Byte, 1);
  if(Re EQ 0)
    ASSERT_FAILED();

  return (Byte & 0x0F) + ((Byte & 0xF0) >> 4) * 10;
}

//Hex2Bcd
void Hex2Bcd_Buf(void* pSrc, uint16 SrcLen, void* pDst, void* pDst_Start, uint16 DstLen)
{
  uint16 i;

  if(!((uint8 *) pDst >= (uint8 *) pDst_Start && (uint8 *) pDst + SrcLen <= (uint8 *) pDst_Start + DstLen))
  {
    ASSERT_FAILED();
    return;
  }

  for(i = 0; i < SrcLen; i++)
  {
    *((uint8 *) pDst + i) = Hex2Bcd_Byte(*((uint8 *) pSrc + i));
  }
}

//Hex2Bcd
void Bcd2Hex_Buf(void* pSrc, uint16 SrcLen, void* pDst, void* pDst_Start, uint16 DstLen)
{
  uint16 i;

  if(!((uint8 *) pDst >= (uint8 *) pDst_Start && (uint8 *) pDst + SrcLen <= (uint8 *) pDst_Start + DstLen))
  {
    ASSERT_FAILED();
    return;
  }

  for(i = 0; i < SrcLen; i++)
  {
    *((uint8 *) pDst + i) = Bcd2Hex_Byte(*((uint8 *) pSrc + i));
  }
}


/*"**************************************************************************			
将  一个HEX码，转换成 2字节ASCII 字符串。
**************************************************************************"*/
const uint8 HEX_TO_CHAR[]={'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
/*"**************************************************************************			
顺序将  HEX码串，转换成  ASCII 字符串。
低位在前，高位在后
如 顺序0X01 0X23 0X45 0X67-----> ‘0’ ‘1’ '2' '3' '4' '5' '6' '7'
**************************************************************************"*/
uint16 Hex1_To_Ascii2_Buf(uint8 *Src,uint16 SrcLen,uint8 *Dst,uint16 MaxDstLen)
{
  uint16 i;
  uint8 Temp;
  uint16 DstLen=0;
  
  if(MaxDstLen <2)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  if(MaxDstLen<SrcLen*2)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  for(i=0;i<SrcLen;i++)
  {
     //高位
    Temp=(Src[i]&0xF0)>>4;    
    Dst[DstLen++]=HEX_TO_CHAR[Temp];
    
    //低位
    Temp=Src[i]&0x0F;
    Dst[DstLen++]=HEX_TO_CHAR[Temp];
  }  
  
  return DstLen;
}

/*"**************************************************************************			
倒序将  HEX码串，转换成  ASCII 字符串。
低位在前，高位在后
如 顺序0X01 0X23 0X45 0X67-----> ‘6’ ‘7’ '4' '5' '2' '3' '0' '1'
**************************************************************************"*/
uint16 Revs_Hex1_To_Ascii2_Buf(uint8 *Src,uint16 SrcLen,uint8 *Dst,uint16 MaxDstLen)
{
  uint16 i;
  uint8 Temp;
  uint16 DstLen=0;
  
  if(MaxDstLen <2)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  if(MaxDstLen<SrcLen*2)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  for(i=0;i<SrcLen;i++)
  {
    //高位
    Temp=(Src[SrcLen-1-i]&0xF0)>>4;    
    Dst[DstLen++]=HEX_TO_CHAR[Temp];
    
    //低位
    Temp=Src[SrcLen-1-i]&0x0F;
    Dst[DstLen++]=HEX_TO_CHAR[Temp];
  }  
  
  return DstLen;  
}



//BCD
//pData0BCD
//pData1BCD
//pDst,pData0-pData1=pDst
//LenBCD
//pDst_StartDstLenpDstLenΧ
void Bcd_Dec(uint8 Type, uint8* pData0, uint8* pData1, uint8 Len, uint8* pDst, uint8* pDst_Start, uint16 DstLen)
{
  uint32 Data0, Data1;
  int32 S_Data0, S_Data1;

  if(Type EQ S_INTU)
  {
    Data0 = Bcd2Hex(pData0, Len);
    Data1 = Bcd2Hex(pData1, Len);

    if(Data0 >= Data1)//
    {
      Hex2Bcd(Data0 - Data1, pDst, Len, pDst_Start, DstLen);
    }
    else
    {
      ASSERT_FAILED();
      Hex2Bcd(0, pDst, Len, pDst_Start, DstLen);
    }
  }
  else if(Type EQ S_INTS)
  {
    S_Data0 = S_Bcd2Hex(pData0, Len);
    S_Data1 = S_Bcd2Hex(pData1, Len);

    S_Hex2Bcd(S_Data0 - S_Data1, pDst, Len, pDst_Start, DstLen);
  }
  else
  {
    ASSERT_FAILED();
  }
}

uint8 Get_Array_Bit(uint8 Src[], uint16 Bit)
{
  return _GET_BIT(Src[Bit / 8], Bit % 8);
}

void Set_Array_Bit(uint8 Dst[], uint16 Dst_Len, uint16 Bit, uint8 Value)
{
  if((Bit / 8) >= Dst_Len)
  {
    ASSERT_FAILED();
    return;
  }
  
  if(Value)
    _SET_BIT(Dst[Bit / 8], Bit % 8);
  else
    _CLR_BIT(Dst[Bit / 8], Bit % 8);
}

//У
uint32 Sum_Bytes(uint8 Src[], uint16 SrcLen)
{
   uint16 i;
   uint32 Sum;

   Sum = 0;
   for(i = 0; i < SrcLen; i ++)
     Sum += Src[i];

   return Sum;

}



//memcpy函数
//pDst表示目标缓冲区
//pSrc表示源缓冲区
//SrcLen表示拷贝长度
//pDst_Start和DstLen一起限制pDst和SrcLen的范围
//必须满足ASSERT(A_WARNING,(uint8 *)pDst>=(uint8 *)pDst_Start && (uint8 *)pDst+SrcLen<=(uint8 *)pDst_Start+DstLen);
//失败返回0，成功返回1
uint8 OS_memcpy(void *pDst,void *pSrc,uint32 SrcLen,void *pDst_Start,uint32 DstLen)
{
  if(!((uint8 *)pDst>=(uint8 *)pDst_Start && (uint8 *)pDst+SrcLen<=(uint8 *)pDst_Start+DstLen))//pDst必须满足的条件
  {
    ASSERT_FAILED();
    return 0;
  }
  memcpy(pDst,pSrc,SrcLen);
  return 1;
}

//memset函数
//pDst表示目标缓冲区
//Value表示需要设置的值
//SetLen表示置数长度
//pDst_Start和DstLen一起限制pDst和SetLen的范围
//必须满足ASSERT(A_WARNING,(uint8 *)pDst>=(uint8 *)pDst_Start && (uint8 *)pDst+SetLen<=(uint8 *)pDst_Start+DstLen);
//失败返回0，成功返回1
uint8 OS_memset(void *pDst, uint8 Value,uint32 SetLen,void *pDst_Start,uint32 DstLen)
{
  if(!((uint8 *)pDst>=(uint8 *)pDst_Start && (uint8 *)pDst+SetLen<=(uint8 *)pDst_Start+DstLen))//pDst必须满足的条件
  {
    ASSERT_FAILED();
    return 0;
  }
  memset(pDst,Value,SetLen);
  return 1;
}

//pDst目标缓冲区
//pSrc源缓冲区
//SrcLen复制长度
//pDst_Start目标起始
//DstLen目标最大长度
//执行成功返回1，失败返回0
uint8 mem_cpy(void *pDst, void *pSrc,uint32 SrcLen,void *pDst_Start,uint32 DstLen)
{
  if(pDst EQ (void *)0 || pSrc EQ (void *)0)
  {
    ASSERT_FAILED();
    return 0;
  }

  return OS_memcpy(pDst, pSrc, SrcLen, pDst_Start, DstLen);
}

//pDst目标缓冲区
//Value置的值
//SetLen置的长度
//pDst_Start目标起始
//DstLen目标最大长度
//执行成功返回1，失败返回0
uint8 mem_set(void *pDst, uint8 Value,uint32 SetLen,void *pDst_Start,uint32 DstLen)
{
  if(pDst EQ (void *)0)
  {
    ASSERT_FAILED();
    return 0;
  }

  return OS_memset(pDst, Value, SetLen, pDst_Start, DstLen);
}

//pDst目标缓冲区
//pSrc源缓冲区
//pDst_Start目标起始
//DstLen目标最大长度
//执行成功返回1，失败返回0
uint8 str_cpy(char *pDst, char *pSrc,void *pDst_Start, uint32 DstLen)
{
  uint16 SrcLen;

  if(pDst EQ (void *)0 || pSrc EQ (void *)0)
  {
    ASSERT_FAILED();
    return 0;
  }

  SrcLen = strlen(pSrc) + 1;

  return OS_memcpy(pDst, pSrc, SrcLen, pDst_Start, DstLen);
}

/***********************************************************************
函数功能：检查Src的Len长度数据，全和Byte相等？
入口：无
出口：1------Src内容都是Byte；0--------不全是
***********************************************************************/
uint8 CHeck_Same_Byte(uint8 *Src,uint8 Byte,uint16 Len)
{
  uint16 i;
  
  for(i=0;i<Len;i++)
  {
    if(Src[i]!=Byte)
      return 0;    
  }  
  return 1;   
}
/***********************************************************************
函数功能：检查Src的Len长度数据，全和Byte相等？
入口：无
出口：1------Src内容都是Byte；0--------不全是
***********************************************************************/
uint8 CHeck_Same_Buf(uint8 *Src,uint8 *Dst,uint16 Len)
{
  uint16 i;
  
  for(i=0;i<Len;i++)
  {
    if(Src[i]!=Dst[i])
      return 0;    
  }  
  return 1;   
}
/**********************************************************************************
函数功能：根据buf，按照1/2/4自己的选择得出校验和
入口：
Src-------------源buf
SrcLen----------源buf的字节长度
ByteGroup-------以1/2/4自己为整体算出累加的校验和
Dst-------------目标缓冲区
DstLen-----------目标缓冲区的字节长度
出口：1---------读成功，读比较正确;0--------表示失败
**********************************************************************************/
uint8 Get_Buf_MulitByte_Sum(uint8 *Src,uint16 SrcLen,uint8 ByteGroup,uint8 *Dst,uint8 DstLen)
{
  //uint8 Flag;
  uint8 temp1 = 0;
  uint16 temp2 = 0;
  uint32 temp3 = 0;
  uint16 i;
 
  //if(ByteGroup!=1 || ByteGroup!=DstLen || (SrcLen%ByteGroup)) //整数字节
  if(ByteGroup!=DstLen) //整数字节
    DEBUG_PRINT("Get_Buf_MulitByte_Sum Function Error!");   

  for(i=0;i<SrcLen;i++)
  {
    switch(ByteGroup)
    {
    case 1:
      temp1+=*(Src+i);
      break;
    case 2:
      break;
    case 4:
      temp3+=*(Src+i);
      break;
    }    
  }
  
  switch(ByteGroup)
  {
    case 1:
      *Dst=temp1;
      break;
    case 2:
      mem_cpy(Dst,&temp2,sizeof(temp2),Dst,2);
      break;
    case 4:
      mem_cpy(Dst,&temp3,sizeof(temp3),Dst,4);
      break;
  }    
  return 1;
}
/**********************************************************************************
函数功能：取3数中最大数字
入口：3数
出口：最大
**********************************************************************************/
uint32 Get_Max_Num(uint32 a,uint32 b,uint32 c)
{
			
      if((a>=b)&&(a>=c))	return a;
      if((b>=a)&&(b>=c))	return b;
            
      return c;
}
/**********************************************************************************
函数功能：取3数中最大数字
入口：3数
出口：最大
**********************************************************************************/
uint32 Get_Min_Num(uint32 a,uint32 b,uint32 c)
{
			
      if((a<=b)&&(a<=c))	return a;
      if((b<=a)&&(b<=c))	return b;
      
      return c;
}

/*"************************************************			
buf的异或结果运算
************************************************"*/
uint8 Cal_Buf_Xor(uint8 *pBuf,uint16 Len)
{
    uint8  result;
    uint16 i;        
    
    result = pBuf[0];
    
    for(i=1;i<Len;i++)
      result ^= pBuf[i];
    
    return result;
}
/*"************************************************			
buf的异或结果,再取反运算
************************************************"*/
uint8 Cal_Buf_Xor_Neg(uint8 *pBuf,uint16 Len)
{
    uint8  result;
    result = Cal_Buf_Xor(pBuf,Len);	
    result = (uint8)(~result);
    return result;
}

/*"**************************************************************************			

**************************************************************************"*/
void *Bin_Search(const void *key, const void *base, uint16 num, uint16 size,\
		  int16 (*cmp)(const void *key, const void *elt), uint16 *pIndex)
{
	uint16 start = 0, end = num, mid = 0;
	int16 result;

	while (start < end) {
		mid = start + (end - start) / 2;

		result = cmp(key, (uint8 *)base + (uint32)mid * size);//传进来的key就是比较的key
		if (result < 0)
	          end = mid;
		else if (result > 0)
		  start = mid + 1;
		else
                {
                  *pIndex = mid;
	          return (uint8 *)base + (uint32)mid * size;
                }
	}

	return (void *)0;
}

uint32 Sum_4Bytes(uint8 Src[], uint16 SrcLen)
{
  uint32 CS = 0;
  uint16 i;

  for(i = 0; i < SrcLen; i ++)
  {
    CS += Src[i]; 
  }
  return CS;
}

//数据反序
void Reverse_Data(uint8 *data, uint16 len)
{
  uint8 c_temp;
  uint8 *pc_temp;
  uint16 i;
  
  pc_temp=data;
  pc_temp+=len-1;
  for(i=0;i<len/2;i++)
  {
    c_temp=*data;
    *data=*pc_temp;
    *pc_temp=c_temp;
    data++;
    pc_temp--;
  }  
}

//10的a次方
uint64 Pow_10x(uint8 a)
{
  uint8 i; 
  uint64 Val = 1; 

  for(i = 0; i < a; i ++)
  {
    Val = Val * 10;
  } 
  return Val;
}

//Val的a次方
uint32 Pow_Int(uint32 Val, uint8 a)
{
  uint8 i; 
  uint32 Val1 = 1; 

  for(i = 0; i < a; i ++)
  {
    Val = Val * Val;
  } 
  Val1 = Val;
  return Val1;
}

/**********************************************************************************
功能： 将十进制数，转换为 字符串， 如1234------>"1234"
入口： MaxSize表示Dst存放的最大字节数
出口：
返回： 0-失败，非0--成功(返回的字符串长度)
**********************************************************************************/
const unsigned char bcd2ascii[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
//static unsigned char ascii2bcd1[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
//static unsigned char ascii2bcd2[6] = { 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };

uint32 BCD2ASC(uint8 *bcd, uint8 *asc, uint32 len)
{
  unsigned char c = 0;
  unsigned char i;
  
  
  for (i = 0; i < len; i++) {
    
    c = *bcd >> 4;
    *asc++ = bcd2ascii[c];
    
    c = *bcd & 0x0f;
    *asc++ = bcd2ascii[c];
    bcd++;
  }
  *asc='\0';
  
  return 0;
}

const double eps = 1e-2;

void float_to_str(char *str,double num)
{
  int high;//float_整数部分  
  double low;//float_小数部分 
  char *start=str;
  int n=0;
  char ch[20];
  int i;
  high=(int)num;
  low=num-high;
  
  while(high>0){
    ch[n++]='0'+high%10;
    high=high/10;
  }
  
  for(i=n-1;i>=0;i--){
    *str++=ch[i];
  }
  
  num -= (int)num;
  double tp = 0.1;
  *str++='.';
  
  while(num > eps){//精度限制 
    num -= tp * (int)(low * 10);
    tp /= 10;
    *str++='0'+(int)(low*10);
    low=low*10.0-(int)(low*10);
  }
  *str='\0';
  str=start;
}


/**********************************************************************************
功能： 将十进制数，转换为 字符串， 如1234------>"1234"
入口： MaxSize表示Dst存放的最大字节数
出口：
返回： 0-失败，非0--成功(返回的字符串长度)
**********************************************************************************/
uint8 DecToString(uint8 *Dst,uint32 BcdValue,uint8 MaxSize)
{
  uint8 num=0,i;
  uint32 temp,pownum;
  
  temp=BcdValue;
  while(temp/10)
  {
    temp/=10;
    num++;        //获取位数
  }
  if(num+1>MaxSize)
    return 0;
  
  temp=BcdValue;
  for(i=num;i>0;i--)
  {
    pownum=(uint32)Pow_10x(i);
    Dst[i]=(temp/pownum)+0x30;
    temp=temp-(temp/pownum)*pownum;
  }
  Dst[0]=temp+0x30;    
  Reverse_Data(Dst,num+1);
  Dst[num+1]=0;     //最后一字节补0
  return num+1;
}

uint8 Atoi_BufLen(uint8 *Src,uint16 SrcLen,uint8 *dst)  //仅限制0~255长度,将子串"123"转换为123
{
  uint8 pos=0,num=0;
  uint16 i;
  uint32 result=0;
  for(i=0;i<SrcLen;i++)
  {
    if((Src[i]>='0')&&(Src[i]<='9'))
    {
      pos=i;
      break;      
    }      
  }
  
  for(i=pos;i<SrcLen;i++)
  {
    if((Src[i]>='0')&&(Src[i]<='9'))
    {
      num++;  //获取位数
    }
    else
      break;
   }  
    if(0==num)
      return 0;
  
  for(i=0;i<num;i++)
  {
    result+=(Src[i+pos]-0x30)*Pow_10x(num-1-i);   
  }  
  *dst=result;
  return 1;
}

/**********************************************************************************
功能： 可打印字符串转换为字节数据
如："C8329BFD0E01" --> {0xC8, 0x32, 0x9B, 0xFD, 0x0E, 0x01}
pSrc: 源字符串指针
pDst: 目标数据指针
nSrcLength: 源字符串长度
MaxDstLen:目标缓冲区，从 pDst 开始的最大字节
返回: 目标数据长度
**********************************************************************************/
uint16 StringsToBytes(uint8* pSrc, uint8* pDst, uint16 nSrcLength,uint16 MaxDstLen)
{
  uint16 i;
  
  //目标长度太短，数据放不下：目标缓冲区溢出了
  if(MaxDstLen < nSrcLength/2)
  {
    ASSERT_FAILED();
    return 0;
  }
  
  
  for(i=0; i<nSrcLength; i+=2)
  {          
      // 输出高4位
      if(*pSrc>='0' && *pSrc<='9')
      {
              *pDst = (*pSrc - '0') << 4;
              
      }
      else if(*pSrc>='A' && *pSrc<='F')
      {
              *pDst = (*pSrc - 'A' + 10) << 4;
      }
      else
      {
              *pDst = (*pSrc - 'a' + 10) << 4;
      }  

      pSrc++;

      // 输出低4位
      if(*pSrc>='0' && *pSrc<='9')
      {
              *pDst |= *pSrc - '0';

      }
      else if(*pSrc>='A' && *pSrc<='F')
      {
              *pDst |= *pSrc - 'A' + 10;
      }
      else
      {
              *pDst |= *pSrc - 'a' + 10;        
      }
      pSrc++;
      pDst++;
  }
  // 返回目标数据长度
  return nSrcLength / 2;
}
/**********************************************************************************
功能：字节数据转换为可打印字符串
如：{0xC8, 0x32, 0x9B, 0xFD, 0x0E, 0x01} --> "C8329BFD0E01"
pSrc: 源数据指针
pDst: 目标字符串指针
nSrcLength: 源数据长度
返回: 目标字符串长度
**********************************************************************************/
uint16 BytesToStrings(uint8* pSrc, uint8* pDst, uint16 nSrcLength,uint16 MaxDstLen)
{
    uint16 i;
    uint8 temptab[18];
    
    //目标长度太短，数据放不下：目标缓冲区溢出了
    if(MaxDstLen < nSrcLength*2)
    {
      ASSERT_FAILED();
      return 0;
    }
  
    strcpy((char *)temptab,(char *)("0123456789ABCDEF"));    
    for(i=0;i<nSrcLength;i++)
    {
            *pDst++=temptab[*pSrc>>4];// 输出低4位
            *pDst++=temptab[*pSrc&0x0f];// 输出高4位
            pSrc++;
    }
    *pDst = 0x00;
    return (uint16)(nSrcLength*2);
}
/*******************************************************************************/	
uint8 Get_Bits_Nums(uint32 data,uint8 Bit)
{
  uint8 i,num;
  
  num=0;
  
  for(i=0;i<32;i++)
  {
    if(Bit == _GET_BIT(data,i))
      num++;
  }
  
  return num;
}

/*******************************************************************************/
// child的所有 bit 1 ，是否全部包含在 father 中
uint8 Judge_Bits_Logic(uint32 father,uint32 child)
{
  uint8 i;

  for(i=0;i<32;i++)
  {
    if(_GET_BIT(child,i))
    {
      if(0 == _GET_BIT(father,i))
        return 0;
    }
  }
  
  return 1;
}
extern void PT_Timer_Proc(uint32 Ms);
/*
void Pub_Timer_Proc(uint32 Ms)
{
#ifdef MS_TIMER
   Pub_Timer.Ms += Ms;
#endif

#ifdef MS5_TIMER
   Pub_Timer.Ms5_Counts += Ms;
   if(Pub_Timer.Ms5_Counts >= 5)
   {
     Pub_Timer.Ms5_Counts = 0;
     Pub_Timer.Ms5 ++;
   }
#endif

#ifdef MS10_TIMER
   Pub_Timer.Ms10_Counts += Ms;
   if(Pub_Timer.Ms10_Counts >= 10)
   {
     Pub_Timer.Ms10_Counts = 0;
     Pub_Timer.Ms10 ++;
     Pub_Timer_10Ms_Hook();
   }
#endif
  
#ifdef MS100_TIMER
   Pub_Timer.Ms100_Counts += Ms;
   if(Pub_Timer.Ms100_Counts >= 100)
   {
     Pub_Timer.Ms100_Counts = 0;
     Pub_Timer.Ms100 ++;
     Pub_Timer_100Ms_Hook();
   }
#endif

#ifdef MS500_TIMER
   Pub_Timer.Ms500_Counts += Ms;
   if(Pub_Timer.Ms500_Counts >= 500)
   {
     Pub_Timer.Ms500_Counts = 0;
     Pub_Timer.Ms500 ++;
     Pub_Timer_500Ms_Hook();
   }
#endif
   
#ifdef SEC_TIMER
   Pub_Timer.Sec_Counts += Ms;
   if(Pub_Timer.Sec_Counts >= 1000)
   {
     Pub_Timer.Sec_Counts = 0;
     Pub_Timer.Sec ++;
     Pub_Timer_Sec_Hook();
   }
#endif

}

#ifdef MS_TIMER
uint32 Get_MS_TIMER(void)
{
  return MS_TIMER;
}
#endif

#ifdef MS5_TIMER
uint32 Get_MS5_TIMER(void)
{
  return MS5_TIMER;
}
#endif

#ifdef MS10_TIMER
uint32 Get_MS10_TIMER(void)
{
  return MS10_TIMER;
}
#endif

#ifdef MS100_TIMER
uint32 Get_MS100_TIMER(void)
{
  return MS100_TIMER;
}
#endif

#ifdef SEC_TIMER
uint32 Get_SEC_TIMER(void)
{
  return SEC_TIMER;
}
#endif
*/
//获取编译时间
//返回格式:yyMMddhhmmss
uint8 Get_Compile_Time(const char Soft_Version_Date[], const char Soft_Version_Time[], char *pDst, uint16 Dst_Len)
{
    const char *pMonth[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    uint8 i,j = 0;

    if(Dst_Len < 15)
    {
      ASSERT_FAILED();
      return 0;
    }
    
    memcpy(pDst, Soft_Version_Date + 9, 2); //年
    
    for(i = 0; i < 12; i++)
    {
      if(memcmp(Soft_Version_Date, pMonth[i], 3) == 0) //月
      {
        pDst[2] = (i + 1) / 10 + '0';
        pDst[3] = (i + 1) % 10 + '0';
        break;
      }
    }
    
    memcpy(pDst + 4, Soft_Version_Date + 4, 2); //日
    if(*(char *)(pDst + 4) EQ ' ')
      *(pDst + 4) = '0';
    
    for(i = 0; i < 8; i++) //时分
    {
      if(Soft_Version_Time[i] != ':')
        pDst[6 + j++] = Soft_Version_Time[i];
    }
    
    pDst[6 + j] = 0;
    return 6 + j;
}
  
//获取App软件版本号,末尾有结束符0,Dst_Len>=生成的字符串长度
uint8 Get_App_Soft_Version(char *pDst, char *pDst_Start, uint16 Dst_Len)
{
  char Temp[20];
  
  Get_Compile_Time(App_Soft_Version_Date, App_Soft_Version_Time, Temp, sizeof(Temp));
  if(!(pDst >= pDst_Start && pDst + strlen(Temp) < pDst_Start + Dst_Len))
  {
    ASSERT_FAILED();
    return 0;
  }

  strcpy(pDst, Temp);
  return strlen(Temp);
}

extern const char App_Hard_ver[];

const char *Get_App_Hard_Version(void)
{
  return App_Hard_ver;
}
//软硬件一起的版本号
//格式：软件版本号_硬件版本号
uint8 Get_App_Version(char *pDst, char *pDst_Start, uint16 Dst_Len)
{
  char Temp[30];
  
  Get_Compile_Time(App_Soft_Version_Date, App_Soft_Version_Time, Temp, sizeof(Temp));
  strncat(Temp, (char *)"_", sizeof(Temp));
  strncat(Temp, (char *)App_Hard_ver, sizeof(Temp));
  
  if(!(pDst >= pDst_Start && pDst + strlen(Temp) < pDst_Start + Dst_Len))
  {
    ASSERT_FAILED();
    return 0;
  }
  
  strncpy(pDst, Temp, Dst_Len);
  return strlen(pDst);
}

void Comp_Pub_Init(void)
{
#ifdef TRACE_EN
	Init_Pub_Trace_Info();
#endif
}

//CRC校验算法0，用于空间比较小的情况,但速度要求不高的情况
uint16 _OS_Crc16_0(uint16 Crc, uint8 *pSrc, uint16 Len) 
{
  uint8 Temp;

  while(Len--!=0)
  {
    Temp=(uint8)(Crc>>12); 
    Crc<<=4; 
    Crc^=Crc_Table0[Temp^(*pSrc/16)]; 
                              
    Temp=(uint8)(Crc>>12); 
    Crc<<=4; 
    Crc^=Crc_Table0[Temp^(*pSrc&0x0F)]; 
    pSrc++;
  }
  return(Crc);
}

//CRC校验算法0，用于空间比较小的情况,但速度要求不高的情况
uint16 OS_Crc16_0(uint8 *pSrc, uint16 Len) 
{
  return _OS_Crc16_0(0, pSrc, Len);
}

//CRC校验算法1，用于空间比较大的情况,但速度要求较高的情况
uint16 OS_Crc16_1(uint8 *pSrc, uint16 Len)
{
  uint16 Crc=0;
  uint16 Temp;
  
  while(Len--!=0)
  {
    Temp=Crc;
    Crc=Crc_Table1[(Temp>>8)^*pSrc++];
    Crc=Crc^(Temp<<8);
  }
  return(Crc);
}
//通用检查校验和函数
//pSrc表示需要检查的数据缓冲区
//SrcLen表示数据缓冲区长度
//pCS表示校验和的起始地址
//CS_Bytes表示校验和长度
//注意：这个函数要和Set_Sum成对使用，因为内部不是计算简单的校验和
uint8 OS_Check_Sum(void *pSrc,uint16 SrcLen,void *pCS,uint8 CS_Bytes)
{
  uint32 Sum=0;
  
  if(!(CS_Bytes EQ 1 || CS_Bytes EQ 2 || CS_Bytes EQ 4))//字节数必须是1或2或4
  {
    INOS_ASSERT_FAILED();
    return 0;
  }
  
#if OS_CS_TYPE EQ CS_CRC16_0
  Sum=(uint32)OS_Crc16_0((uint8 *)pSrc,SrcLen);
#elif OS_CS_TYPE EQ CS_CRC16_1
  Sum=(uint32)OS_Crc16_1((uint8 *)pSrc,SrcLen);
#else
  while(SrcLen--!=0)
  {
    Sum+=*((uint8 *)pSrc+SrcLen);
  }
#endif

  Sum=Sum^CHK_CS_BYTES;//进行简单变换,某些位取反,防止数据全为0的情况下校验和也为0 
  if(memcmp(&Sum,pCS,CS_Bytes) EQ 0)
    return 1;
  else
    return 0;
}

//通用设置校验和函数
//pSrc表示需要计算校验和的数据缓冲区
//SrcLen表示数据缓冲区长度
//pDst表示校验和的起始地址
//CS_Bytes表示校验和长度
//pDst_Start对pDst范围的限定
//DstLen对pDst范围的限定,
//需要INOS_ASSERTSERT(A_WARNING,(uint8 *)pDst>=(uint8 *)pDst_Start && (uint8 *)pDst+CS_Bytes<=(uint8 *)pDst_Start+DstLen);
//这个函数要和Check_Sum成对使用，因为生成的校验不是简单的校验和，而是进行了简单的变换
void OS_Set_Sum(void *pSrc,uint16 SrcLen,void *pDst,uint8 CS_Bytes,void *pDst_Start,uint16 DstLen)
{
  uint32 Sum=0;
  
  if(!(CS_Bytes EQ 1 || CS_Bytes EQ 2 || CS_Bytes EQ 4))
  {
    INOS_ASSERT_FAILED();
    return;
  }
  
  if(!((uint8 *)pDst>=(uint8 *)pDst_Start && (uint8 *)pDst+CS_Bytes<=(uint8 *)pDst_Start+DstLen))
  {
    INOS_ASSERT_FAILED();
    return;
  }

#if OS_CS_TYPE EQ CS_CRC16_0
  Sum=(uint32)OS_Crc16_0((uint8 *)pSrc,SrcLen);
#elif OS_CS_TYPE EQ CS_CRC16_1
  Sum=(uint32)OS_Crc16_1((uint8 *)pSrc,SrcLen);
#else
  while(SrcLen--!=0)
  {
    Sum+=*((uint8 *)pSrc+SrcLen);
  }
#endif 
  
  Sum=Sum^CHK_CS_BYTES;//进行简单变换,某些位取反,防止数据全为0的情况下校验和也为0  
  OS_memcpy(pDst,&Sum,CS_Bytes,pDst_Start,DstLen);
}

//static const uint8 OS_Mem_Wait_Warn_Time = OS_MEM_WAIT_WARN_TIME;
//static const uint8 OS_Mem_Wait_Rst_Time = OS_MEM_WAIT_RST_TIME;

//检查某个结构体的校验和是否正确,该结构体的定义必须满足如下方式
//
//typedef struct{
//     ...
//     ...
//     uint8 CS[OS_CS_BYTES];//最后一个域必须是校验和，且长度为OS_CS_BYTES
//    }sturct_name;
//
//pSrc为结构体变量的起始指针
//SrcLen为结构体变量长度
//CS为结构体变量的校验和,注意该变量必须为结构体中的一个域
//注意：这个函数要和Set_STRUCT_Sum成对使用，因为校验计算算法一致
uint8 OS_Check_STRUCT_Sum(void *pSrc,uint16 SrcLen,uint8 *pCS,uint8 CS_Bytes)
{
  uint16 Len;
  
  if(!(pCS>(uint8 *)pSrc && pCS+CS_Bytes<=(uint8 *)pSrc+SrcLen))//判断CS的位置是否合法
  {
    INOS_ASSERT_FAILED();
    return 0;
  }
  
  Len=(uint16)((uint8 *)pCS-(uint8 *)pSrc);//计算需要计算校验和的数据长度
  return OS_Check_Sum(pSrc,Len,pCS,CS_Bytes);
}

//设置结构体变量的校验和,该结构体的定义必须满足如下方式
//
//typedef struct{
//     ...
//     ...
//     uint8 CS[OS_CS_BYTES];//最后一个域必须是校验和，且长度为OS_CS_BYTES
//    }sturct_name;
//
//pSrc为结构体变量的起始指针
//SrcLen为结构体变量长度
//CS为结构体变量的校验和,注意该变量必须为结构体中的一个域
//注意：这个函数要和Check_STRUCT_Sum成对使用，因为校验计算算法一致
void OS_Set_STRUCT_Sum(void *pSrc,uint16 SrcLen,uint8 *pCS,uint8 CS_Bytes)
{
  uint16 Len;

  if(!(pCS>(uint8 *)pSrc && pCS+CS_Bytes<=(uint8 *)pSrc+SrcLen))//判断CS的位置是否合法
  {
    INOS_ASSERT_FAILED();
    return;    
  }
  
  Len=(uint16)((uint8 *)pCS-(uint8 *)pSrc);//计算需要计算校验和的数据长度
  OS_Set_Sum(pSrc,Len,pCS,CS_Bytes,pSrc,SrcLen);
}
//void Comp_Pub_Check(void)
//{
//	ASSERT(CHK_HT(Pub_Timer));
//#ifdef TRACE_EN
//	ASSERT(CHK_HT(Pub_Trace_Info));
//#endif
//}
#undef PUB_C
