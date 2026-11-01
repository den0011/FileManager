#include "conflictdialog.h"

ConflictDialog::ConflictDialog(const QString &sourcePath, const QString &destPath, QWidget *parent)
    : QDialog(parent)
    , m_resolution(ConflictResolution::Skip)
    , m_applyToAll(false)
{
    setWindowTitle("Конфликт файлов");
    setMinimumWidth(450);
    setModal(true);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    // Заголовок
    QLabel *headerLabel = new QLabel("Файл уже существует в папке назначения:");
    headerLabel->setStyleSheet("font-weight: bold; font-size: 10pt;");
    mainLayout->addWidget(headerLabel);

    // Информация о файлах
    QFileInfo sourceInfo(sourcePath);
    QFileInfo destInfo(destPath);

    // Исходный файл
    QLabel *sourceHeaderLabel = new QLabel("Исходный файл:");
    sourceHeaderLabel->setStyleSheet("font-weight: bold; margin-top: 5px;");
    mainLayout->addWidget(sourceHeaderLabel);

    QString sourceText = QString("  %1\n  Размер: %2\n  Изменен: %3")
        .arg(sourceInfo.fileName())
        .arg(FileUtils::formatSize(sourceInfo.size()))
        .arg(FileUtils::formatDateTime(sourceInfo.lastModified()));
    QLabel *sourceLabel = new QLabel(sourceText);
    sourceLabel->setStyleSheet("padding: 5px; background-color: #f0f8ff; border-radius: 3px;");
    mainLayout->addWidget(sourceLabel);

    // Существующий файл
    QLabel *destHeaderLabel = new QLabel("Существующий файл:");
    destHeaderLabel->setStyleSheet("font-weight: bold; margin-top: 5px;");
    mainLayout->addWidget(destHeaderLabel);

    QString destText = QString("  %1\n  Размер: %2\n  Изменен: %3")
        .arg(destInfo.fileName())
        .arg(FileUtils::formatSize(destInfo.size()))
        .arg(FileUtils::formatDateTime(destInfo.lastModified()));
    QLabel *destLabel = new QLabel(destText);
    destLabel->setStyleSheet("padding: 5px; background-color: #fff8f0; border-radius: 3px;");
    mainLayout->addWidget(destLabel);

    mainLayout->addSpacing(10);

    // Чекбокс "Применить ко всем"
    m_applyToAllCheckBox = new QCheckBox("Применить ко всем конфликтам");
    mainLayout->addWidget(m_applyToAllCheckBox);

    mainLayout->addSpacing(5);

    // Кнопки
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    QPushButton *skipButton = new QPushButton("Пропустить");
    skipButton->setMinimumWidth(100);
    connect(skipButton, &QPushButton::clicked, this, &ConflictDialog::onSkip);
    buttonLayout->addWidget(skipButton);

    QPushButton *renameButton = new QPushButton("Переименовать");
    renameButton->setMinimumWidth(100);
    connect(renameButton, &QPushButton::clicked, this, &ConflictDialog::onRename);
    buttonLayout->addWidget(renameButton);

    QPushButton *overwriteButton = new QPushButton("Заменить");
    overwriteButton->setMinimumWidth(100);
    overwriteButton->setStyleSheet("QPushButton { color: #c00; }");
    connect(overwriteButton, &QPushButton::clicked, this, &ConflictDialog::onOverwrite);
    buttonLayout->addWidget(overwriteButton);

    QPushButton *cancelButton = new QPushButton("Отмена");
    cancelButton->setMinimumWidth(100);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    buttonLayout->addWidget(cancelButton);

    mainLayout->addLayout(buttonLayout);
}

void ConflictDialog::onSkip()
{
    m_resolution = ConflictResolution::Skip;
    m_applyToAll = m_applyToAllCheckBox->isChecked();
    accept();
}

void ConflictDialog::onOverwrite()
{
    m_resolution = ConflictResolution::Overwrite;
    m_applyToAll = m_applyToAllCheckBox->isChecked();
    accept();
}

void ConflictDialog::onRename()
{
    m_resolution = ConflictResolution::Rename;
    m_applyToAll = m_applyToAllCheckBox->isChecked();
    accept();
}
