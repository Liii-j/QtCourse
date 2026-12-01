#ifndef APPINFO_H
#define APPINFO_H

#include <QString>

// 开发者信息（实验要求：界面某个位置需要显示学号和姓名）
// TODO: 请把下面两项改成你自己的学号和姓名
namespace AppInfo {
inline const QString STUDENT_ID   = QStringLiteral("2024414290315");   // TODO 学号
inline const QString STUDENT_NAME = QStringLiteral("李嘉俊");          // TODO 姓名

inline QString idNameText()
{
    return QStringLiteral("开发者：%1  %2").arg(STUDENT_ID, STUDENT_NAME);
}
}

#endif // APPINFO_H
