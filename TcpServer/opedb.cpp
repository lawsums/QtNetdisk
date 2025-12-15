#include "opedb.h"
#include <QMessageBox>
#include <QDebug>

OpeDB::OpeDB(QObject *parent) : QObject(parent)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");

}

OpeDB &OpeDB::getInstance()
{
    // 依然单例
    static OpeDB instance;
    return instance;
}

void OpeDB::init()
{
    m_db.setHostName("localhost");
    m_db.setDatabaseName("G:\\Code\\Qt\\TcpServer\\cloud.db");
    if (m_db.open()) {
        // 如果成功
        QSqlQuery query;
        query.exec("select * from usrInfo");
        while (query.next()) {
            QString data = QString("%1,%2,%3").arg(query.value(0).toString()).arg(query.value(1).toString()).arg(query.value(2).toString());
            qDebug() << data;
        }

    } else {
        // 如果失败
        QMessageBox::critical(NULL, "打开数据库", "打开数据库失败");

    }
}

OpeDB::~OpeDB()
{
    m_db.close();
}

bool OpeDB::handleRegist(const char *name, const char *pwd) {

//    char caQuery[128] = {'\0'};
//    if (NULL == name || NULL == pwd) {
//        qDebug() << "name | pwd is NULL";
//        return false;
//    }
//    QString data = QString("insert into userInfo(name, pwd) values(\'%1\', \'%2\')").arg(name).arg(pwd);
//    qDebug() << data;
//    QSqlQuery query;
    // user中多了一个e导致错误！！！！！我真是无语了

    if (NULL == name || NULL == pwd)
    {
        qDebug() << "name | pwd is NULL";
        return false;
    }
    QString data = QString("insert into usrInfo(name, pwd) values(\'%1\',\'%2\')").arg(name).arg(pwd);
    qDebug() << data;
    QSqlQuery query;

    // 返回操作是否成功

    bool ans = query.exec(data);
    qDebug() << (ans ? "success" : "failed");
    return ans;
}

bool OpeDB::handleLogin(const char *name, const char *pwd)
{
    if (NULL == name || NULL == pwd)
    {
        qDebug() << "name | pwd is NULL";
        return false;
    }

    /* 需要保证用户名和密码匹配而且没有登陆 */
    QString data = QString("select * from usrInfo where name = \'%1\' and pwd = \'%2\' and online = 0").arg(name).arg(pwd);
    qDebug() << data;
    QSqlQuery query;
    // 通过query获取数据
    query.exec(data);
    if (query.next()) {
        // 'update'敲成了'updata'无语
        data = QString("update usrInfo set online=1 where name = \'%1\' and pwd = \'%2\'").arg(name).arg(pwd);
        qDebug() << data;
        QSqlQuery query;
        query.exec(data);

        return true;
    }
    return false;
}

void OpeDB::handleOffline(const char *name)
{
    if (NULL == name)
    {
        qDebug() << "name is NULL";
        return;
    }

    /* 需要保证用户名和密码匹配而且没有登陆 */
    QString data = QString("update usrInfo set online=0 where name = \'%1\'").arg(name);
    qDebug() << data;
    QSqlQuery query;
    query.exec(data);
}

QStringList OpeDB::handleAllOnline()
{
    QString data = QString("select name from usrInfo where online = 1");

    QSqlQuery query;
    query.exec(data);

    QStringList result;
    result.clear();

    while (query.next()) {
        result.append(query.value(0).toString());
    }

    return result;
}

int OpeDB::handleSearchUsr(const char *name)
{
    if (NULL == name) {
        return -1; // 表示不存在
    }
    QString data = QString("select online from usrInfo where name = \'%1\'").arg(name);
    QSqlQuery query;
    query.exec(data);

    if (query.next()) { // 表示这个人存在
        int ret = query.value(0).toInt();
        return ret;
    } else {
        return -1;
    }
}

int OpeDB::handleAddFriend(const char *perUsrName, const char *loginName)
{
    // 如果任何用户姓名不存在
    if (NULL == perUsrName || NULL == loginName) {
        qDebug() << "handleAddFriend: 用户名不能为空";
        return -1;
    }

    // 如果自己加自己
    if (strcmp(perUsrName, loginName) == 0) {
//    if (perUsrName == loginName) {
        qDebug() << "handleAddFriend: 禁止添加自己为好友";
        return 0;
    }

    // 如果已经是好友
    QString data = QString("select 1 from friend f left join usrInfo u1 on f.id = u1.id left join usrInfo u2 on f.friendId = u2.id "
                           "where (u1.name = \'%1\' and u2.name = \'%2\') or (u2.name = \'%1\' and u1.name = \'%2\')").arg(perUsrName).arg(loginName);
    // 打印一下语句
    qDebug() << data;
    QSqlQuery query;
    query.exec(data);
    if (query.next()) { // 如果有数据，说明他们已经是好友了
        qDebug() << "handleAddFriend: 已为好友，无需重复添加";
        return 0;
    }

    // 检测对方用户和自己是否在线
    data = QString("select online from usrInfo where name = \'%1\'").arg(perUsrName);
    query.exec(data);

    int ret = 1;
    if (query.next()) {
        ret &= query.value(0).toInt();
    } else { // 3说明没有记录，也就是数据库中根本没有这个人
        qDebug() << "handleAddFriend: 用户不存在：" << perUsrName;
        return 3;
    }

    data = QString("select online from usrInfo where name = \'%1\'").arg(loginName);
    query.exec(data);
    if (query.next()) {
        ret &= query.value(0).toInt();
    } else {
        qDebug() << "handleAddFriend: 用户不存在：" << perUsrName;
        return 3;
    }

    // 2 说明有人不在线， 1 说明都在线
    if (ret == 1) {
        qDebug() << "handleAddFriend: 双方均在线，返回1";
        return 1;
    } else {
        qDebug() << "handleAddFriend: 至少一方离线，返回2";
        return 2; // 有人不在线
    }
}

bool OpeDB::handleAgreeAddFriend(const char *perUsrName, const char *loginName)
{
    // 获取双方的 id（usrInfo 表的主键，假设主键字段名为 id）
    // 获取对方（perUsrName）的 id
    QString getPerIdSql = QString("select id from usrInfo where name = '%1'").arg(perUsrName);
    QSqlQuery query;
    int perId = -1;
    if (query.exec(getPerIdSql) && query.next()) {
        perId = query.value(0).toInt();
    } else {
        qDebug() << "handleAgreeAddFriend: 对方用户不存在 -" << perUsrName;
        return false;
    }

    // 获取当前登录用户（loginName）的 id
    QString getLoginIdSql = QString("select id from usrInfo where name = '%1'").arg(loginName);
    int loginId = -1;
    if (query.exec(getLoginIdSql) && query.next()) {
        loginId = query.value(0).toInt();
    } else {
        qDebug() << "handleAgreeAddFriend: 登录用户不存在 -" << loginName;
        return false;
    }

    // 插入好友关系（双向关联，确保 A 是 B 的好友，B 也是 A 的好友）
    QString insertFriendSql = QString("insert into friend(id, friendId) values(%1, %2), (%3, %4)")
                               .arg(loginId).arg(perId).arg(perId).arg(loginId);
    qDebug() << "添加好友 SQL:" << insertFriendSql;
    bool success = query.exec(insertFriendSql);
    return success;
}

QStringList OpeDB::handleFlushFriend(const char *name)
{
    qDebug() << "handleFlushFriend start!";
//    qDebug() << name;

    QStringList strFriendList;
    strFriendList.clear();
    if (NULL == name) {
        return strFriendList;
    }

//    QString data = QString("select id from usrInfo where online = 1 and "
//                           "id = (select id  from friend where friendId = "
//                           "(select id from usrInfo where name = '%1'))").arg(name);



    QString data = QString("select name from usrInfo where online = 1 and id in ("
                               "SELECT friendId AS target_id "
                               "FROM friend "
                               "WHERE id = (SELECT id FROM usrInfo WHERE name = \'%1\') "
                               "UNION "
                               "SELECT id AS target_id "
                               "FROM friend "
                               "WHERE friendId = (SELECT id FROM usrInfo WHERE name = \'%1\')"
                           ") ").arg(name);
//    qDebug() << data;

    QSqlQuery query;
    query.exec(data);
    while (query.next()) {
        qDebug() << query.value(0).toString();
        strFriendList.append(query.value(0).toString());
    }

    return strFriendList;
}

bool OpeDB::handleDeleteFriend(const char *friendName, const char *name)
{
    if (NULL == friendName || NULL == name) {
        return false;
    }

    QString data = QString("WITH id_pair AS ( SELECT (SELECT id FROM usrInfo WHERE name = \'%1\') AS id1, (SELECT id FROM usrInfo WHERE name = \'%2\') AS id2) DELETE FROM friend WHERE EXISTS ( SELECT 1 FROM id_pair WHERE (friend.id = id_pair.id1 AND friend.friendId = id_pair.id2) OR (friend.id = id_pair.id2 AND friend.friendId = id_pair.id1))").arg(name).arg(friendName);
    qDebug() << data;

    QSqlQuery query;
    query.exec(data);
    return true;

}
