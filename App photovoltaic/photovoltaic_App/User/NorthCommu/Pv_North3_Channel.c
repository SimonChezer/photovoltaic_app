#include "Pv_North3_Channel.h"
#include "Com_MsgList.h"
#include <string.h>

/*
 * 文件作用：
 *   对主站、业务层通信。
 *
 * 本文件负责：
 *   1. 封装北向层和主站/通信通道之间的 Inos_App_Message_Send/Rec。
 *   2. 封装北向层和业务层之间的 Common_MsgList 发送/接收。
 *   3. 处理 Inos_App_Message 前 4 字节系统消息头。
 *   4. 统一任务队列发送/接收的返回值判断。
 *
 * 本文件不负责：
 *   1. 解析 645/698 协议帧。
 *   2. DI 查表。
 *   3. 业务命令转换。
 */

/*
 * 函数功能：
 *   按小端字节序读取 16 位数据。
 *
 * 形参说明：
 *   buf  指向 2 字节小端数据。
 *
 * 返回值：
 *   读取到的 uint16 值。
 *
 * 使用场景：
 *   Inos_App_Message_Rec 的前 4 字节系统消息头中，
 *   第 0、1 字节表示来源地址，低字节在前。
 */
static uint16 Pv_North3_Channel_Read_U16_LE(const uint8 *buf)
{
    return (uint16)(((uint16)buf[1] << 8) | (uint16)buf[0]);
}

/*
 * 函数功能：
 *   按小端字节序写入 16 位数据。
 *
 * 形参说明：
 *   buf    输出缓冲区，至少 2 字节。
 *   value  要写入的 uint16 值。
 *
 * 返回值：
 *   无。
 *
 * 使用场景：
 *   Inos_App_Message_Send 的前 4 字节系统消息头中，
 *   第 2、3 字节表示目标地址，低字节在前。
 */
static void Pv_North3_Channel_Write_U16_LE(uint8 *buf, uint16 value)
{
    buf[0] = (uint8)(value & 0xFFu);
    buf[1] = (uint8)((value >> 8) & 0xFFu);
}

/*
 * 函数功能：
 *   接收普通 APP 消息，并去掉 4 字节系统消息头。
 *
 * 形参说明：
 *   src_addr         输出来源地址；不需要来源地址时可以传 0。
 *   payload_buf      输出真正的消息内容，不包含 4 字节系统消息头。
 *   payload_buf_len  payload_buf 的长度。
 *   wait_ms          接收等待时间。
 *
 * 返回值：
 *   大于等于 0：收到数据的长度；
 *   小于 0：参数错误或 Inos_App_Message_Rec 返回错误。
 *
 * 说明：
 *   Inos_App_Message_Rec 的接收缓冲区格式为：
 *   [0..1] 来源地址，[2..3] 保留，[4..] 消息内容。
 *   本函数把前 4 字节头剥掉，只把消息内容交给调用者。
 */
int16 Pv_North3_Channel_App_Message_Rec(uint16 *src_addr,
                                        uint8 *payload_buf,
                                        uint16 payload_buf_len,
                                        Os_Ums_t wait_ms)
{
    uint8 app_msg_buf[PV_NORTH3_MAX_APP_DATA_LEN + PV_NORTH3_APP_MSG_HEAD_LEN];
    int16 rec_len;
    uint16 payload_len;

    if((payload_buf == 0) || (payload_buf_len > PV_NORTH3_MAX_APP_DATA_LEN))
    {
        return -1;
    }

    memset(app_msg_buf, 0, sizeof(app_msg_buf));

    rec_len = Inos_App_Message_Rec(app_msg_buf,
                                   (uint16)(payload_buf_len + PV_NORTH3_APP_MSG_HEAD_LEN),
                                   wait_ms);
    if(rec_len < 0)
    {
        return rec_len;
    }

    if(rec_len == 0)
    {
        return 0;
    }

    if(rec_len < (int16)PV_NORTH3_APP_MSG_HEAD_LEN)
    {
        return -1;
    }

    //打印接收数据
    Inos_Print("PV_App：Pv_North3_Channel_App_Message_Rec 接收到数据为：");
    Inos_Print_Hex(app_msg_buf, rec_len,16);

    payload_len = (uint16)rec_len - PV_NORTH3_APP_MSG_HEAD_LEN;
    if(payload_len > payload_buf_len)
    {
        return -1;
    }

    if(src_addr != 0)
    {
        *src_addr = Pv_North3_Channel_Read_U16_LE(app_msg_buf);
    }

    if(payload_len > 0u)
    {
        memcpy(payload_buf, app_msg_buf + PV_NORTH3_APP_MSG_HEAD_LEN, payload_len);
    }

    return (int16)payload_len;
}

/*
 * 函数功能：
 *   发送普通 APP 消息，并补 4 字节系统消息头。
 *
 * 形参说明：
 *   dst_addr     目标通信地址。
 *   payload_buf  要发送的消息内容；payload_len 为 0 时可以传 0。
 *   payload_len  消息内容长度，不包含 4 字节系统消息头。
 *   wait_ms      发送等待时间。
 *
 * 返回值：
 *   Inos_App_Message_Send 的返回值；
 *   大于 0 表示发送成功，小于等于 0 表示发送失败。
 *
 * 说明：
 *   Inos_App_Message_Send 的发送缓冲区格式为：
 *   [0..1] 保留，[2..3] 目标地址，[4..] 消息内容。
 *   //INOS_CH_CARRIER_ID：0xff01
 */
int16 Pv_North3_Channel_App_Message_Send(uint16 dst_addr,
                                         const uint8 *payload_buf,
                                         uint16 payload_len,
                                         Os_Ums_t wait_ms)
{
    uint8 app_msg_buf[PV_NORTH3_MAX_APP_DATA_LEN + PV_NORTH3_APP_MSG_HEAD_LEN];

    if(((payload_buf == 0) && (payload_len > 0u)) || (payload_len > PV_NORTH3_MAX_APP_DATA_LEN))
    {
        return -1;
    }

    memset(app_msg_buf, 0, sizeof(app_msg_buf));
    //处理目标地址
    Pv_North3_Channel_Write_U16_LE(app_msg_buf + 2u, dst_addr);

    if(payload_len > 0u)
    {
        memcpy(app_msg_buf + PV_NORTH3_APP_MSG_HEAD_LEN, payload_buf, payload_len);
    }
    //增加调试打印
    Inos_Print("PV_App：Pv_North3_Channel_App_Message_Send 返回设置帧数据为：");
    Inos_Print_Hex(app_msg_buf, payload_len + PV_NORTH3_APP_MSG_HEAD_LEN,16);


    return Inos_App_Message_Send(app_msg_buf,
                                 (uint16)(payload_len + PV_NORTH3_APP_MSG_HEAD_LEN),
                                 wait_ms);
}

/*
 * 函数功能：
 *   向任务消息队列发送消息。
 *
 * 形参说明：
 *   send_buf  要发送的消息缓冲区。
 *   send_len  要发送的消息长度。
 *   wait_ms   写队列等待时间。
 *
 * 返回值：
 *   send_len：Common_MsgList_Send 返回成功；
 *   0：参数错误或队列发送失败。
 *
 * 说明：
 *   本封装为了让上层和接收函数风格一致，成功时返回 send_len。
 */
uint16 Pv_North3_Channel_Task_Send(const void *send_buf,
                                   uint16 send_len,
                                   Os_Ums_t wait_ms)
{
    uint8 result;

    (void)wait_ms;

    if((send_buf == 0) || (send_len == 0u))
    {
        return 0u;
    }

    result = Common_MsgList_Send(COM_ID_PVFUN, (void *)send_buf, send_len);
    return (result == COM_MSG_SUCCESS) ? send_len : 0u;
}

/*
 * 函数功能：
 *   向公共消息通道发送业务请求，并等待业务响应。
 *
 * 形参说明：
 *   send_resp_buf  发送/接收共用缓冲区。
 *   send_resp_len  输入发送长度，输出响应长度。
 *   max_len        send_resp_buf 最大长度。
 *   wait_ms        等待响应超时时间。
 *
 * 返回值：
 *   大于 0：收到响应的实际长度；
 *   0：参数错误、发送失败或等待响应超时。
 *
 * 说明：
 *   本函数内部调用 Common_MsgList_SendResponse。
 */
uint16 Pv_North3_Channel_Task_SendResponse(void *send_resp_buf,
                                           uint16 *send_resp_len,
                                           uint16 max_len,
                                           Os_Ums_t wait_ms)
{
    uint16 timeout_ms;
    uint8 result;

    if((send_resp_buf == 0) || (send_resp_len == 0) || (*send_resp_len == 0u) || (max_len == 0u))
    {
        return 0u;
    }

    timeout_ms = (wait_ms > 0xFFFFu) ? 0xFFFFu : (uint16)wait_ms;

    result = Common_MsgList_SendResponse(COM_ID_NORTH,
                                         COM_ID_PVFUN,
                                         send_resp_buf,
                                         send_resp_len,
                                         max_len,
                                         timeout_ms);



                                 
    return (result == COM_MSG_SUCCESS) ? *send_resp_len : 0u;
}

/*
 * 函数功能：
 *   从公共消息通道接收消息。
 */
int16 Pv_North3_Channel_Task_Rec(void *rec_buf,
                                 uint16 rec_len,
                                 Os_Ums_t wait_ms)
{
    uint16 source_id;
    uint16 actual_len;
    uint64 start_ms;
    uint8 result;

    if((rec_buf == 0) || (rec_len == 0u))
    {
        return -1;
    }

    start_ms = Inos_MsCount_Get();

    source_id = 0u;
    actual_len = 0u;
    result = Common_MsgList_Receive(&source_id, rec_buf, &actual_len, rec_len);
    if(result == COM_MSG_SUCCESS)
    {
        return (int16)actual_len;
    }
    if(result != COM_MSG_NULL_ERR)
    {
        return -1;
    }
    if(wait_ms == 0u)
    {
        return 0;
    }
    if((Inos_MsCount_Get() - start_ms) >= (uint64)wait_ms)
    {
        return 0;
    }

    return 0;
}


//645通道异常应答
void Pv_North3_645_Channel_Send_Err(uint16 dst_addr,
                                   uint8 err_code,
                                   const uint8 *payload_buf,
                                   uint16 payload_len,
                                   Os_Ums_t wait_ms)
{
    uint8 send_buf[PV_NORTH3_MAX_APP_DATA_LEN];
    uint16 send_len;

    if((payload_buf == 0) && (payload_len > 0u))
    {
        return;
    }

    if(payload_len > PV_NORTH3_MAX_APP_DATA_LEN)
    {
        return;
    }

    memset(send_buf, 0, sizeof(send_buf));
    if(payload_len > 0u)
    {
        memcpy(send_buf, payload_buf, payload_len);
    }
    send_len = (uint16)payload_len;

    //增加调试打印
    Inos_Print("PV_App：Pv_North3_645_Channel_Send_Err 返回错误帧数据为：");
    Inos_Print_Hex(send_buf, send_len,16);

    Pv_North3_Channel_App_Message_Send(dst_addr,
                                       send_buf,
                                       send_len,
                                       wait_ms);
}

PV_NORTH3_BIZ_RESP_MSG s_north3_biz_msg = {0};   /* North3 receive/response buffer */
//北向测试（光伏任务调用）
void test_PV_NorthCommu(void)
{
    int16_t rec_len;          /* 接收到的字节数 */
    uint16 data_max_len = (uint16)sizeof(s_north3_biz_msg);
    uint16 recv_len = 0;
    uint8 send_status;
    uint16 print_len;
    uint16 addr;
    memset(&s_north3_biz_msg, 0, sizeof(s_north3_biz_msg));
    while (1)
    {

        addr = 0u;
        recv_len = 0u;
        

        rec_len = Common_MsgList_Receive(&addr,
                                         (void *)&s_north3_biz_msg,
                                         &recv_len,
                                         data_max_len);
      

        /* ---- 第2步: 校验消息 ---- */
        if ((COM_MSG_SUCCESS == rec_len) &&
            (recv_len == (uint16)sizeof(s_north3_biz_msg)))
        {
          
                  if(s_north3_biz_msg.msg_seq == 0)
        { Inos_Print("PV_App：test_PV_NorthCommu error"); }
        
            print_len = s_north3_biz_msg.data_len;
            if(print_len > PV_NORTH3_MAX_PAYLOAD_LEN)
            {
                print_len = PV_NORTH3_MAX_PAYLOAD_LEN;
            }
            Inos_Print("PV_App：test_PV_NorthCommu 业务消息数据如下");
            Inos_Print_Hex(s_north3_biz_msg.data, print_len, 16);

            if (s_north3_biz_msg.biz_cmd <= PV_BIZ_CMD_GET_COMM_ABNORMAL_EVENT_RECORD)
            {
                s_north3_biz_msg.data[0] = 0x12u;
                s_north3_biz_msg.data[1] = 0x34u;
                s_north3_biz_msg.data_len = 2u;
                s_north3_biz_msg.result = 1u;
                s_north3_biz_msg.err_code = 0u;
            }
            else
            {
                s_north3_biz_msg.data_len = 0u;
                s_north3_biz_msg.result = 0u;
                s_north3_biz_msg.err_code = PV_NORTH3_645_ERR_NO_DATA;
            }
            Inos_Task_DelayMs(20);
            send_status = Common_MsgList_Send(addr,
                                              (void *)&s_north3_biz_msg,
                                              (uint16)sizeof(s_north3_biz_msg));
            
            if(send_status != COM_MSG_SUCCESS)
            {
                Inos_Print("PV_App：test_PV_NorthCommu send response failed, status=0x%x", send_status);
            }

        }

        else
        {
            /* 接收错误 (rec_len = -1, 缓冲区为NULL) */
            if(COM_MSG_NULL_ERR != rec_len)
            {
                if(COM_MSG_SUCCESS == rec_len)
                {
                    Inos_Print("PV_App：test_PV_NorthCommu recv size mismatch, len=%u, expected=%u",
                               recv_len,
                               (uint16)sizeof(s_north3_biz_msg));
                }
                else
                {
                    Inos_Print("PV_App：test_PV_NorthCommu recv failed, status=0x%x, len=%u", rec_len, recv_len);
                }
            }
            Inos_Task_DelayMs(50);
        }
    }
}

