#ifndef CONFLICTDIALOG_H
#define CONFLICTDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QFileInfo>
#include "fileutils.h"
#include "fileoperations.h"

class ConflictDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConflictDialog(const QString &sourcePath, const QString &destPath, QWidget *parent = nullptr);

    ConflictResolution resolution() const { return m_resolution; }
    bool applyToAll() const { return m_applyToAll; }

private slots:
    void onSkip();
    void onOverwrite();
    void onRename();

private:
    ConflictResolution m_resolution;
    bool m_applyToAll;
    QCheckBox *m_applyToAllCheckBox;
};

#endif // CONFLICTDIALOG_H
