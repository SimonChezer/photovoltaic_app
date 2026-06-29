#include "main.h"
#include "Com_MsgList.h"

//消息目标列表定义
Msg_Target_t Msg_Target[COM_ID_NUM] = 
{
    {COM_ID_NORTH, "Task_NCommu"},
    {COM_ID_PVFUN, "Task_Photovoltaic"},
    {COM_ID_SOUTH, "Task_SDevice"},
};

//消息队列列表定义
Com_MsgList_t COM_MsgList[COM_MSG_LIST_NUM] = {
    {COM_ID_NORTH, COM_ID_PVFUN, COM_MSG_LIST_N_PV_ID, INOS_HANDLE_NULL, {0, NULL}, "N->PV"},
    {COM_ID_PVFUN, COM_ID_NORTH, COM_MSG_LIST_PV_N_ID, INOS_HANDLE_NULL, {0, NULL}, "PV->N"},
    {COM_ID_SOUTH, COM_ID_PVFUN, COM_MSG_LIST_S_PV_ID, INOS_HANDLE_NULL, {0, NULL}, "S->PV"},
    {COM_ID_PVFUN, COM_ID_SOUTH, COM_MSG_LIST_PV_S_ID, INOS_HANDLE_NULL, {0, NULL}, "PV->S"},
};

//消息队列初始化
void Com_MsgList_Init(void)
{
    //创建消息队列
    for(uint8 i = 0; i < COM_MSG_LIST_NUM; i++)
    {
        COM_MsgList[i].Com_MsgList_ID = i;
        COM_MsgList[i].h_Msg = Inos_Task_Message_Create(COM_MSG_MAX_LANGTH);
        if(INOS_HANDLE_ERR == COM_MsgList[i].h_Msg)
        {//消息队列创建失败
            Inos_Print("PV_App：Com_MsgList_Init, MSGID[%d] 消息队列[%s]创建失败", i, COM_MsgList[i].Com_MsgList_Name);
        }
        else
        {//消息队列创建成功
            Inos_Print("PV_App：Com_MsgList_Init, MSGID[%d] 消息队列[%s]创建成功", i, COM_MsgList[i].Com_MsgList_Name);
        }
    }
}

//消息发送
uint8 MsgList_Send(Com_MsgList_t* pcomMsg_list)
{
    uint16 SendStatus = 0;
    //消息队列句柄合法性判断
    if(INOS_HANDLE_ERR == pcomMsg_list->h_Msg)
    {
        Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息队列句柄为空", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_HANDLE_ERR;
    }
    //消息指针合法性判断
    if(NULL == pcomMsg_list->Com_Msg.pCom_Msg_Data)
    {
        Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息指针为空", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_BUFFER_ERR;
    }

    //消息长度合法性判断
    if(0 == pcomMsg_list->Com_Msg.Com_Msg_Len)
    {
        Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息长度为0", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_LENGTH_ERR;
    }

    //消息长度合法性判断
    if(pcomMsg_list->Com_Msg.Com_Msg_Len > COM_MSG_MAX_LANGTH)
    {
        Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息长度[%d]超出最大长度[%d]", pcomMsg_list->Com_MsgList_ID, pcomMsg_list->Com_Msg.Com_Msg_Len, COM_MSG_MAX_LANGTH);
        return COM_MSG_LENGTH_ERR;
    }

    //消息队列ID合法性判断
    if(pcomMsg_list->Com_MsgList_ID < COM_MSG_LIST_NUM)
    {
        SendStatus = Inos_Task_Message_Send(pcomMsg_list->h_Msg, pcomMsg_list->Com_Msg.pCom_Msg_Data, pcomMsg_list->Com_Msg.Com_Msg_Len, 0);
        if(SendStatus == pcomMsg_list->Com_Msg.Com_Msg_Len)
        {
            Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息发送成功 长度[%d]", pcomMsg_list->Com_MsgList_ID, pcomMsg_list->Com_Msg.Com_Msg_Len);
            return COM_MSG_SUCCESS;
        }
        else
        {
            Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息发送失败", pcomMsg_list->Com_MsgList_ID);
            return COM_MSG_FULL_ERR;
        }
    }
    else
    {
        Inos_Print("PV_App：Com_MsgList_Send, MSGID[%d] 消息队列ID超出范围", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_INVAILD_ERR;
    }
}

//消息接收
uint8 MsgList_Receive(Com_MsgList_t* pcomMsg_list)
{
    uint16 RecLen = 0;
    //消息队列句柄合法性判断
    if(INOS_HANDLE_ERR == pcomMsg_list->h_Msg)
    {
        Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 消息队列句柄为空", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_HANDLE_ERR;
    }
    //消息指针合法性判断
    if((NULL == pcomMsg_list->Com_Msg.pCom_Msg_Data)||(0 == pcomMsg_list->Com_Msg.pCom_Msg_Data))
    {
        Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 消息指针为空", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_BUFFER_ERR;
    }
    //消息队列ID合法性判断
    if(pcomMsg_list->Com_MsgList_ID < COM_MSG_LIST_NUM)
    {
        RecLen = Inos_Task_Message_Rec(pcomMsg_list->h_Msg, pcomMsg_list->Com_Msg.pCom_Msg_Data, COM_MSG_MAX_LANGTH, 0);
        if(RecLen > 0)
        {
            Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 消息接收成功 长度[%d]", pcomMsg_list->Com_MsgList_ID, RecLen);
            pcomMsg_list->Com_Msg.Com_Msg_Len = RecLen;
            return COM_MSG_SUCCESS;
        }
        else
        {
            //Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 数据长度为0", pcomMsg_list->Com_MsgList_ID);
            pcomMsg_list->Com_Msg.Com_Msg_Len = 0;
            return COM_MSG_NULL_ERR;
        }
    }
    else
    {
        Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 消息队列ID超出范围", pcomMsg_list->Com_MsgList_ID);
        return COM_MSG_INVAILD_ERR;
    }
}

uint16 getCurrentTaskID(void)
{
    for(uint8 i = 0; i < COM_ID_NUM; i++)
    {
        if(0 == strcmp((char*)Msg_Target[i].Msg_TaskName, Inos_Task_Name_Get()))
        {
            return Msg_Target[i].Msg_TargetID;
        }
    }
    return COM_ID_ERR;
}

//消息队列ID选择
uint8 selectList_ID(uint16 sourceID, uint16 targetID)
{
    uint8 MsgList_ID = COM_MSG_INVAILD_ERR;
    for(uint8 i = 0; i < COM_MSG_LIST_NUM; i++)
    {
        //判断是否找到对应源和目标地址对应消息队列ID
        if((sourceID == COM_MsgList[i].Com_Msg_sID) && (targetID == COM_MsgList[i].Com_Msg_dID))
        {
            MsgList_ID = i;
            break;
        }
    }

    return MsgList_ID;
}

//消息队列发送（各任务共享调用）
uint8 Common_MsgList_Send(uint16 targetID, void* const pSendBuf, uint16 uSendLen)
{
    //消息队列ID选择
    uint8 MsgList_ID = COM_MSG_INVAILD_ERR;
    uint16 currentTaskID = 0;

    // 获取当前调用任务的ID
    currentTaskID = getCurrentTaskID();
    if(COM_ID_ERR == currentTaskID)
    {
        Inos_Print("PV_App：Com_MsgList_Send, 当前任务ID获取失败");
        return COM_MSG_TASK_ERR;
    }

    //缓存有效性判断
    if(NULL == pSendBuf)
    {
        Inos_Print("PV_App：Com_MsgList_Send, 消息数据指针为空");
        return COM_MSG_BUFFER_ERR;
    }

    //消息长度有效性判断
    if((uSendLen > COM_MSG_MAX_LANGTH)||(0 == uSendLen))
    {
        Inos_Print("PV_App：Com_MsgList_Send, 消息长度[%d]异常", uSendLen);
        return COM_MSG_LENGTH_ERR;
    }
    
    //消息队列ID选择
    MsgList_ID = selectList_ID(currentTaskID, targetID);    
    if(COM_MSG_INVAILD_ERR == MsgList_ID)
    {
        Inos_Print("PV_App：Com_MsgList_Send, 消息队列ID选择失败, currentTaskID[%d], targetID[%d]", currentTaskID, targetID);
        return COM_MSG_INVAILD_ERR;
    }
    //消息列表结构体赋值
    COM_MsgList[MsgList_ID].Com_Msg.Com_Msg_Len = uSendLen;
    COM_MsgList[MsgList_ID].Com_Msg.pCom_Msg_Data = (uint8*)pSendBuf;
    //发送
    return MsgList_Send(&COM_MsgList[MsgList_ID]);
}
//消息队列接收（各任务共享调用）
uint8 Common_MsgList_Receive(uint16* sourceID, void* const pRevBuf, uint16* pRevLen, uint16 uMaxLen)
{
    uint8 Status = COM_MSG_NULL_ERR;
    // 获取当前调用任务的ID
    uint16 currentTaskID = getCurrentTaskID();
    if(COM_ID_ERR == currentTaskID)
    {
        Inos_Print("PV_App：Com_MsgList_Receive, 当前任务ID获取失败");
        return COM_MSG_TASK_ERR;
    }

    //缓存有效性判断
    if(NULL == pRevBuf || NULL == pRevLen)
    {
        Inos_Print("PV_App：Com_MsgList_Receive, 消息数据指针为空");
        return COM_MSG_BUFFER_ERR;
    }

    //消息长度有效性判断
    if(0 == uMaxLen)
    {
        Inos_Print("PV_App：Com_MsgList_Receive, 消息长度[%d]异常", uMaxLen);
        return COM_MSG_LENGTH_ERR;
    }

    //搜索该目标地址的所有消息队列
    for(uint8 i = 0; i < COM_MSG_LIST_NUM; i++)
    {
        if(currentTaskID == COM_MsgList[i].Com_Msg_dID)
        {
            COM_MsgList[i].Com_Msg.pCom_Msg_Data = pRevBuf;
            Status = MsgList_Receive(&COM_MsgList[i]);
            //数据返回成功且数据长度不为0
            if((COM_MSG_SUCCESS == Status) && (COM_MsgList[i].Com_Msg.Com_Msg_Len > 0))
            {
                if(COM_MsgList[i].Com_Msg.Com_Msg_Len > uMaxLen)
                {
                    Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 消息长度[%d] 接收数据超出最大长度[%d]", COM_MsgList[i].Com_MsgList_ID, COM_MsgList[i].Com_Msg.Com_Msg_Len, uMaxLen);
                    return COM_MSG_LENGTH_ERR;
                }
                *sourceID = COM_MsgList[i].Com_Msg_sID;
                *pRevLen = COM_MsgList[i].Com_Msg.Com_Msg_Len;
                memcpy(pRevBuf, COM_MsgList[i].Com_Msg.pCom_Msg_Data, COM_MsgList[i].Com_Msg.Com_Msg_Len);
                break;
            }
            //数据长度为0
            else if((COM_MSG_NULL_ERR == Status) && (COM_MsgList[i].Com_Msg.Com_Msg_Len == 0))
            {
                *pRevLen = 0;
                continue;
            }
            else
            {
                Inos_Print("PV_App：Com_MsgList_Receive, MSGID[%d] 消息接收失败, Status[%d]", COM_MsgList[i].Com_MsgList_ID, Status);
                continue;
            }
        }
    }
    return Status;
}


//消息队列发送响应（各任务共享调用）
uint8 Common_MsgList_SendResponse(uint16 sourceID, uint16 targetID, void* const pSendRevBuf, uint16* pSendRevLen, uint16 uMaxLen, uint16 uTimeoutMs)
{
    // 消息队列ID选择
    uint8 MsgList_ID = COM_MSG_INVAILD_ERR;
    // 当前任务ID
    uint16 currentTaskID = 0;
    // 消息发送长度
    uint16 uSendRevLen = *pSendRevLen;
    // 消息接收长度指针
    uint16* pRevLen16 = (uint16*)pSendRevLen;
    // 消息发送接收状态
    uint8 Status = COM_MSG_NULL_ERR;

    // 获取当前调用任务的ID
    currentTaskID = getCurrentTaskID();
    if(COM_ID_ERR == currentTaskID)
    {
        Inos_Print("PV_App：Com_MsgList_SendResponse, 当前任务ID获取失败");
        return COM_MSG_TASK_ERR;
    }
    
    //缓存有效性判断
    if(NULL == pSendRevBuf)
    {
        Inos_Print("PV_App：Com_MsgList_SendResponse, 消息数据指针为空");
        return COM_MSG_BUFFER_ERR;
    }

    //消息长度有效性判断
    if((uSendRevLen > COM_MSG_MAX_LANGTH)||(0 == uSendRevLen))
    {
        Inos_Print("PV_App：Com_MsgList_SendResponse, 消息发送长度[%d]异常", uSendRevLen);
        return COM_MSG_LENGTH_ERR;
    }

    //判断源消息有效性
    if(sourceID != currentTaskID)
    {
        Inos_Print("PV_App：Com_MsgList_SendResponse, 源消息ID[%d] 与当前任务ID[%d] 不一致", sourceID, currentTaskID);
        return COM_MSG_TARGET_ERR;
    }

    //消息队列ID选择
    MsgList_ID = selectList_ID(sourceID, targetID);    
    if(COM_MSG_INVAILD_ERR == MsgList_ID)
    {
        Inos_Print("PV_App：Com_MsgList_SendResponse, 消息队列ID选择失败, sourceID[%d], targetID[%d]", sourceID, targetID);
        return COM_MSG_INVAILD_ERR;
    }
    //消息列表结构体赋值
    COM_MsgList[MsgList_ID].Com_Msg.Com_Msg_Len = uSendRevLen;
    COM_MsgList[MsgList_ID].Com_Msg.pCom_Msg_Data = (uint8*)pSendRevBuf;
    //发送
    Status = MsgList_Send(&COM_MsgList[MsgList_ID]);
    
    //等待回复（每10ms检查接收）
    if(COM_MSG_SUCCESS == Status)
    {//发送成功
        
        //消息队列ID选择(接收源与目标对调)
        MsgList_ID = selectList_ID(targetID, sourceID);    
        if(COM_MSG_INVAILD_ERR == MsgList_ID)
        {
            Inos_Print("PV_App：Com_MsgList_SendResponse, 消息队列ID选择失败, targetID[%d], sourceID[%d]", targetID, sourceID);
            return COM_MSG_INVAILD_ERR;
        }
        //消息列表结构体赋值
        COM_MsgList[MsgList_ID].Com_Msg.pCom_Msg_Data = (uint8*)pSendRevBuf;
        
        //获取当前毫秒计数器
        uint64 uNowTime = Inos_MsCount_Get();
        uint64 uEndTime = uNowTime + uTimeoutMs;
        //判断是否超时
        while(uNowTime < uEndTime)
        {
            Status = MsgList_Receive(&COM_MsgList[MsgList_ID]);
            if(COM_MSG_SUCCESS == Status)
            {
                break;
            }
            else if(COM_MSG_NULL_ERR == Status)
            {

                uNowTime = Inos_MsCount_Get();
                Inos_Task_DelayMs(10);
                *pRevLen16 = 0;
                Status = COM_MSG_TIMEOUT_ERR;
                continue;
            }
            else
            {
                Inos_Print("PV_App：Com_MsgList_SendResponse, MSGID[%d] 消息接收失败, Status[%d]", COM_MsgList[MsgList_ID].Com_MsgList_ID, Status);
                break;
            }
        }
        if(COM_MSG_SUCCESS == Status)
        {
            
            if(COM_MsgList[MsgList_ID].Com_Msg.Com_Msg_Len > uMaxLen)
            {
                Inos_Print("PV_App：Com_MsgList_SendResponse, MSGID[%d] 消息长度[%d] 接收数据超出最大长度[%d]", COM_MsgList[MsgList_ID].Com_MsgList_ID, COM_MsgList[MsgList_ID].Com_Msg.Com_Msg_Len, uMaxLen);
                return COM_MSG_LENGTH_ERR;
            }
            *pRevLen16 = COM_MsgList[MsgList_ID].Com_Msg.Com_Msg_Len;
            memcpy(pSendRevBuf, COM_MsgList[MsgList_ID].Com_Msg.pCom_Msg_Data, COM_MsgList[MsgList_ID].Com_Msg.Com_Msg_Len);
        }
        return Status;
    }
    else
    {
        Inos_Print("PV_App：Com_MsgList_SendResponse, MSGID[%d] 消息发送失败, Status[%d]", COM_MsgList[MsgList_ID].Com_MsgList_ID, Status);
        return Status;
    }
}

//消息队列测试（北向任务调用）
void test_N_MsgList(void)
{
    Inos_Task_DelayMs(10000);
    uint8 Status = 0;
    static uint8 testBuf1[10] = {0};
    uint16 testLen = 0;
    uint16 testRevID = 0;
    while(1)
    {
        Inos_Task_DelayMs(50);
        //处理接收
        Status = Common_MsgList_Receive(&testRevID, testBuf1, &testLen, 10);
        if(COM_MSG_SUCCESS == Status)
        {
            Inos_Print("PV_App：test_N_MsgList, 北向数据接收成功, testRevID[%d] Status[%d] testBuf1[%s], testLen[%d]", testRevID, Status, testBuf1, testLen);
        }
        else if(COM_MSG_NULL_ERR == Status)
        {
            //Inos_Print("PV_App：test_N_MsgList, 北向数据接收为空");
            continue;
        }
        else
        {
            Inos_Print("PV_App：test_N_MsgList, 北向数据接收失败, testRevID[%d] Status[%d]", testRevID, Status);
            continue;
        }
        if(testLen>0)
        {
            //处理发送(将收到数据发送回去)
            Status = Common_MsgList_Send(testRevID,testBuf1, 10);
            if(COM_MSG_SUCCESS == Status)
            {
                Inos_Print("PV_App：test_N_MsgList, 北向数据发送成功, testRevID[%d] Status[%d]", testRevID, Status);
            }
            else
            {
                Inos_Print("PV_App：test_N_MsgList, 北向数据发送失败, testRevID[%d] Status[%d]", testRevID, Status);
            }
        }
    }
}

//消息队列测试（南向任务调用）  
void test_S_MsgList(void)
{
    Inos_Task_DelayMs(10000);
    uint8 Status = 0;
    static uint8 testBuf2[10] = {0};
    uint16 testLen = 0;
    uint16 testRevID = 0;
    while(1)
    {
        Inos_Task_DelayMs(50);
        //处理接收
        Status = Common_MsgList_Receive(&testRevID, testBuf2, &testLen, 10);
        if(COM_MSG_SUCCESS == Status)
        {
            Inos_Print("PV_App：test_S_MsgList, 南向数据接收成功, testRevID[%d] Status[%d] testBuf2[%s], testLen[%d]", testRevID, Status, testBuf2, testLen);
        }
        else if(COM_MSG_NULL_ERR == Status)
        {
            //Inos_Print("PV_App：test_S_MsgList, 南向数据接收为空");
            continue;
        }
        else
        {
            Inos_Print("PV_App：test_S_MsgList, 南向数据接收失败, testRevID[%d] Status[%d]", testRevID, Status);
            continue;
        }
        if(testLen>0)
        {
            //处理发送(将收到数据发送回去)
            Status = Common_MsgList_Send(testRevID,testBuf2, 10);
            if(COM_MSG_SUCCESS == Status)
            {
                Inos_Print("PV_App：test_S_MsgList, 南向数据发送成功, testRevID[%d] Status[%d]", testRevID, Status);
            }
            else
            {
                Inos_Print("PV_App：test_S_MsgList, 南向数据发送失败, testRevID[%d] Status[%d]", testRevID, Status);
            }
        }
    }
}

//消息队列测试（光伏任务调用）
void test_PV_MsgList(void)
{
    Inos_Task_DelayMs(10000);
    uint8 Status = 0;
    static uint8 testBuf3[10] = {0};
    uint16 testLen = 0;
    while(1)
    {
        Inos_Task_DelayMs(1000);
        //测试发送给北向任务并等待响应
        testLen = 10;
        memcpy(testBuf3, "123456789", testLen);
        Status = Common_MsgList_SendResponse(COM_ID_PVFUN, COM_ID_NORTH, testBuf3, &testLen, 10, 5000);
        if(COM_MSG_SUCCESS == Status)
        {
            Inos_Print("PV_App：test_PV_MsgList, 数据发送接收成功（PV<->NORTH）, testBuf3[%s], testLen[%d]", testBuf3, testLen);
        }
        else
        {
            Inos_Print("PV_App：test_PV_MsgList, 数据发送接收失败（PV<->NORTH）, Status[%d]", Status);
        }
        
        //测试发送给南向任务并等待响应
        testLen = 10;
        memcpy(testBuf3, "987654321", testLen);
        Status = Common_MsgList_SendResponse(COM_ID_PVFUN, COM_ID_SOUTH, testBuf3, &testLen, 10, 5000);
        if(COM_MSG_SUCCESS == Status)
        {
            Inos_Print("PV_App：test_PV_MsgList, 数据发送接收成功（PV<->SOUTH）, testBuf3[%s], testLen[%d]", testBuf3, testLen);
        }
        else
        {
            Inos_Print("PV_App：test_PV_MsgList, 数据发送接收失败（PV<->SOUTH）, Status[%d]", Status);
        }
    }
}


