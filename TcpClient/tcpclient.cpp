#include "tcpclient.h"
#include "ui_tcpclient.h"
#include <QBitArray>
#include <QByteArray>
#include <QDebug>
#include <QMessageBox>
#include <QHostAddress>
#include "privatechat.h"

TcpClient::TcpClient(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TcpClient)
{
    ui->setupUi(this);
    resize(500, 250);
    loadConfig();

    connect(&m_tcpSocket, SIGNAL(connected())
            , this, SLOT(showConnect()));
    connect(&m_tcpSocket, SIGNAL(readyRead())
            , this, SLOT(recvMsg()));

    // 连接服务器
    m_tcpSocket.connectToHost(QHostAddress(m_strIP), m_usPort);

}

TcpClient::~TcpClient()
{
    delete ui;
}

void TcpClient::loadConfig()
{
    QFile file(":/client.config");
    if (file.open(QIODevice::ReadOnly)) {
        QByteArray baData = file.readAll();
        QString strData = baData.toStdString().c_str();

        file.close();
        strData.replace("\r\n", " ");

        QStringList strList = strData.split(" ");
        m_strIP = strList.at(0);
        m_usPort = strList.at(1).toUShort();
        qDebug() << "ip: " << m_strIP << ", port: " << m_usPort;
    }
    else {
        QMessageBox::critical(this, "open config", "open config failed");
    }

}

TcpClient &TcpClient::getInstance()
{
    static TcpClient instance;
    return instance;
}

QTcpSocket &TcpClient::getTcpSocket()
{
   return m_tcpSocket;
}

void TcpClient::showConnect()
{
    QMessageBox::information(this, "连接服务器", "连接服务器成功！");
}

void TcpClient::recvMsg()
{
    qDebug() << m_tcpSocket.bytesAvailable();

    uint uiPDULen = 0;
    m_tcpSocket.read((char*)&uiPDULen, sizeof(uint));
    uint uiMsgLen = uiPDULen - sizeof(PDU);
    PDU *pdu = mkPDU(uiMsgLen);
    m_tcpSocket.read((char*)pdu+sizeof(uint), uiPDULen-sizeof(uint));
//    this->read((char*)pdu + sizeof(uint), uiMsgLen);

    switch (pdu->uiMsgType)
    {
    // 对于注册请求单独处理
    case ENUM_MSG_TYPE_REGIST_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_REGIST_RESPOND case";
        qDebug() << pdu->caData;
//        qDebug() << REGIST_OK;
//        qDebug() << REGIST_FAILED;
        if (0 == strcmp(pdu->caData, REGIST_OK))
        {
            QMessageBox::information(this, "注册", "注册成功");
        }
        else if (0 == strcmp(pdu->caData, REGIST_FAILED))
        {
            QMessageBox::information(this, "注册", REGIST_FAILED);
        }
        break;
    }
    // 对于登录请求单独处理
    case ENUM_MSG_TYPE_LOGIN_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_LOGIN_RESPOND case";
        qDebug() << pdu->caData;
//        qDebug() << LOGIN_OK;
//        qDebug() << LOGIN_FAILED;
        if (0 == strcmp(pdu->caData, LOGIN_OK))
        {
            QMessageBox::information(this, "登录", "登录成功");
            OpeWidget::getInstance().show();
            this->hide();
        }
        else if (0 == strcmp(pdu->caData, LOGIN_FAILED))
        {
            QMessageBox::information(this, "登录", LOGIN_FAILED);
        }
        break;
    }
    case ENUM_MSG_TYPE_ALL_ONLINE_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_ALL_ONLINE_RESPOND case";
        OpeWidget::getInstance().getFriend()->showAllOnlineUsr(pdu);
        break;
    }
    case ENUM_MSG_TYPE_SEARCH_USR_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_SEARCH_USR_RESPOND case";
        // 回复
        if (0 == strcmp(SEARCH_NO, pdu->caData)) {
            QMessageBox::information(this, "搜索", QString("%1: not exist").arg(OpeWidget::getInstance().getFriend()->m_strSearchName));
        } else if (0 == strcmp(SEARCH_ONLINE, pdu->caData)) {
            QMessageBox::information(this, "搜索", QString("%1: online").arg(OpeWidget::getInstance().getFriend()->m_strSearchName));
        } else if (0 == strcmp(SEARCH_OFFLINE, pdu->caData)) {
            QMessageBox::information(this, "搜索", QString("%1: offline").arg(OpeWidget::getInstance().getFriend()->m_strSearchName));
        }
        break;
    }
    // perName对应的用户对于转发信息进行处理
    case ENUM_MSG_TYPE_ADD_FRIEND_REQUEST:
    {
        qDebug() << "ENUM_MSG_TYPE_ADD_FRIEND_REQUEST case";
        QString strPerUsrName = QString::fromUtf8(pdu->caData);  // 自动取到第一个'\0'为止
        QString strLoginName = QString::fromUtf8(pdu->caData + 32);
        int ret = QMessageBox::information(this, "添加好友", QString("%1 want to add you as friend ?").arg(strLoginName),
                                 QMessageBox::Yes, QMessageBox::No);

        PDU *respdu = mkPDU(0);
        memcpy(respdu->caData, pdu->caData, 64);
        if (QMessageBox::Yes == ret) {
            respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_AGREE;
        } else if (QMessageBox::No == ret) {
            respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_REFUSE;
        }
        m_tcpSocket.write((char*)respdu, respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;

    }
    // 接收addFriend的响应
    case ENUM_MSG_TYPE_ADD_FRIEND_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_ADD_FRIEND_RESPOND case";
        QMessageBox::information(this, "添加好友", pdu->caData);
        break;

    }
    case ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND case";
        OpeWidget::getInstance().getFriend()->updateFriendList(pdu);
        break;
    }
    case ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST: {
        qDebug() << "ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST case";
        QString strLoginName = QString::fromUtf8(pdu->caData + 32);
        QMessageBox::information(this, "删除好友", QString("您被%1删除了好友").arg(strLoginName));
        break;
    }
    case ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND: {
        qDebug() << "ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND case";
        QMessageBox::information(this, "删除好友", "删除好友成功");
        break;
    }
    case ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST:
    {
        qDebug() << "ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST case";
        if (PrivateChat::getInstance().isHidden()) {
            QString loginName = QString::fromUtf8(pdu->caData + 32);
            PrivateChat::getInstance().setChatName(loginName);
            PrivateChat::getInstance().show();
        }
        PrivateChat::getInstance().updateMsg(pdu);
        break;
    }
    case ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND:
    {
        qDebug() << "ENUM_MSG_TYPE_PRIVATE_CHAT_RESPOND case";
        if (PrivateChat::getInstance().isHidden()) {
            PrivateChat::getInstance().show();
        }
        PrivateChat::getInstance().updateMsg(pdu);
        break;
    }
    default:
        qDebug() << "default case";
        break;

    }

    free(pdu); // 释放pdu
    pdu = NULL;
}

QString TcpClient::getName()
{
    return m_strLoginName;
}


//void TcpClient::on_pushButton_clicked()
//{
//    QString strMsg = ui->lineEdit->text();
//    qDebug() << (char*)(strMsg.toStdString().c_str());

//    if (!strMsg.isEmpty()) {
//        PDU *pdu = mkPDU(strMsg.size() + 1);
//        pdu->uiMsgType = 8888;
//        memcpy(pdu->caMsg, strMsg.toStdString().c_str(), strMsg.size());
//        qDebug() << (char*)(pdu->caMsg);

//        m_tcpSocket.write((char*)pdu, pdu->uiPDULen);

//        // 释放pdu
//        free(pdu);
//        pdu = NULL;

//    }
//    else {
//        QMessageBox::warning(this, "信息发送", "发送的信息不能为空");
//    }

//}


void TcpClient::on_login_pb_clicked()
{
    QString strName = ui->name_le->text();
    QString strPwd = ui->pwd_le->text();

    if (!strName.isEmpty() && !strPwd.isEmpty()) {
        PDU *pdu = mkPDU(0);
        m_strLoginName = strName;
        OpeWidget::getInstance().setWindowTitle(m_strLoginName);
        pdu->uiMsgType = ENUM_MSG_TYPE::ENUM_MSG_TYPE_LOGIN_REQUEST;
        strncpy(pdu->caData, strName.toStdString().c_str(), 32);
        strncpy(pdu->caData + 32, strPwd.toStdString().c_str(), 32);

        m_tcpSocket.write((char*)pdu, pdu->uiPDULen);
        free(pdu); // 释放pdu
        pdu = NULL;
    }
    // 否则提示用户名或密码不能为空
    else {
        QMessageBox::warning(this, "登录", "登录失败：用户名或者密码不能为空");
    }

}

void TcpClient::on_regist_pb_clicked()
{
    QString strName = ui->name_le->text();
    QString strPwd = ui->pwd_le->text();

    if (!strName.isEmpty() && !strPwd.isEmpty()) {
        PDU *pdu = mkPDU(0);
        pdu->uiMsgType = ENUM_MSG_TYPE::ENUM_MSG_TYPE_REGIST_REQUEST;
        strncpy(pdu->caData, strName.toStdString().c_str(), 32);
        strncpy(pdu->caData + 32, strPwd.toStdString().c_str(), 32);

        m_tcpSocket.write((char*)pdu, pdu->uiPDULen);
        free(pdu); // 释放pdu
        pdu = NULL;
    }
    // 否则提示用户名或密码不能为空
    else {
        QMessageBox::warning(this, "注册", "注册失败：用户名或者密码不能为空");
    }

}

void TcpClient::on_logout_pb_clicked()
{

}
