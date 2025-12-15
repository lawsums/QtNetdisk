#include "privatechat.h"
#include "tcpclient.h"
#include "ui_privatechat.h"
#include <QMessageBox>

PrivateChat::PrivateChat(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PrivateChat)
{
    ui->setupUi(this);
}

PrivateChat::~PrivateChat()
{
    delete ui;
}

PrivateChat &PrivateChat::getInstance()
{
    static PrivateChat instance;
    return instance;
}

void PrivateChat::setChatName(QString strName)
{
    m_strChatName = strName;
    m_strLoginName = TcpClient::getInstance().getName();
    qDebug() << "m_strChatName = " << m_strChatName;
    qDebug() << "m_strLoginName = " << m_strLoginName;
}

void PrivateChat::updateMsg(const PDU *pdu)
{
    if (NULL == pdu) {
        return;
    }

//    QString caStrName = QString::fromUtf8(pdu->caData + 32);
//    QString strMsg = QString("%1 says:\n    %2").arg(caStrName).arg((char*)pdu->caMsg);

    QString strMsg = QString("%1 says:\n    %2").arg(m_strChatName).arg((char*)pdu->caMsg);
    ui->showMsg_te->append(strMsg);
    qDebug() << "TcpClient::getInstance().getName() = " << TcpClient::getInstance().getName();
}

void PrivateChat::on_sendMsg_pb_clicked()
{
    QString strMsg = ui->inputMsg_le->text();
    // 清空发送输入框
    ui->inputMsg_le->clear();
    // 将信息自己显示一份
    ui->showMsg_te->append(QString("%1:\n    %2").arg(TcpClient::getInstance().getName()).arg(strMsg));

    if (strMsg.isEmpty()) {
        QMessageBox::warning(this, "", "消息不能为空");
        return;
    }

    PDU *pdu = mkPDU(strMsg.size());
    pdu->uiMsgType = ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST;
    memcpy(pdu->caData, m_strChatName.toStdString().c_str(), m_strChatName.size());
    memcpy(pdu->caData + 32, m_strLoginName.toStdString().c_str(), m_strLoginName.size());
    strcpy((char*)pdu->caMsg, strMsg.toStdString().c_str());

    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
    free(pdu);
    pdu = NULL;

}
