#include "tcpclient.h"
#include <QMessageBox>
#include <QDebug>
//#include "opewidget.h"
//#include "online.h"
//#include "friend.h"

#include <QApplication>

int main(int argc, char *argv[])
{

    QApplication a(argc, argv);

//    TcpClient w;
//    w.show();

    TcpClient::getInstance().show();

    // 注意TcpClient和QWidget同名
//    OpeWidget w;
//    w.show();


    return a.exec();
}
