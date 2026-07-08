#include "Pv_North3_Biz.h"
#include "Pv_North3_Channel.h"
#include "Pv_North3_DiTable.h"
#include "Pv_North3_Frame.h"
#include <string.h>

#define PV_NORTH3_645_MIN_FRAME_LEN       12u
#define PV_NORTH3_PENDING_MAX             8u
#define PV_NORTH3_BIZ_RESP_MAX_PER_PROC   4u

/*
 * 文件作用：
 *   北向业务适配层实现文件。
 *
 * 本文件负责：
 *   1. 串联协议帧层、DI 查表层、消息通道层，形成完整北向处理流程。
 *   2. 把协议层解析出的主站请求转换成业务层消息。
 *   3. 主站请求查表后，调用发送并等待响应接口取得业务层返回数据，再交给协议帧层组应答。
 *   4. 保留业务层消息接收入口，用于后续处理业务层主动上报或异步消息。
 *   5. 提供 APP 主循环处理函数：接收 APP 消息、搜 645 帧、逐帧处理并发送应答。
 *
 * 本文件不负责：
 *   1. 645/698 帧格式细节解析。
 *   2. DI 表的具体匹配规则。
 *   3. Inos_App_Message 的 4 字节消息头处理。
 */

#if 0
typedef struct
{
    uint8 used;                    /* 0：该表项空闲；1：该表项正在等待业务层响应。 */
    uint16 src_addr;               /* 主站请求来源地址，业务层回数据后按该地址发回主站。 */
    PV_NORTH3_MASTER_REQ_MSG req;  /* 原始主站请求上下文，用于业务层回包后重新组 645 应答帧。 */
} PV_NORTH3_PENDING_REQ;


static uint16 PV_North3_Biz_Msg_Seq = 0u;
static PV_NORTH3_PENDING_REQ PV_North3_Pending_Table[PV_NORTH3_PENDING_MAX];

/*
 * 函数功能：
 *   按 msg_seq 查找等待业务层响应的读请求上下文。
 *
 * 形参说明：
 *   msg_seq  北向层发给业务层时生成的请求序号。
 *
 * 返回值：
 *   非 0：找到的 pending 表项；
 *   0：没有找到对应请求。
 */
static PV_NORTH3_PENDING_REQ *Pv_North3_Biz_Find_Pending(uint16 msg_seq)
{
    uint16 i;

    for(i = 0u; i < PV_NORTH3_PENDING_MAX; i++)
    {
        if((PV_North3_Pending_Table[i].used != 0u) &&
           (PV_North3_Pending_Table[i].req.msg_seq == msg_seq))
        {
            return &PV_North3_Pending_Table[i];
        }
    }

    return 0;
}

/*
 * 函数功能：
 *   保存读请求上下文，等待业务层后续按 msg_seq 返回数据。
 *
 * 形参说明：
 *   src_addr  本次主站消息来源地址，应答时要发回该地址。
 *   req       已解析出的 645 主站请求上下文。
 *
 * 返回值：
 *   1：保存成功；
 *   0：参数错误或 pending 表已满。
 *
 * 说明：
 *   只有读命令需要保存上下文。
 *   设置/调控命令发给业务层后立即应答主站，不需要等待业务层响应。
 */
static uint8 Pv_North3_Biz_Save_Pending(uint16 src_addr, const PV_NORTH3_MASTER_REQ_MSG *req)
{
    uint16 i;

    if(req == 0)
    {
        return 0u;
    }

    for(i = 0u; i < PV_NORTH3_PENDING_MAX; i++)
    {
        if(PV_North3_Pending_Table[i].used == 0u)
        {
            memset(&PV_North3_Pending_Table[i], 0, sizeof(PV_North3_Pending_Table[i]));
            PV_North3_Pending_Table[i].used = 1u;
            PV_North3_Pending_Table[i].src_addr = src_addr;
            PV_North3_Pending_Table[i].req = *req;
            return 1u;
        }
    }

    return 0u;
}

/*
 * 函数功能：
 *   清除一个 pending 表项。
 *
 * 形参说明：
 *   pending  要清除的 pending 表项指针。
 *
 * 返回值：
 *   无。
 */
static void Pv_North3_Biz_Clear_Pending(PV_NORTH3_PENDING_REQ *pending)
{
    if(pending != 0)
    {
        memset(pending, 0, sizeof(*pending));
    }
}

/*
 * 函数功能：
 *   生成北向层内部消息序号 msg_seq。
 *
 * 形参说明：
 *   无。
 *
 * 返回值：
 *   新的消息序号，范围为 1~65535，跳过 0。
 *
 * 说明：
 *   645 报文本身没有业务消息序号。
 *   北向层生成 msg_seq，用来把“发给业务层的请求”和“业务层回来的响应”关联起来。
 */
#endif

static uint16 PV_North3_Biz_Msg_Seq = 0u;

static uint16 Pv_North3_Biz_Next_Msg_Seq(void)
{
    PV_North3_Biz_Msg_Seq++;
    if(PV_North3_Biz_Msg_Seq == 0u)
    {
        PV_North3_Biz_Msg_Seq = 1u;
    }

    return PV_North3_Biz_Msg_Seq;
}

/*
 * 函数功能：
 *   判断主站控制码是否属于写/设置/调控类命令。
 *
 * 形参说明：
 *   ctrl_code  主站请求控制码。
 *
 * 返回值：
 *   1：属于 C_SET_DATA 或 C_SET_FOLLOW_DATA；
 *   0：不是设置类控制码，通常按读命令处理。
 *
 * 说明：
 *   设置类命令只要成功投递给业务层，北向层就直接给主站回成功应答，
 *   不等待业务层执行完成。
 */
static uint8 Pv_North3_Biz_Is_Set_Ctrl(uint8 ctrl_code)
{
    return ((ctrl_code == C_SET_DATA) || (ctrl_code == C_SET_FOLLOW_DATA)) ? 1u : 0u;
}

/*
 * 函数功能：
 *   默认业务适配处理函数。
 *
 * 形参说明：
 *   item           DI 查表命中的表项，包含 data_id、control_code、biz_cmd。
 *   req            协议帧层解析出的主站请求上下文。
 *   wait_ms        写队列时的最大等待时间。
 *
 * 返回值：
 *   大于 0：业务请求已投递到业务层；
 *   0：参数错误或消息队列投递失败。
 *
 * 说明：
 *   当前所有 DI 都可以先走默认处理函数。
 *   如果将来某个 DI 需要特殊处理，可以给该 DI 表项绑定专用 handler。
 */
uint16 Pv_North3_Biz_Default_Handler(const PV_NORTH3_DI_ITEM *item,
                                     const PV_NORTH3_MASTER_REQ_MSG *req,
                                     PV_NORTH3_BIZ_RESP_MSG *resp,
                                     Os_Ums_t wait_ms)
{
    return Pv_North3_Biz_Send_Request(item, req, resp, wait_ms);
}

/*
 * 函数功能：
 *   把北向请求转换成业务消息，并发给业务层。
 *
 * 形参说明：
 *   item           DI 查表命中的表项，主要使用其中的 biz_cmd。
 *   req            主站请求上下文，包含 msg_seq、dev_no、ctrl_code、payload 等。
 *   wait_ms        写队列时的最大等待时间。
 *
 * 返回值：
 *   大于 0：发送给业务层的消息长度；
 *   0：参数错误、写命令密码字段不足或队列投递失败。
 *
 * 转换规则：
 *   读命令：发给业务层的 data_len 为 0。
 *   写/设置/调控命令：req->payload 前 4 字节是密码，北向层剥离后，
 *                    只把真正写入光伏逆变器的数据放进 msg.data。
 *
 * 说明：
 *   业务层不需要知道 645 地址、控制码、DI、密码等协议字段。
 */

uint16 Pv_North3_Biz_Send_Request(const PV_NORTH3_DI_ITEM *item,
                                  const PV_NORTH3_MASTER_REQ_MSG *req,
                                  PV_NORTH3_BIZ_RESP_MSG *resp,
                                  Os_Ums_t wait_ms)
{
    PV_NORTH3_BIZ_REQ_MSG msg;
    uint16 send_len;
    uint16 result;
    uint16 i;
    uint16 print_len;

    if((item == 0) || (req == 0) || (resp == 0))
    {
        return 0u;
    }

    memset(&msg, 0, sizeof(msg));
    msg.msg_seq = req->msg_seq;
    msg.dev_no = req->dev_no;
    msg.biz_cmd = item->biz_cmd;

    if(Pv_North3_Biz_Is_Set_Ctrl(req->ctrl_code) != 0u)
    {
        if(req->payload_len == 0u)
        {
            return 0u;
        }

        msg.data_len = req->payload_len;
        memcpy(msg.data, req->payload, req->payload_len);
    }

    Inos_Print("PV_App：Pv_North3_Biz_Send_Request send request, msg_seq=%u, dev_no=0x%x, biz_cmd=%u, data_len=%u",
               msg.msg_seq,
               msg.dev_no,
               msg.biz_cmd,
               msg.data_len);
    Inos_Print("PV_App：Pv_North3_Biz_Send_Request req ctrl=0x%x, di=0x%x, di_mask=0x%x, payload_len=%u",
               req->ctrl_code,
               req->data_id,
               req->data_id_mask,
               req->payload_len);

    print_len = msg.data_len;
    if(print_len > PV_NORTH3_MAX_PAYLOAD_LEN)
    {
        print_len = PV_NORTH3_MAX_PAYLOAD_LEN;
    }

    for(i = 0u; i < print_len; i++)
    {
        Inos_Print("PV_App：Pv_North3_Biz_Send_Request data[%u]=0x%02x", i, msg.data[i]);
    }

    send_len = (uint16)sizeof(msg);
    result = Pv_North3_Channel_Task_SendResponse(&msg,
                                                 &send_len,
                                                 (uint16)sizeof(msg),
                                                 wait_ms);
    Inos_Print("PV_App：Pv_North3_Biz_Send_Request result=%u, resp_len=%u, seq=%u, cmd=%u, result_flag=%u, err=%u, data_len=%u",
               result,
               send_len,
               msg.msg_seq,
               msg.biz_cmd,
               msg.result,
               msg.err_code,
               msg.data_len);
    Inos_Print_Hex((uint8 *)&msg.data, msg.data_len, 16);

    if(result != (uint16)sizeof(*resp))
    {
        Inos_Print("PV_App：Pv_North3_Biz_Send_Request send request/response failed, di=0x%x, result=%u, resp_len=%u",
                   req->data_id,
                   result,
                   send_len);
        return 0u;
    }

    memcpy(resp, &msg, sizeof(*resp));
    if(resp->msg_seq != req->msg_seq)
    {
        Inos_Print("PV_App：Pv_North3_Biz_Send_Request response seq mismatch, req=%u, resp=%u",
                   req->msg_seq,
                   resp->msg_seq);
        return 0u;
    }

    Inos_Print("PV_App：Pv_North3_Biz_Send_Request response ok, resp_len=%u, msg_seq=%u, data_len=%u",
               result,
               resp->msg_seq,
               resp->data_len);

    return result;
}

/*
 * 函数功能：
 *   等待业务层返回消息。
 *
 * 形参说明：
 *   resp            输出业务层响应消息。
 *   wait_ms         读队列时的最大等待时间。
 *
 * 返回值：
 *   大于 0：收到完整 PV_NORTH3_BIZ_RESP_MSG；
 *   0：参数错误、超时或收到的数据长度不符合约定。
 *
 * 说明：
 *   该函数保留给需要直接接收业务层消息的场景，例如业务层主动上报。
 */
uint16 Pv_North3_Biz_Wait_Response(PV_NORTH3_BIZ_RESP_MSG *resp,
                                   Os_Ums_t wait_ms)
{
    int16 rec_len;

    if(resp == 0)
    {
        return 0u;
    }

    memset(resp, 0, sizeof(*resp));
    rec_len = Pv_North3_Channel_Task_Rec(resp, (uint16)sizeof(*resp), wait_ms);
    return (rec_len == (int16)sizeof(*resp)) ? (uint16)rec_len : 0u;
}

/*
 * 函数功能：
 *   非阻塞接收业务层主动上报消息。
 *
 * 形参说明：
 *   app_wait_ms     通过 APP 消息通道发应答时的等待时间。
 *
 * 返回值：
 *   本次处理到的主动上报消息数量。
 *
 * 说明：
 *   北向主动请求的 msg_seq 永远非 0。
 *   业务层主动上报约定 msg_seq 为 0；非 0 消息认为是超时后的迟到响应，直接忽略。
 */
static uint16 Pv_North3_Biz_Process_Biz_Response(Os_Ums_t app_wait_ms)
{
    PV_NORTH3_BIZ_RESP_MSG resp;
    uint16 resp_count;
    uint16 report_count;
    int16 result;

    (void)app_wait_ms;

    report_count = 0u;
    resp_count = 0u;

    memset(&resp, 0, sizeof(resp));
    result = Pv_North3_Channel_Task_Rec(&resp, (uint16)sizeof(resp), 0u);
    while(result == (int16)sizeof(resp))
    {
        if(resp.msg_seq != PV_NORTH3_BIZ_MSG_SEQ_REPORT)
        {
            Inos_Print("PV_App：Pv_North3_Biz_Process_Biz_Response ignore late response, msg_seq=%u", resp.msg_seq);
        }
        else
        {
            report_count++;
            Inos_Print("PV_App：Pv_North3_Biz_Process_Biz_Response active report, dev_no=0x%x, biz_cmd=%u, result=%u, data_len=%u",
                       resp.dev_no,
                       resp.biz_cmd,
                       resp.result,
                       resp.data_len);
        }

        resp_count++;
        // receive and process message
        if(resp_count >= PV_NORTH3_BIZ_RESP_MAX_PER_PROC)
        {
            break;
        }

        memset(&resp, 0, sizeof(resp));
        result = Pv_North3_Channel_Task_Rec(&resp, (uint16)sizeof(resp), 0u);
    }

    return report_count;
}

/*
 * 函数功能：
 *   处理一帧完整的 645 主站请求，并把处理结果通过 APP 消息回给原来源地址。
 *
 * 主流程：
 *   1. 调用帧层解析 645 请求，得到 req 上下文。
 *   2. 解析失败时，不进入业务层，直接按解析错误类型返回 645 异常应答。
 *   3. 解析成功后，根据 DI + 控制码查 DI 表。
 *   4. item == 0 表示 DI 表未命中：可能是 DI 不支持、控制码不匹配、设备号/记录号非法。
 *      此时不进入业务层，直接返回“无请求数据”异常应答。
 *   5. item != 0 表示 DI 表命中：item 中包含业务命令 biz_cmd 和可选专用 handler。
 *      有专用 handler 就走专用 handler；否则走默认 handler，下发业务层并等待业务响应。
 *   6. 业务层响应成功后，由帧层组正常/异常 645 应答，再发送给主站。
 *
 * 返回值：
 *   1：已经成功向主站发送一帧应答。
 *   0：解析、查表、业务处理、组帧或发送过程失败，且没有成功发出应答。
 */
static uint16 Pv_North3_Biz_Process_645_Master_Frame(uint16 src_addr,
                                                     const uint8 *frame,
                                                     uint16 frame_len,
                                                     Os_Ums_t app_wait_ms,
                                                     Os_Ums_t biz_wait_ms)
{
    PV_NORTH3_MASTER_REQ_MSG req;
    PV_NORTH3_BIZ_RESP_MSG resp;
    const PV_NORTH3_DI_ITEM *item;
    uint8 send_buf[PV_NORTH3_MAX_APP_DATA_LEN];
    uint16 result;
    uint16 send_len;
    uint8 err;
    uint8 err_ctrl;

    memset(send_buf, 0, sizeof(send_buf));

    /*
     * 第一步：解析 645 帧。
     * 解析失败说明协议格式、密码、数据长度等已经不合法，不应该继续查 DI 表或发业务层。
     */
    result = Pv_North3_Frame_Parse_645(frame, frame_len, &req);
    if(result != PV_NORTH3_OK)
    {
        if(result == PV_NORTH3_ERR_PASSWORD)
        {
            err = PV_NORTH3_645_ERR_PASSWORD;
        }
        else if(result == PV_NORTH3_ERR_NO_DATA)
        {
            err = PV_NORTH3_645_ERR_NO_DATA;
        }
        else
        {
            err = PV_NORTH3_645_ERR_OTHER;
        }

        err_ctrl = frame[8];
        send_len = Pv_North3_Frame_Build_645_Error_Response(frame + 1,
                                                            err_ctrl,
                                                            err,
                                                            send_buf,
                                                            (uint16)sizeof(send_buf));
        if(send_len == 0u)
        {
            return 0u;
        }

        return (Pv_North3_Channel_App_Message_Send(src_addr,
                                                   send_buf,
                                                   send_len,
                                                   app_wait_ms) > 0) ? 1u : 0u;
    }

    /*
     * 第二步：解析成功后生成内部消息序号。
     * 645 本身没有业务消息序号，北向层用 msg_seq 关联请求和业务层响应。
     */
    req.msg_seq = Pv_North3_Biz_Next_Msg_Seq();

    /*
     * 第三步：根据 DI + 控制码查表。
     * item == 0 的含义不是空指针异常，而是“这条主站请求没有对应的业务命令”。
     */
    item = Pv_North3_DiTable_Find(req.data_id, req.ctrl_code);
    if(item == 0)
    {
        Inos_Print("PV_App：Pv_North3_Biz_Process_645_Master_Frame unsupported DI, di=0x%x, ctrl=0x%x",
                   req.data_id,
                   req.ctrl_code);

        send_len = Pv_North3_Frame_Build_645_Error_Response(frame + 1,
                                                            req.ctrl_code,
                                                            PV_NORTH3_645_ERR_NO_DATA,
                                                            send_buf,
                                                            (uint16)sizeof(send_buf));
        if(send_len == 0u)
        {
            return 0u;
        }

        return (Pv_North3_Channel_App_Message_Send(src_addr,
                                                   send_buf,
                                                   send_len,
                                                   app_wait_ms) > 0) ? 1u : 0u;
    }

    /*
     * item != 0 表示 DI 表命中。
     * 如果表项配置了专用 handler，说明该 DI 有特殊处理流程；否则走默认业务投递流程。
     */
    memset(&resp, 0, sizeof(resp));
    if(item->handler != 0)
    {
        result = item->handler(item, &req, &resp, biz_wait_ms);
    }
    else
    {
        if(item->biz_cmd == PV_BIZ_CMD_NONE)
        {
            Inos_Print("PV_App：Pv_North3_Biz_Process_645_Master_Frame invalid biz_cmd, di=0x%x, ctrl=0x%x",
                       req.data_id,
                       req.ctrl_code);

            send_len = Pv_North3_Frame_Build_645_Error_Response(frame + 1,
                                                                req.ctrl_code,
                                                                PV_NORTH3_645_ERR_NO_DATA,
                                                                send_buf,
                                                                (uint16)sizeof(send_buf));
            if(send_len == 0u)
            {
                return 0u;
            }

            return (Pv_North3_Channel_App_Message_Send(src_addr,
                                                       send_buf,
                                                       send_len,
                                                       app_wait_ms) > 0) ? 1u : 0u;
        }

        Inos_Print("PV_App：Pv_North3_Biz_Process_645_Master_Frame biz_cmd=%u", item->biz_cmd);
        result = Pv_North3_Biz_Default_Handler(item, &req, &resp, biz_wait_ms);
    }

    /* 业务层没有按约定返回完整响应，主站侧本次不组应答。 */
    if(result != (uint16)sizeof(resp))
    {
        Inos_Print("PV_App：Pv_North3_Biz_Process_645_Master_Frame biz response failed, di=0x%x, ctrl=0x%x, result=%u",
                   req.data_id,
                   req.ctrl_code,
                   result);
        return 0u;
    }

    /* 第四步：根据业务层响应组 645 应答帧。读命令带数据，写命令按 result 返回成功/异常。 */
    memset(send_buf, 0, sizeof(send_buf));
    send_len = Pv_North3_Frame_Build_645_Response(&req,
                                                  &resp,
                                                  send_buf,
                                                  (uint16)sizeof(send_buf));
    if(send_len == 0u)
    {
        Inos_Print("PV_App：Pv_North3_Biz_Process_645_Master_Frame build response failed, di=0x%x, ctrl=0x%x",
                   req.data_id,
                   req.ctrl_code);
        return 0u;
    }

    return (Pv_North3_Channel_App_Message_Send(src_addr,
                                               send_buf,
                                               send_len,
                                               app_wait_ms) > 0) ? 1u : 0u;
}

/*
 * 函数功能：
 *   APP 主循环处理函数。
 *
 * 形参说明：
 *   app_wait_ms     接收/发送 APP 消息队列时的等待时间。
 *   biz_wait_ms     等待读命令业务层响应的等待时间。
 *
 * 返回值：
 *   大于 0：本次函数调用中成功发送给主站的应答帧数量；
 *   0：没有收到 APP 消息、没有搜到完整 645 帧、处理失败或发送失败。
 *
 * 处理流程：
 *   1. 通过 Pv_North3_Channel_App_Message_Rec 原样接收 APP 消息。
 *   2. 在完整接收缓冲区中调用 Search_Protocol_Frame 搜 645 帧。
 *   3. 一包 APP 消息里如果有多帧 645，则循环逐帧处理。
 *   4. 每找到一帧完整 645，就调用 645 请求处理函数。
 *   5. 请求处理函数查表后等待业务层返回，再组帧应答主站。
 *
 * 说明：
 *   该函数不判断消息来源是不是 INOS_CH_CARRIER_ID。
 *   谁发来的 APP 消息，就把应答发回给谁。
 */
uint16 Pv_North3_Biz_Main_Proc(Os_Ums_t app_wait_ms,
                               Os_Ums_t biz_wait_ms)
{
    uint8 rec_buf[PV_NORTH3_MAX_APP_DATA_LEN];
    uint16 src_addr;
    uint16 rec_len_u16;
    uint16 scan_offset;
    uint16 remain_len;
    uint16 frame_offset;
    uint16 frame_len;
    uint16 next_offset;
    uint16 send_count;
    int16 rec_len;

    src_addr = 0u;
    scan_offset = 0u;
    send_count = 0u; // business response count

    memset(rec_buf, 0, sizeof(rec_buf));

    // 接收业务层消息
    send_count += Pv_North3_Biz_Process_Biz_Response(app_wait_ms);

    // 接收外部消息并发送到业务层并回复外部
    rec_len = Pv_North3_Channel_App_Message_Rec(&src_addr,
                                                rec_buf,
                                                (uint16)sizeof(rec_buf),
                                                app_wait_ms);
    if(rec_len <= 0)
    {
        return send_count;
    }
    // receive and process message
    rec_len_u16 = (uint16)rec_len;

    while(scan_offset < rec_len_u16)
    {
        remain_len = (uint16)(rec_len_u16 - scan_offset);
        if(remain_len < PV_NORTH3_645_MIN_FRAME_LEN)
        {
            break;
        }

        frame_offset = 0u;
        frame_len = Search_Protocol_Frame(rec_buf + scan_offset,
                                          remain_len,
                                          &frame_offset);
        if(frame_len == 0u)
        {
            break;
        }

        if((frame_offset >= remain_len) || (frame_len > (remain_len - frame_offset)))
        {
            break;
        }

        next_offset = (uint16)(scan_offset + frame_offset + frame_len);
        if(next_offset <= scan_offset)
        {
            break;
        }

        send_count += Pv_North3_Biz_Process_645_Master_Frame(src_addr,
                                                             rec_buf + scan_offset + frame_offset,
                                                             frame_len,
                                                             app_wait_ms,
                                                             biz_wait_ms);

        scan_offset = next_offset;
    }

    return send_count;
}

/*
 * 函数功能：
 *   645 主流程入口。
 *
 * 形参说明：
 *   frame           主站发来的完整 645 请求帧。
 *   frame_len       645 请求帧长度。
 *   out_buf         输出 645 应答帧缓冲区。
 *   out_size        输出缓冲区长度。
 *   wait_ms         队列等待时间。
 *
 * 返回值：
 *   大于 0：out_buf 中生成的 645 应答帧长度；
 *   0：解析失败、DI 不支持、队列失败、等待业务响应失败或组帧失败。
 *
 * 流程：
 *   协议帧层解析 -> DI 查表层查表 -> 业务适配层发业务消息 -> 协议帧层组应答。
 *
 * 读命令：
 *   下发业务请求后，等待业务层返回数据，再组读应答帧。
 *
 * 写/设置/调控命令：
 *   下发业务请求后同样等待业务层返回，再按业务结果组应答帧给主站。
 */
PV_NORTH3_MASTER_REQ_MSG req;   //请求
PV_NORTH3_BIZ_RESP_MSG resp;    //应答
uint16 Pv_North3_Biz_Process_645_Frame(const uint8 *frame,
                                       uint16 frame_len,
                                       uint8 *out_buf,
                                       uint16 out_size,
                                       Os_Ums_t wait_ms)
{

    const PV_NORTH3_DI_ITEM *item;
    uint16 result;

    result = Pv_North3_Frame_Parse_645(frame, frame_len, &req);
    if(result != PV_NORTH3_OK)
    {
        return 0u;
    }

    req.msg_seq = Pv_North3_Biz_Next_Msg_Seq();

    item = Pv_North3_DiTable_Find(req.data_id, req.ctrl_code);
    if(item == 0)
    {
        Inos_Print("PV_App：Pv_North3_Biz_Process_645_Frame unsupported DI, di=0x%x, ctrl=0x%x", req.data_id, req.ctrl_code);
        return 0u;
    }

    memset(&resp, 0, sizeof(resp));
    //函数不为0
    if(item->handler != 0)
    {
        result = item->handler(item, &req, &resp, wait_ms);
    }
    else
    {
        result = Pv_North3_Biz_Default_Handler(item, &req, &resp, wait_ms);
    }

    if(result != (uint16)sizeof(resp))
    {
        return 0u;
    }

    return Pv_North3_Frame_Build_645_Response(&req, &resp, out_buf, out_size);
}

/*
 * 函数功能：
 *   698 主流程入口占位。
 *
 * 形参说明：
 *   frame           主站发来的完整 698 请求帧。
 *   frame_len       698 请求帧长度。
 *   out_buf         输出 698 应答帧缓冲区。
 *   out_size        输出缓冲区长度。
 *   wait_ms         队列等待时间，当前占位函数未使用。
 *
 * 返回值：
 *   当前固定返回 0，表示 698 流程尚未实现。
 *
 * 说明：
 *   后续实现 698 时，建议仍然保持：
 *   帧解析 -> OAD/DI 查表 -> 发业务消息 -> 收业务响应 -> 组 698 应答。
 */
uint16 Pv_North3_Biz_Process_698_Frame(const uint8 *frame,
                                       uint16 frame_len,
                                       uint8 *out_buf,
                                       uint16 out_size,
                                       Os_Ums_t wait_ms)
{
    (void)wait_ms;

    return Pv_North3_Frame_Process_698(frame, frame_len, out_buf, out_size);
}

