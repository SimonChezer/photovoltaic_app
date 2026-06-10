/**
  * @brief      Inos_Security_API.h
  * @author     001
  * @date       2025-09-04
  * @version    v001
  * @copyright  
  *
  */

#ifndef __INOS_SECURITY_API_H__
#define __INOS_SECURITY_API_H__

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#undef EXT
#ifdef  INOS_SECURITY_API_C
#define EXT
#else
#define EXT extern
#endif

//EXT int16 Inos_Security_GetRandom(uint8 *pucOutRandom, int16* pusOutRandomLen);

/**
 * @brief      建立连接
 * @param      [IN] usInKeyState          电表密钥状态，0-测试密钥状态；1-正式密钥状态
 * @param      [IN] pucInEsamID           序列号，8字节，由管理单元读取南向设备信息中获取
 * @param      [IN] usInEsamIDLen         序列号长度
 * @param      [IN] usInIDX               插座号，1-3取值
 * @param      [IN] pucInASCTR            南向设备单地址计数器，4字节
 * @param      [IN] usInASCTRLen          南向设备单地址计数器长度
 * @param      [OUT] pucOutSessionData    会话协商数据，32字节
 * @param      [OUT] pusOutSessionDataLen 会话协商数据长度
 * @param      [OUT] pucOutMac            会话协商MAC，4字节
 * @param      [OUT] pusOutMacLen         会话协商MAC长度
 * @return     int16  0：成功 其他：失败
 * @note  管理单元发起与南网设备应用连接时使用，用于产生安全请求数据
 */
EXT int16 Inos_Security_InitSession(
  int16 usInKeyState, 
  uint8 *pucInEsamID,
  int16 usInEsamIDLen,
  int16 usInIDX, 
  uint8 *pucInASCTR,
  int16 usInASCTRLen,
  uint8 *pucOutSessionData,
  int16 *pusOutSessionDataLen,
  uint8 *pucOutMac,
  int16 *pusOutMacLen);

/**
 * @brief      建立连接验证
 * @param      [IN] usInKeyState          电表密钥状态，0-测试密钥状态；1-正式密钥状态
 * @param      [IN] usInIDX               插座号，1-3取值
 * @param      [IN] pucInSessionData      应用会话协商数据，由南向设备返回，48字节
 * @param      [IN] usInSessionDataLen    会话协商数据长度
 * @param      [IN] pucInMac              会话协商MAC，4字节
 * @param      [IN] usInMacLen            会话协商MAC长度
 * @return     int16  0：成功 其他：失败
 * @note  南向设备返回建立连接响应数据，管理单元使用本接口验证响应数据
 */
EXT int16 Inos_Security_VerifySession(
  int16 usInKeyState, 
  int16 usInIDX, 
  uint8 *pucInSessionData,
  int16 usInSessionDataLen,
  uint8 *pucInMac,
  int16 usInMacLen);

/**
 * @brief      安全传输加密
 * @param      [IN] usInIDX               插座号，1-3取值
 * @param      [IN] pucInData             待加密数据
 * @param      [IN] usInDataLen           待加密数据长度
 * @param      [OUT] pucOutSID            数据验证信息 SID
 * @param      [OUT] pusOutSIDLen         数据验证信息 SID长度
 * @param      [OUT] pucOutAttachData     附加数据
 * @param      [OUT] pusOutAttachDataLen  附加数据长度
 * @param      [OUT] pucOutData           输出的密文数据
 * @param      [OUT] pusOutDataLen        输出的密文数据长度
 * @return     int16  0：成功 其他：失败
 * @note  统一的会话数据加密接口
 */
EXT int16 Inos_Security_Encrypt(
  int16 usInIDX, 
  uint8 *pucInData,
  int16 usInDataLen,
  uint8 *pucOutSID,
  int16 *pusOutSIDLen,
  uint8 *pucOutAttachData,
  int16 *pusOutAttachDataLen,
  uint8 *pucOutData,
  int16 *pusOutDataLen);

/**
 * @brief      安全传输解密
 * @param      [IN] usInIDX               插座号，1-3取值
 * @param      [IN] pucInData             待解密数据
 * @param      [IN] usInDataLen           待解密数据长度
 * @param      [OUT] pucOutData           输出的明文数据
 * @param      [OUT] pusOutDataLen        输出的明文数据长度
 * @return     int16  0：成功 其他：失败
 * @note  统一的会话数据解密接口
 */
EXT int16 Inos_Security_Decrypt(
  int16 usInIDX, 
  uint8 *pucInData,
  int16 usInDataLen,
  uint8 *pucOutData,
  int16 *pusOutDataLen);

/**
 * @brief      电表密钥更新
 * @param      [IN] pucInEsamID          ESAMID
 * @param      [IN] usInEsamIDLen        ESAMID长度
 * @param      [OUT] pucOutSID           安全标识类型, 4字节
 * @param      [OUT] pusOutSIDLen        安全标识类型长度
 * @param      [OUT] pucOutAttachData    附加数据
 * @param      [OUT] pusOutAttachDataLen 附加数据长度
 * @param      [OUT] pucOutData          输出的数据
 * @param      [OUT] pusOutDataLen       输出的数据长度
 * @param      [OUT] pucOutMac           MAC, 4字节
 * @param      [OUT] pusOutMacLen        MAC长度
 * @return     int16  0：成功 其他：失败
 * @note  用于管理单元生成能更新南向设备ESAM密钥的指令数据
 */
EXT int16 Inos_Security_GetTrmKeyData(
  uint8 *pucInEsamID,
  int16 usInEsamIDLen,
  uint8 *pucOutSID,
  int16 *pusOutSIDLen,
  uint8 *pucOutAttachData,
  int16 *pusOutAttachDataLen,
  uint8 *pucOutData,
  int16 *pusOutDataLen,
  uint8 *pucOutMac,
  int16 *pusOutMacLen);

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* __TEST_H__ */


