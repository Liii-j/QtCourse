#ifndef EDITPATIENTDIALOG_H
#define EDITPATIENTDIALOG_H

#include <QDialog>

#include "databasemanager.h"
#include "patienttablemodel.h"

namespace Ui { class EditPatientDialog; }

/*
 * 患者信息编辑对话框（参考任务书给出的界面样式）。
 * mode = Add    -> 新增记录，ID 置空
 * mode = Edit   -> 修改记录，ID 只读
 */
class EditPatientDialog : public QDialog
{
    Q_OBJECT
public:
    enum Mode { Add, Edit };

    EditPatientDialog(Mode mode, const PatientFields &initial = PatientFields(),
                      QWidget *parent = nullptr);
    ~EditPatientDialog() override;

    // 保存/取消后由主窗口读取
    PatientFields fields() const { return m_fields; }

private slots:
    void onSave();

private:
    void populate(const PatientFields &p);

    Mode m_mode;
    PatientFields m_fields;
    Ui::EditPatientDialog *ui = nullptr;
};

#endif // EDITPATIENTDIALOG_H
