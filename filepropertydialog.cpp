#include "filepropertydialog.h"
#include <QDialogButtonBox>

FilePropertyDialog::FilePropertyDialog(const QString &filePath, QWidget *parent)
    : QDialog(parent)
    , m_isMultiple(false)
{
    setWindowTitle("Свойства");
    setMinimumWidth(400);

    setupUI();
    loadSingleFileInfo(filePath);
}

FilePropertyDialog::FilePropertyDialog(const QStringList &filePaths, QWidget *parent)
    : QDialog(parent)
    , m_isMultiple(true)
{
    setWindowTitle("Свойства - Несколько элементов");
    setMinimumWidth(400);

    setupUI();
    loadMultipleFilesInfo(filePaths);
}

void FilePropertyDialog::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);

    m_generalGroup = new QGroupBox("Общие");
    m_mainLayout->addWidget(m_generalGroup);

    m_detailsGroup = new QGroupBox("Детали");
    m_mainLayout->addWidget(m_detailsGroup);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    m_mainLayout->addWidget(buttonBox);
}

void FilePropertyDialog::loadSingleFileInfo(const QString &filePath)
{
    QFileInfo info(filePath);

    if (!info.exists()) {
        QLabel *errorLabel = new QLabel("Файл не существует");
        m_generalGroup->setLayout(new QVBoxLayout);
        m_generalGroup->layout()->addWidget(errorLabel);
        return;
    }

    QGridLayout *generalLayout = new QGridLayout;
    m_generalGroup->setLayout(generalLayout);

    int row = 0;

    QLabel *iconLabel = new QLabel;
    iconLabel->setPixmap(FileUtils::getFileIcon(filePath).pixmap(48, 48));
    generalLayout->addWidget(iconLabel, row, 0);

    QLabel *nameLabel = new QLabel(info.fileName());
    nameLabel->setStyleSheet("font-weight: bold; font-size: 11pt;");
    nameLabel->setWordWrap(true);
    generalLayout->addWidget(nameLabel, row, 1, 1, 2);
    row++;

    generalLayout->addWidget(new QLabel(""), row, 0, 1, 3);
    row++;

    generalLayout->addWidget(new QLabel("Тип:"), row, 0);
    QString typeStr = info.isDir() ? "Папка" : FileUtils::getFileTypeDescription(filePath);
    generalLayout->addWidget(new QLabel(typeStr), row, 1, 1, 2);
    row++;

    generalLayout->addWidget(new QLabel("Расположение:"), row, 0);
    QLabel *locationLabel = new QLabel(info.absolutePath());
    locationLabel->setWordWrap(true);
    generalLayout->addWidget(locationLabel, row, 1, 1, 2);
    row++;

    generalLayout->addWidget(new QLabel("Размер:"), row, 0);
    qint64 size = 0;
    int fileCount = 0;
    int dirCount = 0;

    if (info.isFile()) {
        size = info.size();
        generalLayout->addWidget(new QLabel(FileUtils::formatSize(size) +
                                           QString(" (%1 байт)").arg(size)), row, 1, 1, 2);
    } else {
        size = FileUtils::calculateTotalSize(filePath);
        FileUtils::countItems(filePath, fileCount, dirCount);

        QString sizeText = FileUtils::formatSize(size) +
                          QString(" (%1 байт)").arg(size);
        generalLayout->addWidget(new QLabel(sizeText), row, 1, 1, 2);
        row++;

        generalLayout->addWidget(new QLabel("Содержит:"), row, 0);
        QString containsText = QString("%1 файлов, %2 папок").arg(fileCount).arg(dirCount);
        generalLayout->addWidget(new QLabel(containsText), row, 1, 1, 2);
    }
    row++;

    QGridLayout *detailsLayout = new QGridLayout;
    m_detailsGroup->setLayout(detailsLayout);

    int detailRow = 0;

    detailsLayout->addWidget(new QLabel("Создан:"), detailRow, 0);
    detailsLayout->addWidget(new QLabel(FileUtils::formatDateTime(info.birthTime())),
                            detailRow, 1);
    detailRow++;

    detailsLayout->addWidget(new QLabel("Изменен:"), detailRow, 0);
    detailsLayout->addWidget(new QLabel(FileUtils::formatDateTime(info.lastModified())),
                            detailRow, 1);
    detailRow++;

    detailsLayout->addWidget(new QLabel("Открыт:"), detailRow, 0);
    detailsLayout->addWidget(new QLabel(FileUtils::formatDateTime(info.lastRead())),
                            detailRow, 1);
    detailRow++;

    detailsLayout->addWidget(new QLabel(""), detailRow, 0);
    detailRow++;

    detailsLayout->addWidget(new QLabel("Права доступа:"), detailRow, 0);
    detailsLayout->addWidget(new QLabel(createPermissionsString(info)), detailRow, 1);
    detailRow++;

    detailsLayout->addWidget(new QLabel("Атрибуты:"), detailRow, 0);
    QStringList attributes;
    if (info.isReadable()) attributes << "Чтение";
    if (info.isWritable()) attributes << "Запись";
    if (info.isExecutable()) attributes << "Выполнение";
    if (info.isHidden()) attributes << "Скрытый";
    if (info.isSymLink()) attributes << "Символическая ссылка";

    detailsLayout->addWidget(new QLabel(attributes.join(", ")), detailRow, 1);
    detailRow++;

    generalLayout->setColumnStretch(1, 1);
    detailsLayout->setColumnStretch(1, 1);
}

void FilePropertyDialog::loadMultipleFilesInfo(const QStringList &filePaths)
{
    QGridLayout *generalLayout = new QGridLayout;
    m_generalGroup->setLayout(generalLayout);

    int row = 0;

    generalLayout->addWidget(new QLabel("Выбрано элементов:"), row, 0);
    generalLayout->addWidget(new QLabel(QString::number(filePaths.size())), row, 1);
    row++;

    qint64 totalSize = 0;
    int totalFiles = 0;
    int totalDirs = 0;

    for (const QString &path : filePaths) {
        QFileInfo info(path);
        if (info.exists()) {
            if (info.isFile()) {
                totalSize += info.size();
                totalFiles++;
            } else if (info.isDir()) {
                totalSize += FileUtils::calculateTotalSize(path);
                int fc = 0, dc = 0;
                FileUtils::countItems(path, fc, dc);
                totalFiles += fc;
                totalDirs += dc;
            }
        }
    }

    generalLayout->addWidget(new QLabel("Общий размер:"), row, 0);
    generalLayout->addWidget(new QLabel(FileUtils::formatSize(totalSize) +
                                       QString(" (%1 байт)").arg(totalSize)), row, 1);
    row++;

    generalLayout->addWidget(new QLabel("Содержимое:"), row, 0);
    QString contentsText = QString("%1 файлов, %2 папок")
                            .arg(totalFiles)
                            .arg(totalDirs);
    generalLayout->addWidget(new QLabel(contentsText), row, 1);
    row++;

    generalLayout->setColumnStretch(1, 1);

    m_detailsGroup->setVisible(false);
}

QString FilePropertyDialog::createPermissionsString(const QFileInfo &info)
{
    QString perms;

    perms += info.permission(QFile::ReadOwner) ? "r" : "-";
    perms += info.permission(QFile::WriteOwner) ? "w" : "-";
    perms += info.permission(QFile::ExeOwner) ? "x" : "-";

    perms += " ";

    perms += info.permission(QFile::ReadGroup) ? "r" : "-";
    perms += info.permission(QFile::WriteGroup) ? "w" : "-";
    perms += info.permission(QFile::ExeGroup) ? "x" : "-";

    perms += " ";

    perms += info.permission(QFile::ReadOther) ? "r" : "-";
    perms += info.permission(QFile::WriteOther) ? "w" : "-";
    perms += info.permission(QFile::ExeOther) ? "x" : "-";

    return perms;
}
