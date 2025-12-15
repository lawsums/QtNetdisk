#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QWidget>
#include <QFile>
#include <QTcpSocket> // 敲错一个Socket和Server被人唠一辈子

QT_BEGIN_NAMESPACE
namespace Ui { class TcpServer; }
QT_END_NAMESPACE

class TcpServer : public QWidget
{

    Q_OBJECT

public:
    TcpServer(QWidget *parent = nullptr);
    void loadConfig();
    ~TcpServer();

private:
    Ui::TcpServer *ui;
    QString m_strIP;
    quint16 m_usPort;

    // 连接服务器，和服务器数据交互
    QTcpSocket m_tcpSocket;
};
#endif // TCPSERVER_H
