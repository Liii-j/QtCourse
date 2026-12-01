#include "databasemanager.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DatabaseManager &DatabaseManager::instance()
{
    // Meyers 单例：线程安全、首次调用时构造
    static DatabaseManager inst;
    return inst;
}

bool DatabaseManager::open(QString *error)
{
    if (m_db.isOpen())
        return true;

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    // 数据库文件放在可执行文件目录下，便于查看/随程序演示
    const QString dbPath = QCoreApplication::applicationDirPath() + QStringLiteral("/hospital.db");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }

    createTables();
    seedDefaultUser();
    return true;
}

bool DatabaseManager::isOpen() const
{
    return m_db.isOpen();
}

void DatabaseManager::createTables()
{
    QSqlQuery q(m_db);
    q.exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    // 用户表（登录用）
    q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS user ("
        "  id        INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  fullname  TEXT NOT NULL,"
        "  username  TEXT NOT NULL UNIQUE,"
        "  password  TEXT NOT NULL)"));

    // 患者表（字段大小按实际情况调整；sex: 0=男 1=女）
    q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS patient ("
        "  id                INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  id_card           TEXT NOT NULL UNIQUE,"
        "  name              TEXT NOT NULL,"
        "  sex               INTEGER NOT NULL DEFAULT 0,"
        "  dob               TEXT NOT NULL,"
        "  height            REAL NOT NULL DEFAULT 0,"
        "  weight            REAL NOT NULL DEFAULT 0,"
        "  mobilephone       TEXT NOT NULL,"
        "  age               INTEGER NOT NULL DEFAULT 0,"
        "  createdtimestamp  TEXT NOT NULL)"));

    // 操作记录表（选做项）
    q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS history ("
        "  id         INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  user_id    INTEGER NOT NULL,"
        "  event      TEXT NOT NULL,"
        "  timestamp  TEXT NOT NULL)"));

    // 科室表、医生表（选做项：预留表结构）
    q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS department ("
        "  id    INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name  TEXT NOT NULL UNIQUE)"));

    q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS doctor ("
        "  id              INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  employeeno      TEXT NOT NULL UNIQUE,"
        "  name            TEXT NOT NULL,"
        "  department_id   INTEGER NOT NULL,"
        "  FOREIGN KEY (department_id) REFERENCES department(id))"));
}

void DatabaseManager::seedDefaultUser()
{
    QSqlQuery q(m_db);
    q.exec(QStringLiteral("SELECT COUNT(*) FROM user"));
    if (q.next() && q.value(0).toInt() > 0)
        return;

    q.prepare(QStringLiteral(
        "INSERT INTO user (fullname, username, password) VALUES (:f, :u, :p)"));
    q.bindValue(":f", QStringLiteral("管理员"));
    q.bindValue(":u", QStringLiteral("admin"));
    q.bindValue(":p", QStringLiteral("123456"));
    q.exec();
}

bool DatabaseManager::verifyUser(const QString &username, const QString &password,
                                 int *userId, QString *fullName)
{
    QSqlQuery q(m_db);
    // 预处理语句 + 绑定参数，防止 SQL 注入
    q.prepare(QStringLiteral(
        "SELECT id, fullname FROM user WHERE username = :u AND password = :p"));
    q.bindValue(":u", username);
    q.bindValue(":p", password);
    if (!q.exec())
        return false;

    if (!q.next())
        return false;                 // 没有匹配的行：用户名或密码错误

    if (userId)
        *userId = q.value(0).toInt();
    if (fullName)
        *fullName = q.value(1).toString();
    return true;
}

void DatabaseManager::logHistory(int userId, const QString &event)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO history (user_id, event, timestamp) VALUES (:u, :e, :t)"));
    q.bindValue(":u", userId);
    q.bindValue(":e", event);
    q.bindValue(":t", QDateTime::currentDateTime().toString(Qt::ISODate));
    q.exec();
}

bool DatabaseManager::addPatient(const PatientFields &p, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO patient (id_card, name, sex, dob, height, weight,"
        "                     mobilephone, age, createdtimestamp)"
        "VALUES (:c, :n, :s, :d, :h, :w, :m, :a, :t)"));
    q.bindValue(":c", p.idCard);
    q.bindValue(":n", p.name);
    q.bindValue(":s", p.sex);
    q.bindValue(":d", p.dob);
    q.bindValue(":h", p.height);
    q.bindValue(":w", p.weight);
    q.bindValue(":m", p.mobilePhone);
    q.bindValue(":a", p.age);
    q.bindValue(":t", QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::updatePatient(const PatientFields &p, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE patient SET id_card = :c, name = :n, sex = :s, dob = :d,"
        "  height = :h, weight = :w, mobilephone = :m, age = :a"
        " WHERE id = :id"));
    q.bindValue(":c", p.idCard);
    q.bindValue(":n", p.name);
    q.bindValue(":s", p.sex);
    q.bindValue(":d", p.dob);
    q.bindValue(":h", p.height);
    q.bindValue(":w", p.weight);
    q.bindValue(":m", p.mobilePhone);
    q.bindValue(":a", p.age);
    q.bindValue(":id", p.id);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::deletePatient(int id, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM patient WHERE id = :id"));
    q.bindValue(":id", id);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::idCardExists(const QString &idCard, int excludeId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM patient WHERE id_card = :c AND id <> :e"));
    q.bindValue(":c", idCard);
    q.bindValue(":e", excludeId);
    if (!q.exec() || !q.next())
        return false;
    return q.value(0).toInt() > 0;
}
