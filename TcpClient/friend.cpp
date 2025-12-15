#include "friend.h"
#include "tcpclient.h"
#include <QInputDialog>
#include "privatechat.h"
#include <QMessageBox>

Friend::Friend(QWidget *parent) : QWidget(parent)
{
   m_pShowMsgTE = new QTextEdit();
   m_pFriendListWidget = new QListWidget();
   m_pInputMsgLE = new QLineEdit();

   m_pDelFriendPB = new QPushButton("删除好友");
   m_pFlushFriendPB = new QPushButton("刷新好友");
   m_pShowOnlineUsrPB = new QPushButton("显示在线用户");
   m_pSearchUsrPB = new QPushButton("查找用户");
   m_pMsgSendPB = new QPushButton("信息发送");
   m_pPrivateChatPB = new QPushButton("私聊");

   QVBoxLayout *pRightPBVBL = new QVBoxLayout;
//   QVBoxLayout *pRightPBVBL = new
   pRightPBVBL->addWidget(m_pDelFriendPB);
   pRightPBVBL->addWidget(m_pFlushFriendPB);
   pRightPBVBL->addWidget(m_pShowOnlineUsrPB);
   pRightPBVBL->addWidget(m_pSearchUsrPB);
   pRightPBVBL->addWidget(m_pPrivateChatPB);

   QHBoxLayout *pTopHBL = new QHBoxLayout;
   pTopHBL->addWidget(m_pShowMsgTE);
   pTopHBL->addWidget(m_pFriendListWidget);
   pTopHBL->addLayout(pRightPBVBL);

   QHBoxLayout *pMsgHBL = new QHBoxLayout;
   pMsgHBL->addWidget(m_pInputMsgLE);
   pMsgHBL->addWidget(m_pMsgSendPB);

   m_pOnline = new Online;

   QVBoxLayout *pMain = new QVBoxLayout;
   pMain->addLayout(pTopHBL);
   pMain->addLayout(pMsgHBL);

//   void addWidget(QWidget *, int stretch = 0, Qt::Alignment alignment = Qt::Alignment());
//🧩 参数详解
//QWidget *
//作用：指向要添加到布局中的控件指针（例如 QPushButton, QLabel 等）。
//注意：布局会接管该控件的生命周期管理，通常你无需手动删除它。

//int stretch = 0 （可选，默认值为 0）
//作用：在布局方向上的拉伸因子。
//工作原理：当布局空间发生变化时，拥有更大拉伸因子的控件会获得更多的额外空间。
//示例：
//stretch=0：控件保持其初始大小。
//stretch=2 和 stretch=1：前者的空间是后者的两倍。

//Qt::Alignment alignment = Qt::Alignment() （可选）
//作用：对齐方式。用于指定控件在分配到的布局“格子”中如何对齐。
//默认值：Qt::Alignment() 通常等同于 0，表示使用布局的默认对齐方式（对于 QBoxLayout，通常是左对齐或顶部对齐）。
//常用取值：
//Qt::AlignLeft / Qt::AlignRight / Qt::AlignHCenter（水平方向）
//Qt::AlignTop / Qt::AlignBottom / Qt::AlignVCenter（垂直方向）
//Qt::AlignCenter（等同于 Qt::AlignHCenter | Qt::AlignVCenter）
//可以用 | 组合，如 Qt::AlignRight | Qt::AlignVCenter

// TODO 不过现在效果一般，会拉伸成一个固定的大小而不是和上方的内容成比例，可以使用新建一个垂直布局试试
   pMain->addWidget(m_pOnline, 1);
   m_pOnline->hide();

   setLayout(pMain);

   connect(m_pShowOnlineUsrPB, SIGNAL(clicked(bool)),
           this, SLOT(showOnline()));

   connect(m_pSearchUsrPB, SIGNAL(clicked(bool)),
           this, SLOT(searchUsr()));

   connect(m_pFlushFriendPB, SIGNAL(clicked(bool)),
           this, SLOT(flushFriend()));

   connect(m_pDelFriendPB, SIGNAL(clicked(bool)),
           this, SLOT(delFriend()));

   connect(m_pPrivateChatPB, SIGNAL(clicked(bool)),
           this, SLOT(privateChat()));
}

void Friend::showAllOnlineUsr(PDU *pdu)
{
    if (NULL == pdu) {
       return;
    }

    m_pOnline->showUsr(pdu);
}

void Friend::updateFriendList(PDU *pdu)
{
    if (NULL == pdu) {
       return;
    }
    // 清除一下原先的内容
    m_pFriendListWidget->clear();

    uint uiSize = pdu->uiMsgLen / 32;
    char caName[32] = {'\0'};
    for (uint i = 0; i < uiSize; i++) {
        // TODO 这里可以尝试换成QString
        memcpy(caName, (char*)(pdu->caMsg) + i * 32, 32);
        m_pFriendListWidget->addItem(caName);
    }

}

void Friend::showOnline()
{
   if (m_pOnline->isHidden()) {
       m_pOnline->show();

       PDU *pdu = mkPDU(0);
       pdu->uiMsgType = ENUM_MSG_TYPE_ALL_ONLINE_REQUEST;
       // 好像還沒有接受这个信号
       TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
       free(pdu);
       pdu = NULL;
;
   } else {
       m_pOnline->hide();
   }
}

void Friend::searchUsr()
{
    m_strSearchName = QInputDialog::getText(this, "搜索", "用户名:");
    if (!m_strSearchName.isEmpty()) {
        qDebug() << m_strSearchName;

        PDU *pdu = mkPDU(0);
        // TODO 拷贝m_strSearchName.size()大小的字符，不知道是否正确
        memcpy(pdu->caData, m_strSearchName.toStdString().c_str(), m_strSearchName.size());
        pdu->uiMsgType = ENUM_MSG_TYPE_SEARCH_USR_REQUEST;

        TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
        free(pdu);
        pdu = NULL;
    }

}

void Friend::flushFriend()
{
    QString strName = TcpClient::getInstance().getName();
    PDU *pdu = mkPDU(0);
    pdu->uiMsgType = ENUM_MSG_TYPE_FLUSH_FRIEND_REQUEST;
    memcpy(pdu->caData, strName.toStdString().c_str(), strName.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
    free(pdu);
    pdu = NULL;
}

void Friend::delFriend()
{

    if (NULL == m_pFriendListWidget->currentItem()) {
        return;
    } // 如果是NULL直接不操作

    // TODO 现在只显示在线好友，后续需要修改成全部好友
    QString perUsrName = m_pFriendListWidget->currentItem()->text();
    qDebug() << perUsrName;

    QString strName = TcpClient::getInstance().getName();

    PDU *pdu = mkPDU(0);
    pdu->uiMsgType = ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST;
    memcpy(pdu->caData, perUsrName.toStdString().c_str(), perUsrName.size());
    memcpy(pdu->caData + 32, strName.toStdString().c_str(), strName.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
    free(pdu);
    pdu = NULL;
}

void Friend::privateChat()
{
    if (NULL == m_pFriendListWidget->currentItem()) {
        QMessageBox::warning(this, "私聊", "请选择私聊的对象");
        return;
    }

    QString strChatName = m_pFriendListWidget->currentItem()->text();
    PrivateChat::getInstance().setChatName(strChatName);
    if (PrivateChat::getInstance().isHidden()) {
        PrivateChat::getInstance().show();
    }

}
