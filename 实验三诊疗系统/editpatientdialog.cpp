#include "editpatientdialog.h"
#include "ui_editpatientdialog.h"

#include <QDate>
#include <QMessageBox>

EditPatientDialog::EditPatientDialog(Mode mode, const PatientFields &initial, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
    , m_fields(initial)
    , ui(new Ui::EditPatientDialog)
{
    ui->setupUi(this);

    ui->comboSex->addItems({QStringLiteral("男"), QStringLiteral("女")});
    ui->dateDob->setDate(QDate(2000, 1, 1));
    ui->dateDob->setMaximumDate(QDate::currentDate());

    if (m_mode == Edit) {
        setWindowTitle(QStringLiteral("编辑患者信息"));
        ui->editId->setText(QString::number(m_fields.id));
        populate(m_fields);
    } else {
        setWindowTitle(QStringLiteral("新增患者信息"));
        ui->editId->setText(QStringLiteral("(自动分配)"));
        ui->editName->setFocus();
    }

    connect(ui->btnSave, &QPushButton::clicked, this, &EditPatientDialog::onSave);
    connect(ui->btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

EditPatientDialog::~EditPatientDialog()
{
    delete ui;
}

void EditPatientDialog::populate(const PatientFields &p)
{
    ui->editName->setText(p.name);
    ui->editIdCard->setText(p.idCard);
    ui->comboSex->setCurrentIndex(p.sex);
    ui->dateDob->setDate(QDate::fromString(p.dob, QStringLiteral("yyyy-MM-dd")));
    ui->spinHeight->setValue(p.height);
    ui->spinWeight->setValue(p.weight);
    ui->editMobile->setText(p.mobilePhone);
}

void EditPatientDialog::onSave()
{
    // 1) 必要字段检查（任务要求：新增记录应检查必要字段）
    const QString name = ui->editName->text().trimmed();
    const QString idCard = ui->editIdCard->text().trimmed();
    const QString mobile = ui->editMobile->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("姓名不能为空！"));
        ui->editName->setFocus();
        return;
    }
    if (idCard.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("身份证号不能为空！"));
        ui->editIdCard->setFocus();
        return;
    }
    if (mobile.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("手机号不能为空！"));
        ui->editMobile->setFocus();
        return;
    }

    // 2) 年龄由出生日期自动计算
    const QDate dob = ui->dateDob->date();
    const int age = dob.daysTo(QDate::currentDate()) / 365;

    m_fields.name = name;
    m_fields.idCard = idCard;
    m_fields.sex = ui->comboSex->currentIndex();
    m_fields.dob = dob.toString(QStringLiteral("yyyy-MM-dd"));
    m_fields.height = ui->spinHeight->value();
    m_fields.weight = ui->spinWeight->value();
    m_fields.mobilePhone = mobile;
    m_fields.age = age;

    accept();
}
