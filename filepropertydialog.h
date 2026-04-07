#ifndef FILEPROPERTYDIALOG_H
#define FILEPROPERTYDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFileInfo>
#include <QDateTime>
#include "fileutils.h"

class FilePropertyDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FilePropertyDialog(const QString &filePath, QWidget *parent = nullptr);
    explicit FilePropertyDialog(const QStringList &filePaths, QWidget *parent = nullptr);

private:
    void setupUI();
    void loadSingleFileInfo(const QString &filePath);
    void loadMultipleFilesInfo(const QStringList &filePaths);

    QString createPermissionsString(const QFileInfo &info);

    QVBoxLayout *m_mainLayout;
    QGroupBox *m_generalGroup;
    QGroupBox *m_detailsGroup;

    bool m_isMultiple;
};

#endif // FILEPROPERTYDIALOG_H
