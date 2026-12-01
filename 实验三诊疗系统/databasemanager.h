#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>

class QSqlError;

// 患者信息（与数据表 Patient 对应）
struct PatientFields
{
    int      id = 0;           // 主键，新增时忽略
    QString  idCard;           // 身份证号
    QString  name;             // 姓名
    int      sex = 0;          // 0=男 1=女
    QString  dob;              // 出生日期 yyyy-MM-dd
    int      height = 0;       // 身高 cm
    int      weight = 0;       // 体重 kg
    QString  mobilePhone;      // 手机号
    int      age = 0;          // 年龄（由出生日期自动计算）
};

/*
 * 数据库管理器 —— 单例（MVC 中的 Model 层）
 * 负责数据库的连接、建表、初始化以及所有 SQL 操作。
 * 所有 SQL 都集中在这里，界面层不出现 SQL 语句。
 */
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    // 连接数据库并初始化表结构；失败时返回 false 并通过 error 给出原因
    bool open(QString *error = nullptr);
    bool isOpen() const;
    QSqlDatabase database() const { return m_db; }

    // ---------- 登录 ----------
    // 校验用户名/密码；成功返回 true，并带回用户 id 与姓名
    bool verifyUser(const QString &username, const QString &password,
                    int *userId = nullptr, QString *fullName = nullptr);

    // ---------- 操作记录（选做项）----------
    void logHistory(int userId, const QString &event);

    // ---------- 患者信息 ----------
    bool addPatient(const PatientFields &p, QString *error = nullptr);
    bool updatePatient(const PatientFields &p, QString *error = nullptr);
    bool deletePatient(int id, QString *error = nullptr);
    bool idCardExists(const QString &idCard, int excludeId = -1);

private:
    DatabaseManager() = default;
    ~DatabaseManager() = default;

    void createTables();
    void seedDefaultUser();          // 首次运行时写入默认账号 admin / 123456

    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
