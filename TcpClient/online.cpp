#include "online.h"
#include "ui_online.h"
#include <QDebug>
#include "tcpclient.h"

Online::Online(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Online)
{
    ui->setupUi(this);
}

Online::~Online()
{
    delete ui;
}

void Online::showUsr(PDU *pdu)
{
    if (NULL == pdu) {
        return;
    }

    uint uiSize = pdu->uiMsgLen / 32;
    char caTmp[32];
    // 每次清除一下内容，防止反复添加
    ui->online_lw->clear();
    for (int i = 0; i < uiSize; i++) {
        memcpy(caTmp, (char*)pdu->caMsg + i * 32, 32);
        qDebug() << caTmp;
        ui->online_lw->addItem(caTmp);
    }
}


void Online::on_addfriend_pb_clicked()
{
    QListWidgetItem *pItem = ui->online_lw->currentItem();
    if (NULL == pItem) {
        return;
    }

    qDebug() << pItem->text();
    // 获取对面的姓名
    QString strPerUsrName = pItem->text();
    QString strLoginName = TcpClient::getInstance().getName();
    PDU *pdu = mkPDU(0);
    pdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_REQUEST;
    memcpy(pdu->caData, strPerUsrName.toStdString().c_str(), strPerUsrName.size());
    memcpy(pdu->caData + 32, strLoginName.toStdString().c_str(), strLoginName.size());

    // 发送并释放pdu
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
    free(pdu);
    pdu = NULL;

}
