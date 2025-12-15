#include "mytcpsocket.h"
#include <QDebug>
#include "mytcpserver.h"

MyTcpSocket::MyTcpSocket()
{
    // 方法1：使用旧式SIGNAL/SLOT语法（需要完全匹配）
    connect(this, SIGNAL(readyRead()),
            this, SLOT(recvMsg()));

    connect(this, SIGNAL(disconnected()),
            this, SLOT(clientOffline()));
}

QString MyTcpSocket::getName()
{
   return m_strName;
}

void MyTcpSocket::recvMsg()
{
    qDebug() << this->bytesAvailable();

    uint uiPDULen = 0;
    this->read((char*)&uiPDULen, sizeof(uint));
    uint uiMsgLen = uiPDULen - sizeof(PDU);
    PDU *pdu = mkPDU(uiMsgLen);
    this->read((char*)pdu+sizeof(uint), uiPDULen-sizeof(uint));
//    this->read((char*)pdu + sizeof(uint), uiMsgLen);

    PDU *respdu;
    switch (pdu->uiMsgType)
    {
    // 对于注册请求单独处理
    case ENUM_MSG_TYPE_REGIST_REQUEST:
    {
        char caName[32] = {'\0'};
        char caPwd[32] = {'\0'};
        strncpy(caName, pdu->caData, 32);
        strncpy(caPwd, pdu->caData + 32, 32);
        bool ret = OpeDB::getInstance().handleRegist(caName, caPwd);

        respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_REGIST_RESPOND;
        if (ret) {
            strcpy(respdu->caData, REGIST_OK);
        } else {
            strcpy(respdu->caData, REGIST_FAILED);
        }

        qDebug() << "type = " << respdu->uiMsgType;
        write((char*)respdu, respdu->uiPDULen);
        free(respdu); // 释放respdu
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_LOGIN_REQUEST:
    {
        char caName[32] = {'\0'};
        char caPwd[32] = {'\0'};
        strncpy(caName, pdu->caData, 32);
        strncpy(caPwd, pdu->caData + 32, 32);
        //
        bool ret = OpeDB::getInstance().handleLogin(caName, caPwd);

        respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_LOGIN_RESPOND;
        if (ret) {
            strcpy(respdu->caData, LOGIN_OK);
            m_strName = caName;
        } else {
            strcpy(respdu->caData, LOGIN_FAILED);
        }

        qDebug() << "type = " << respdu->uiMsgType;
        write((char*)respdu, respdu->uiPDULen);
        free(respdu); // 释放respdu
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ALL_ONLINE_REQUEST:
    {
        QStringList ret = OpeDB::getInstance().handleAllOnline();
        uint uiMsgLen = ret.size() * 32;
        PDU *respdu = mkPDU(uiMsgLen);
        respdu->uiMsgType = ENUM_MSG_TYPE_ALL_ONLINE_RESPOND;
        for (int i = 0; i < ret.size(); i++) {
            memcpy((char*)(respdu->caMsg) + i * 32,
                   ret.at(i).toStdString().c_str(),
                   ret.at(i).size());
        }
        write((char*)respdu, respdu->uiPDULen);
        free(respdu); // 释放respdu
        respdu = NULL;

        break;
    }
    case ENUM_MSG_TYPE_SEARCH_USR_REQUEST:
    {

        int ret = OpeDB::getInstance().handleSearchUsr(pdu->caData);
        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_SEARCH_USR_RESPOND;
        if (-1 == ret) {
            strcpy(respdu->caData, SEARCH_NO);
        } else if (1 == ret) {
            strcpy(respdu->caData, SEARCH_ONLINE);
        } else if (0 == ret) {
            strcpy(respdu->caData, SEARCH_OFFLINE);
        }

        write((char*)respdu, respdu->uiPDULen);
        free(respdu); // 释放respdu
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_REQUEST:
    {
        // 获取到pdu，然后得到strPerUsrName和strLoginName
        // 直接从pdu数据转QString，自动以'\0'截断（前提：原始数据中有效字符后有'\0'）
//        char *strPerUsrName, *strLoginName;
//        memcpy(strPerUsrName, pdu->caData, 32);
//        memcpy(strLoginName, pdu->caData + 32, 32);
        QString strPerUsrName = QString::fromUtf8(pdu->caData);  // 自动取到第一个'\0'为止
        QString strLoginName = QString::fromUtf8(pdu->caData + 32);

        int ret = OpeDB::getInstance().handleAddFriend(strPerUsrName.toStdString().c_str(),
                                                       strLoginName.toStdString().c_str());

        // handleAddFriend :
        // 判断strPerUsrName和strLoginName是否存在
        // 判断strPerUsrName和strLoginName是否在线
        // 判断是否同名
        // 判断是否已经是好友

        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
        if (-1 == ret) {
            strcpy(respdu->caData, UNKNOWN_ERROR);

        } else if (0 == ret) {
            strcpy(respdu->caData, EXISTED_FRIEND);

        } else if (1 == ret) {
            strcpy(respdu->caData, ADD_FRIEND_ONLINE);
            MyTcpServer::getInstance().resend(strPerUsrName.toStdString().c_str(), pdu);

        } else if (2 == ret) {
            strcpy(respdu->caData, ADD_FRIEND_OFFLINE);

        } else if (3 == ret) {
            strcpy(respdu->caData, ADD_FRIEND_NO_EXIST);

        }

        // 如果是正常状况，暂时先不返回respdu，异常情况提前返回
        if (1 != ret) write((char*)respdu, respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_AGREE:
    {
        // 同意
        QString strPerUsrName = QString::fromUtf8(pdu->caData);  // 自动取到第一个'\0'为止
        QString strLoginName = QString::fromUtf8(pdu->caData + 32);

        bool ret = OpeDB::getInstance().handleAgreeAddFriend(strPerUsrName.toStdString().c_str(),
                                                       strLoginName.toStdString().c_str());

        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
        if (true == ret) {
            strcpy(respdu->caData, ADD_FRIEND_AGREE_OK);
        } else {
            strcpy(respdu->caData, ADD_FRIEND_AGREE_FAILED);
        }
        write((char*)respdu, respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_REFUSE:
    {
        // 拒绝
        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
        strcpy(respdu->caData, ADD_FRIEND_REFUSE);
        write((char*)respdu, respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_FLUSH_FRIEND_REQUEST:
    {
        // 刷新好友请求
        QString strName = QString::fromUtf8(pdu->caData);  // 自动取到第一个'\0'为止
//        QString strLoginName = QString::fromUtf8(pdu->caData + 32);
        QStringList ret = OpeDB::getInstance().handleFlushFriend(strName.toStdString().c_str());

        uint uiMsgLen = 32 * ret.size();
        PDU *respdu = mkPDU(uiMsgLen);
        respdu->uiMsgType = ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND;
        for (int i = 0; i < ret.size(); i++) {
            memcpy((char*)(respdu->caMsg) + i * 32,
                   ret.at(i).toStdString().c_str(),
                   ret.at(i).size());
        }

        write((char*)respdu, respdu->uiPDULen);
        free(respdu);
        respdu = NULL;

        break;
    }
    case ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST:
    {
        QString strPerUsrName = QString::fromUtf8(pdu->caData);  // 自动取到第一个'\0'为止
        QString strLoginName = QString::fromUtf8(pdu->caData + 32);
        OpeDB::getInstance().handleDeleteFriend(strPerUsrName.toStdString().c_str(), strLoginName.toStdString().c_str());

        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND;
        strcpy(respdu->caData, DEL_FRIEND_OK);
        write((char*)respdu, respdu->uiPDULen);
        free(respdu);
        respdu = NULL;

        MyTcpServer::getInstance().resend(strPerUsrName.toStdString().c_str(), pdu);

        break;
    }
    case ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST:
    {
        QString strPerUsrName = QString::fromUtf8(pdu->caData);  // 自动取到第一个'\0'为止
        QString strLoginName = QString::fromUtf8(pdu->caData + 32);

        qDebug() << strPerUsrName;

//        PDU *respdu = mkPDU(pdu->uiMsgLen);
//        respdu->uiMsgType = ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND;
//        strcpy((char*)respdu->caData, (char*)pdu->caData);
//        strcpy((char*)respdu->caMsg, (char*)pdu->caMsg);
//        write((char*)respdu, respdu->uiPDULen);
//        MyTcpServer::getInstance().resend(strLoginName.toStdString().c_str(), respdu);
//        free(respdu);
//        respdu = NULL;

//        MyTcpServer::getInstance().resend(strLoginName.toStdString().c_str(), pdu);
        MyTcpServer::getInstance().resend(strPerUsrName.toStdString().c_str(), pdu);


        // TODO 直接改一个类型就转发使用我感觉非常危险, 需要修改
//        直接赋值（最简洁，推荐）
//        PDU respdu = *pdu;
//        respdu.uiMsgType = ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND;
//        write((char*)&respdu, respdu.uiPDULen);
//        free(&respdu);

        break;
    }
    default:
        break;

    }

    free(pdu); // 释放pdu
    pdu = NULL;
    //    qDebug() << caName << caPwd << pdu->uiMsgType;
}

void MyTcpSocket::clientOffline()
{
    OpeDB::getInstance().handleOffline(m_strName.toStdString().c_str());
    emit offline(this);
}


