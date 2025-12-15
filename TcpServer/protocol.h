#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdlib.h>
#include <unistd.h>
#include <string.h>

typedef unsigned int uint;

#define REGIST_OK  "regist ok"
#define REGIST_FAILED "regist failed : name existed"

#define LOGIN_OK  "login success!"
#define LOGIN_FAILED "login failed : The user with this pwd not exist or relogin!"

#define SEARCH_NO "no such people"
#define SEARCH_ONLINE "online"
#define SEARCH_OFFLINE "ofline"

#define UNKNOWN_ERROR "unknown error"
#define EXISTED_FRIEND "friend existed"
#define ADD_FRIEND_ONLINE "usr online"
#define ADD_FRIEND_OFFLINE "usr offline"
#define ADD_FRIEND_NO_EXIST "usr not exist in sql"

#define ADD_FRIEND_AGREE_OK "add friend ok"
#define ADD_FRIEND_AGREE_FAILED "add friend failed"

#define ADD_FRIEND_REFUSE "Your adding are refused!"

#define DEL_FRIEND_OK "delete friend ok"
#define DEL_FRIEND_FAILED "delete friend failed"

enum ENUM_MSG_TYPE {
    ENUM_MSG_TYPE_MIN = 0,
    ENUM_MSG_TYPE_REGIST_REQUEST, // 注册请求
    ENUM_MSG_TYPE_REGIST_RESPOND, // 注册响应
    ENUM_MSG_TYPE_LOGIN_REQUEST,  // 登录请求
    ENUM_MSG_TYPE_LOGIN_RESPOND,  // 登录响应
    ENUM_MSG_TYPE_ALL_ONLINE_REQUEST, // 在线用户请求
    ENUM_MSG_TYPE_ALL_ONLINE_RESPOND, // 在线用户响应
    ENUM_MSG_TYPE_SEARCH_USR_REQUEST, // 搜索用户请求
    ENUM_MSG_TYPE_SEARCH_USR_RESPOND, // 搜索用户响应
    ENUM_MSG_TYPE_ADD_FRIEND_REQUEST, // 添加好友请求
    ENUM_MSG_TYPE_ADD_FRIEND_RESPOND, // 添加好友响应
    ENUM_MSG_TYPE_ADD_FRIEND_AGREE,   // 添加好友同意
    ENUM_MSG_TYPE_ADD_FRIEND_REFUSE,  // 添加好友拒绝
    ENUM_MSG_TYPE_FLUSH_FRIEND_REQUEST,   // 刷新好友请求
    ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND,  // 刷新好友响应
    ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST, // 删除好友请求
    ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND, // 删除好友响应
    ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST, // 私聊请求
    ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND, // 私聊响应
    ENUM_MSG_TYPE_MAX = 0x00ffffff,

};

struct PDU {
    uint uiPDULen;      // 总的协议数据单元大小
    uint uiMsgType;     // 消息类型
    char caData[64];    //
    uint uiMsgLen;      // 实际消息长度
    int caMsg[];        // 实际消息
};

PDU *mkPDU(uint uiMsgLen);


#endif // PROTOCOL_H
