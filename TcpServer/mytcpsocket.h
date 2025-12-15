#ifndef MYTCPSOCKET_H
#define MYTCPSOCKET_H

#include <QObject>
#include <QTcpSocket>
#include <QHostAddress>
#include "protocol.h"
#include "opedb.h"

#define REGIST_OK  "regist ok"
#define REGIST_FAILED "regist failed : name existed"

#define LOGIN_OK  "login success!"
#define LOGIN_FAILED "login failed : The user with this pwd not exist or relogin!"

class MyTcpSocket : public QTcpSocket
{
    Q_OBJECT
public:
    MyTcpSocket();
    QString getName();

signals:
    void offline(MyTcpSocket *mysocket);

public slots:
    void recvMsg();
    void clientOffline();

private:
    QString m_strName;
};

#endif // MYTCPSOCKET_H
