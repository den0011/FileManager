#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "fileutils.h"
#include <QDir>
#include <QDebug>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_clipboardIsCut(false)
{
    ui->setupUi(this);
    QTimer::singleShot(0, this, &MainWindow::initializeUI);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::initializeUI()
{
    setupUI();
    setupIcons();
    setupConnections();
    loadDrives();
}

void MainWindow::setupUI()
{
    // Создание моделей
    m_leftModel = new QFileSystemModel(this);
    m_leftModel->setRootPath("");
    m_leftModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs);
    m_leftModel->setReadOnly(false);

    m_rightModel = new QFileSystemModel(this);
    m_rightModel->setRootPath("");
    m_rightModel->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs);
    m_rightModel->setReadOnly(false);

    // Установка моделей
    ui->leftTreeView->setModel(m_leftModel);
    ui->rightTreeView->setModel(m_rightModel);

    QCoreApplication::processEvents();

    // Настройка левого дерева
    if (ui->leftTreeView->header()) {
        QHeaderView *header = ui->leftTreeView->header();
        header->setStretchLastSection(false);
        if (header->count() > 0) {
            header->setSectionResizeMode(0, QHeaderView::Stretch);
            if (header->count() > 1) header->resizeSection(1, 100);
            if (header->count() > 2) header->resizeSection(2, 120);
            if (header->count() > 3) header->resizeSection(3, 150);
        }
    }

    // Настройка правого дерева
    if (ui->rightTreeView->header()) {
        QHeaderView *header = ui->rightTreeView->header();
        header->setStretchLastSection(false);
        if (header->count() > 0) {
            header->setSectionResizeMode(0, QHeaderView::Stretch);
            if (header->count() > 1) header->resizeSection(1, 100);
            if (header->count() > 2) header->resizeSection(2, 120);
            if (header->count() > 3) header->resizeSection(3, 150);
        }
    }

    // Сортировка
    ui->leftTreeView->setSortingEnabled(true);
    ui->leftTreeView->sortByColumn(0, Qt::AscendingOrder);
    ui->rightTreeView->setSortingEnabled(true);
    ui->rightTreeView->sortByColumn(0, Qt::AscendingOrder);

    // Кнопки навигации - начальное состояние
    updateNavigationButtons();

    statusBar()->showMessage("Готов");
}

void MainWindow::setupIcons()
{
    // Иконки кнопок тулбара
    ui->btnCopyToOther->setIcon(QIcon(":/icons/copy.png"));
    ui->btnMoveToOther->setIcon(QIcon(":/icons/cut.png"));
    ui->btnDelete->setIcon(QIcon(":/icons/delete.png"));
    ui->btnNewFolder->setIcon(QIcon(":/icons/folder.png"));

    // Иконки навигации
    ui->btnLeftBack->setText("<");
    ui->btnLeftForward->setText(">");
    ui->btnLeftUp->setText("..");
    ui->btnRightBack->setText("<");
    ui->btnRightForward->setText(">");
    ui->btnRightUp->setText("..");

    // Иконки меню
    ui->actionCopy->setIcon(QIcon(":/icons/copy.png"));
    ui->actionCut->setIcon(QIcon(":/icons/cut.png"));
    ui->actionPaste->setIcon(QIcon(":/icons/paste.png"));
    ui->actionDelete->setIcon(QIcon(":/icons/delete.png"));
    ui->actionRefresh->setIcon(QIcon(":/icons/refresh.png"));
    ui->actionNewFolder->setIcon(QIcon(":/icons/folder.png"));

    // Иконка приложения
    setWindowIcon(QIcon(":/icons/filemanager.png"));
}

void MainWindow::setupConnections()
{
    // Комбо-боксы дисков
    connect(ui->leftDriveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onLeftDriveChanged);
    connect(ui->rightDriveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onRightDriveChanged);

    // Изменение выбора
    connect(ui->leftTreeView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onLeftSelectionChanged);
    connect(ui->rightTreeView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onRightSelectionChanged);

    // Сигналы левого дерева
    connect(ui->leftTreeView, &FileTreeView::filesDropped, this, &MainWindow::onFilesDropped);
    connect(ui->leftTreeView, &FileTreeView::copyRequested, this, &MainWindow::onCopyRequested);
    connect(ui->leftTreeView, &FileTreeView::cutRequested, this, &MainWindow::onCutRequested);
    connect(ui->leftTreeView, &FileTreeView::pasteRequested, this, &MainWindow::onPasteRequested);
    connect(ui->leftTreeView, &FileTreeView::deleteRequested, this, &MainWindow::onDeleteRequested);
    connect(ui->leftTreeView, &FileTreeView::renameRequested, this, &MainWindow::onRenameRequested);
    connect(ui->leftTreeView, &FileTreeView::newFolderRequested, this, &MainWindow::onNewFolderRequested);
    connect(ui->leftTreeView, &FileTreeView::propertiesRequested, this, &MainWindow::onPropertiesRequested);
    connect(ui->leftTreeView, &FileTreeView::openRequested, this, &MainWindow::onOpenRequested);
    connect(ui->leftTreeView, &FileTreeView::navigateToDirectory, this, &MainWindow::onNavigateToDirectory);
    connect(ui->leftTreeView, &FileTreeView::goUpRequested, this, &MainWindow::onGoUp);
    connect(ui->leftTreeView, &FileTreeView::copyToRequested, this, &MainWindow::onCopyToOtherPanel);
    connect(ui->leftTreeView, &FileTreeView::moveToRequested, this, &MainWindow::onMoveToOtherPanel);

    // Сигналы правого дерева
    connect(ui->rightTreeView, &FileTreeView::filesDropped, this, &MainWindow::onFilesDropped);
    connect(ui->rightTreeView, &FileTreeView::copyRequested, this, &MainWindow::onCopyRequested);
    connect(ui->rightTreeView, &FileTreeView::cutRequested, this, &MainWindow::onCutRequested);
    connect(ui->rightTreeView, &FileTreeView::pasteRequested, this, &MainWindow::onPasteRequested);
    connect(ui->rightTreeView, &FileTreeView::deleteRequested, this, &MainWindow::onDeleteRequested);
    connect(ui->rightTreeView, &FileTreeView::renameRequested, this, &MainWindow::onRenameRequested);
    connect(ui->rightTreeView, &FileTreeView::newFolderRequested, this, &MainWindow::onNewFolderRequested);
    connect(ui->rightTreeView, &FileTreeView::propertiesRequested, this, &MainWindow::onPropertiesRequested);
    connect(ui->rightTreeView, &FileTreeView::openRequested, this, &MainWindow::onOpenRequested);
    connect(ui->rightTreeView, &FileTreeView::navigateToDirectory, this, &MainWindow::onNavigateToDirectory);
    connect(ui->rightTreeView, &FileTreeView::goUpRequested, this, &MainWindow::onGoUp);
    connect(ui->rightTreeView, &FileTreeView::copyToRequested, this, &MainWindow::onCopyToOtherPanel);
    connect(ui->rightTreeView, &FileTreeView::moveToRequested, this, &MainWindow::onMoveToOtherPanel);

    // Действия меню
    connect(ui->actionRefresh, &QAction::triggered, this, &MainWindow::onRefresh);
    connect(ui->actionToggleHidden, &QAction::triggered, this, &MainWindow::onToggleHiddenFiles);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::onAbout);
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);
    connect(ui->actionNewFolder, &QAction::triggered, this, &MainWindow::onNewFolderRequested);
    connect(ui->actionDelete, &QAction::triggered, this, &MainWindow::onDeleteRequested);
    connect(ui->actionRename, &QAction::triggered, this, &MainWindow::onRenameRequested);
    connect(ui->actionProperties, &QAction::triggered, this, &MainWindow::onPropertiesRequested);
    connect(ui->actionCopy, &QAction::triggered, this, &MainWindow::onCopyRequested);
    connect(ui->actionCut, &QAction::triggered, this, &MainWindow::onCutRequested);
    connect(ui->actionPaste, &QAction::triggered, this, &MainWindow::onPasteRequested);
    connect(ui->actionSelectAll, &QAction::triggered, this, &MainWindow::onSelectAll);
    connect(ui->actionInvertSelection, &QAction::triggered, this, &MainWindow::onInvertSelection);

    // Навигация (меню)
    connect(ui->actionGoUp, &QAction::triggered, this, &MainWindow::onGoUp);
    connect(ui->actionGoBack, &QAction::triggered, this, &MainWindow::onGoBack);
    connect(ui->actionGoForward, &QAction::triggered, this, &MainWindow::onGoForward);

    // Кнопки панели инструментов
    connect(ui->btnCopyToOther, &QPushButton::clicked, this, &MainWindow::onCopyToOtherPanel);
    connect(ui->btnMoveToOther, &QPushButton::clicked, this, &MainWindow::onMoveToOtherPanel);
    connect(ui->btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteRequested);
    connect(ui->btnNewFolder, &QPushButton::clicked, this, &MainWindow::onNewFolderRequested);
    connect(ui->btnSwapPanels, &QPushButton::clicked, this, &MainWindow::onSwapPanels);
    connect(ui->btnSyncPanels, &QPushButton::clicked, this, &MainWindow::onSyncPanels);

    // Кнопки навигации - левая панель
    connect(ui->btnLeftBack, &QPushButton::clicked, [this]() {
        ui->leftTreeView->setFocus();
        onGoBack();
    });
    connect(ui->btnLeftForward, &QPushButton::clicked, [this]() {
        ui->leftTreeView->setFocus();
        onGoForward();
    });
    connect(ui->btnLeftUp, &QPushButton::clicked, [this]() {
        ui->leftTreeView->setFocus();
        onGoUp();
    });

    // Кнопки навигации - правая панель
    connect(ui->btnRightBack, &QPushButton::clicked, [this]() {
        ui->rightTreeView->setFocus();
        onGoBack();
    });
    connect(ui->btnRightForward, &QPushButton::clicked, [this]() {
        ui->rightTreeView->setFocus();
        onGoForward();
    });
    connect(ui->btnRightUp, &QPushButton::clicked, [this]() {
        ui->rightTreeView->setFocus();
        onGoUp();
    });

    // Адресные строки
    connect(ui->leftPathEdit, &QLineEdit::returnPressed,
            this, &MainWindow::onLeftPathEditReturnPressed);
    connect(ui->rightPathEdit, &QLineEdit::returnPressed,
            this, &MainWindow::onRightPathEditReturnPressed);
}

void MainWindow::loadDrives()
{
    QFileInfoList drives = QDir::drives();

    for (const QFileInfo &drive : drives) {
        QString path = drive.absoluteFilePath();
        QStorageInfo storage(path);
        QString displayName = storage.displayName();
        if (displayName.isEmpty()) {
            displayName = path;
        } else {
            displayName = QString("%1 (%2)").arg(displayName, path);
        }

        ui->leftDriveCombo->addItem(displayName, path);
        ui->rightDriveCombo->addItem(displayName, path);
    }

    if (!drives.isEmpty()) {
        ui->leftDriveCombo->setCurrentIndex(0);
        ui->rightDriveCombo->setCurrentIndex(drives.size() > 1 ? 1 : 0);

        QTimer::singleShot(100, this, [this]() {
            onLeftDriveChanged(ui->leftDriveCombo->currentIndex());
            onRightDriveChanged(ui->rightDriveCombo->currentIndex());
        });
    }
}

// ============================================================================
// Выбор дисков
// ============================================================================

void MainWindow::onLeftDriveChanged(int index)
{
    QString path = ui->leftDriveCombo->itemData(index).toString();
    if (path.isEmpty()) return;

    navigatePanel(ui->leftTreeView, m_leftModel, path, false);
    m_leftBackHistory.clear();
    m_leftForwardHistory.clear();
    updateDriveInfo(path, true);
    updateNavigationButtons();
}

void MainWindow::onRightDriveChanged(int index)
{
    QString path = ui->rightDriveCombo->itemData(index).toString();
    if (path.isEmpty()) return;

    navigatePanel(ui->rightTreeView, m_rightModel, path, false);
    m_rightBackHistory.clear();
    m_rightForwardHistory.clear();
    updateDriveInfo(path, false);
    updateNavigationButtons();
}

void MainWindow::updateDriveInfo(const QString &path, bool isLeft)
{
    QStorageInfo storage(path);
    QString info = QString("%1 | Всего: %2 | Свободно: %3 | Занято: %4")
        .arg(storage.displayName().isEmpty() ? path : storage.displayName())
        .arg(formatSize(storage.bytesTotal()))
        .arg(formatSize(storage.bytesFree()))
        .arg(formatSize(storage.bytesTotal() - storage.bytesFree()));

    if (isLeft) {
        ui->leftDriveInfo->setText(info);
    } else {
        ui->rightDriveInfo->setText(info);
    }
}

// ============================================================================
// Выбор файлов
// ============================================================================

void MainWindow::onLeftSelectionChanged()
{
    updateInfoLabel(ui->leftTreeView, ui->leftStatusLabel);
}

void MainWindow::onRightSelectionChanged()
{
    updateInfoLabel(ui->rightTreeView, ui->rightStatusLabel);
}

void MainWindow::updateInfoLabel(FileTreeView *treeView, QLabel *label)
{
    QStringList paths = treeView->getSelectedPaths();

    if (paths.isEmpty()) {
        label->setText("Нет выбора");
        return;
    }

    if (paths.size() == 1) {
        QFileInfo info(paths.first());
        QString text;
        if (info.isDir()) {
            text = QString("Папка: %1").arg(info.fileName());
        } else {
            text = QString("%1 | %2 | %3")
                .arg(info.fileName())
                .arg(formatSize(info.size()))
                .arg(FileUtils::formatDateTime(info.lastModified()));
        }
        label->setText(text);
    } else {
        qint64 totalSize = 0;
        for (const QString &path : paths) {
            QFileInfo info(path);
            if (info.isFile()) {
                totalSize += info.size();
            }
        }
        label->setText(QString("Выбрано: %1 | Размер: %2")
            .arg(paths.size())
            .arg(formatSize(totalSize)));
    }
}

// ============================================================================
// Вспомогательные методы
// ============================================================================

QString MainWindow::formatSize(qint64 bytes)
{
    return FileUtils::formatSize(bytes);
}

FileTreeView* MainWindow::getActiveTreeView()
{
    if (ui->leftTreeView->hasFocus() || ui->leftPathEdit->hasFocus()) {
        return ui->leftTreeView;
    } else if (ui->rightTreeView->hasFocus() || ui->rightPathEdit->hasFocus()) {
        return ui->rightTreeView;
    }
    return ui->leftTreeView;
}

FileTreeView* MainWindow::getInactiveTreeView()
{
    if (ui->leftTreeView->hasFocus() || ui->leftPathEdit->hasFocus()) {
        return ui->rightTreeView;
    }
    return ui->leftTreeView;
}

QString MainWindow::getOtherPanelPath()
{
    FileTreeView *inactiveTree = getInactiveTreeView();
    return inactiveTree->getRootPath();
}

QFileSystemModel* MainWindow::getActiveModel()
{
    if (ui->leftTreeView->hasFocus() || ui->leftPathEdit->hasFocus()) {
        return m_leftModel;
    }
    return m_rightModel;
}

QFileSystemModel* MainWindow::getInactiveModel()
{
    if (ui->leftTreeView->hasFocus() || ui->leftPathEdit->hasFocus()) {
        return m_rightModel;
    }
    return m_leftModel;
}

bool MainWindow::isLeftPanel(FileTreeView *treeView)
{
    return treeView == ui->leftTreeView;
}

// ============================================================================
// Навигация
// ============================================================================

void MainWindow::navigatePanel(FileTreeView *treeView, QFileSystemModel *model,
                                const QString &path, bool addToHistory)
{
    QFileInfo pathInfo(path);
    if (!pathInfo.exists() || !pathInfo.isDir()) {
        return;
    }

    bool left = isLeftPanel(treeView);

    if (addToHistory) {
        QString currentPath = treeView->getRootPath();
        if (!currentPath.isEmpty() && currentPath != path) {
            if (left) {
                m_leftBackHistory.push(currentPath);
                m_leftForwardHistory.clear();
            } else {
                m_rightBackHistory.push(currentPath);
                m_rightForwardHistory.clear();
            }
        }
    }

    model->setRootPath(path);
    QModelIndex rootIndex = model->index(path);
    treeView->setRootIndex(rootIndex);

    updatePathEdit(left, path);
    updateNavigationButtons();
}

void MainWindow::updatePathEdit(bool isLeft, const QString &path)
{
    if (isLeft) {
        ui->leftPathEdit->setText(QDir::toNativeSeparators(path));
    } else {
        ui->rightPathEdit->setText(QDir::toNativeSeparators(path));
    }
}

void MainWindow::updateNavigationButtons()
{
    ui->btnLeftBack->setEnabled(!m_leftBackHistory.isEmpty());
    ui->btnLeftForward->setEnabled(!m_leftForwardHistory.isEmpty());
    ui->btnRightBack->setEnabled(!m_rightBackHistory.isEmpty());
    ui->btnRightForward->setEnabled(!m_rightForwardHistory.isEmpty());

    // Go Up - проверяем наличие родительской папки
    QString leftRoot = ui->leftTreeView->getRootPath();
    QDir leftDir(leftRoot);
    ui->btnLeftUp->setEnabled(!leftRoot.isEmpty() && leftDir.cdUp());

    QString rightRoot = ui->rightTreeView->getRootPath();
    QDir rightDir(rightRoot);
    ui->btnRightUp->setEnabled(!rightRoot.isEmpty() && rightDir.cdUp());
}

void MainWindow::onNavigateToDirectory(const QString &path)
{
    FileTreeView *treeView = qobject_cast<FileTreeView*>(sender());
    if (!treeView) {
        treeView = getActiveTreeView();
    }

    QFileSystemModel *model = isLeftPanel(treeView) ? m_leftModel : m_rightModel;
    navigatePanel(treeView, model, path);
}

void MainWindow::onGoUp()
{
    FileTreeView *treeView = getActiveTreeView();
    QString currentPath = treeView->getRootPath();

    if (currentPath.isEmpty()) return;

    QDir dir(currentPath);
    if (dir.cdUp()) {
        QFileSystemModel *model = isLeftPanel(treeView) ? m_leftModel : m_rightModel;
        navigatePanel(treeView, model, dir.absolutePath());
    }
}

void MainWindow::onGoBack()
{
    FileTreeView *treeView = getActiveTreeView();
    bool left = isLeftPanel(treeView);

    QStack<QString> &backStack = left ? m_leftBackHistory : m_rightBackHistory;
    QStack<QString> &forwardStack = left ? m_leftForwardHistory : m_rightForwardHistory;

    if (backStack.isEmpty()) return;

    QString currentPath = treeView->getRootPath();
    if (!currentPath.isEmpty()) {
        forwardStack.push(currentPath);
    }

    QString prevPath = backStack.pop();
    QFileSystemModel *model = left ? m_leftModel : m_rightModel;
    navigatePanel(treeView, model, prevPath, false);
}

void MainWindow::onGoForward()
{
    FileTreeView *treeView = getActiveTreeView();
    bool left = isLeftPanel(treeView);

    QStack<QString> &backStack = left ? m_leftBackHistory : m_rightBackHistory;
    QStack<QString> &forwardStack = left ? m_leftForwardHistory : m_rightForwardHistory;

    if (forwardStack.isEmpty()) return;

    QString currentPath = treeView->getRootPath();
    if (!currentPath.isEmpty()) {
        backStack.push(currentPath);
    }

    QString nextPath = forwardStack.pop();
    QFileSystemModel *model = left ? m_leftModel : m_rightModel;
    navigatePanel(treeView, model, nextPath, false);
}

void MainWindow::onLeftPathEditReturnPressed()
{
    QString path = ui->leftPathEdit->text().trimmed();
    path = QDir::fromNativeSeparators(path);

    QFileInfo info(path);
    if (info.exists() && info.isDir()) {
        ui->leftTreeView->setFocus();
        navigatePanel(ui->leftTreeView, m_leftModel, path);
    } else {
        QMessageBox::warning(this, "Ошибка",
            "Путь не существует или не является папкой:\n" + path);
        updatePathEdit(true, ui->leftTreeView->getRootPath());
    }
}

void MainWindow::onRightPathEditReturnPressed()
{
    QString path = ui->rightPathEdit->text().trimmed();
    path = QDir::fromNativeSeparators(path);

    QFileInfo info(path);
    if (info.exists() && info.isDir()) {
        ui->rightTreeView->setFocus();
        navigatePanel(ui->rightTreeView, m_rightModel, path);
    } else {
        QMessageBox::warning(this, "Ошибка",
            "Путь не существует или не является папкой:\n" + path);
        updatePathEdit(false, ui->rightTreeView->getRootPath());
    }
}

// ============================================================================
// Файловые операции -- Drag & Drop
// ============================================================================

void MainWindow::onFilesDropped(const QStringList &sources, const QString &destination, Qt::DropAction action)
{
    if (sources.isEmpty() || destination.isEmpty()) {
        return;
    }

    for (const QString &source : sources) {
        if (FileUtils::isAncestor(source, destination)) {
            QMessageBox::warning(this, "Ошибка",
                "Невозможно переместить/скопировать папку в саму себя:\n" + source);
            return;
        }
    }

    if (action == Qt::MoveAction) {
        startMoveOperation(sources, destination);
    } else {
        startCopyOperation(sources, destination);
    }
}

// ============================================================================
// Файловые операции -- Буфер обмена (ИСПРАВЛЕНО: вставка в другую панель)
// ============================================================================

void MainWindow::onCopyRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    m_clipboardPaths = treeView->getSelectedPaths();
    m_clipboardIsCut = false;

    if (!m_clipboardPaths.isEmpty()) {
        statusBar()->showMessage(QString("Скопировано в буфер: %1 элементов")
            .arg(m_clipboardPaths.size()), 3000);
    }
}

void MainWindow::onCutRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    m_clipboardPaths = treeView->getSelectedPaths();
    m_clipboardIsCut = true;

    if (!m_clipboardPaths.isEmpty()) {
        statusBar()->showMessage(QString("Вырезано в буфер: %1 элементов")
            .arg(m_clipboardPaths.size()), 3000);
    }
}

void MainWindow::onPasteRequested()
{
    if (m_clipboardPaths.isEmpty()) {
        QMessageBox::information(this, "Информация", "Буфер обмена пуст");
        return;
    }

    // Определяем путь назначения: используем другую панель
    QString destination = getOtherPanelPath();

    // Если другая панель не содержит валидный путь, спрашиваем пользователя
    if (destination.isEmpty()) {
        destination = QFileDialog::getExistingDirectory(this,
            "Выберите папку назначения",
            m_clipboardPaths.first());
        if (destination.isEmpty()) return;
    }

    QFileInfo destInfo(destination);
    if (!destInfo.exists() || !destInfo.isDir()) {
        QMessageBox::warning(this, "Ошибка",
            "Папка назначения не существует:\n" + destination);
        return;
    }

    // Проверяем, что не копируем файл в тот же каталог
    bool allSameDir = true;
    for (const QString &path : m_clipboardPaths) {
        QFileInfo info(path);
        if (info.absolutePath() != QDir(destination).absolutePath()) {
            allSameDir = false;
            break;
        }
    }

    if (allSameDir && !m_clipboardIsCut) {
        // Все файлы из того же каталога — спросить пользователя куда копировать
        destination = QFileDialog::getExistingDirectory(this,
            "Файлы уже находятся в этой папке. Выберите другую папку назначения:",
            destination);
        if (destination.isEmpty()) return;
    }

    // Подтверждение операции
    QString sourceInfo;
    if (m_clipboardPaths.size() == 1) {
        QFileInfo info(m_clipboardPaths.first());
        sourceInfo = info.fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(m_clipboardPaths.size());
    }

    QString action = m_clipboardIsCut ? "Переместить" : "Копировать";
    QString message = QString("%1\n%2\nв папку:\n%3?")
        .arg(action, sourceInfo, QDir::toNativeSeparators(destination));

    int ret = QMessageBox::question(this, action, message,
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) return;

    if (m_clipboardIsCut) {
        startMoveOperation(m_clipboardPaths, destination);
        m_clipboardPaths.clear();
        m_clipboardIsCut = false;
    } else {
        startCopyOperation(m_clipboardPaths, destination);
    }
}

// ============================================================================
// Файловые операции -- Удаление, переименование, создание
// ============================================================================

void MainWindow::onDeleteRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    QStringList paths = treeView->getSelectedPaths();

    if (paths.isEmpty()) {
        return;
    }

    QString message;
    if (paths.size() == 1) {
        QFileInfo info(paths.first());
        message = QString("Вы уверены, что хотите удалить:\n%1?").arg(info.fileName());
    } else {
        message = QString("Вы уверены, что хотите удалить %1 элементов?").arg(paths.size());
    }

    int ret = QMessageBox::question(this, "Подтверждение удаления", message,
                                   QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        startDeleteOperation(paths);
    }
}

void MainWindow::onRenameRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    QStringList paths = treeView->getSelectedPaths();

    if (paths.size() != 1) {
        QMessageBox::information(this, "Информация",
            "Выберите ровно один элемент для переименования");
        return;
    }

    QString oldPath = paths.first();
    QFileInfo info(oldPath);

    bool ok;
    QString newName = QInputDialog::getText(this, "Переименование",
        "Новое имя:", QLineEdit::Normal, info.fileName(), &ok);

    if (!ok || newName.isEmpty() || newName == info.fileName()) {
        return;
    }

    if (!FileUtils::isValidFileName(newName)) {
        QMessageBox::warning(this, "Ошибка",
            "Недопустимое имя файла. Имя содержит недопустимые символы.");
        return;
    }

    QString newPath = info.absolutePath() + QDir::separator() + newName;

    if (QFile::exists(newPath)) {
        QMessageBox::warning(this, "Ошибка",
            "Файл или папка с таким именем уже существует");
        return;
    }

    if (QFile::rename(oldPath, newPath)) {
        statusBar()->showMessage("Переименовано успешно", 3000);
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось переименовать элемент");
    }
}

void MainWindow::onNewFolderRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    QString currentPath = treeView->getRootPath();

    if (currentPath.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Не выбрана папка");
        return;
    }

    bool ok;
    QString folderName = QInputDialog::getText(this, "Создание папки",
        "Имя папки:", QLineEdit::Normal, "Новая папка", &ok);

    if (!ok || folderName.isEmpty()) {
        return;
    }

    if (!FileUtils::isValidFileName(folderName)) {
        QMessageBox::warning(this, "Ошибка",
            "Недопустимое имя папки. Имя содержит недопустимые символы.");
        return;
    }

    QString fullPath = currentPath + QDir::separator() + folderName;

    if (QFile::exists(fullPath)) {
        QMessageBox::warning(this, "Ошибка",
            "Папка с таким именем уже существует");
        return;
    }

    QDir dir;
    if (dir.mkpath(fullPath)) {
        statusBar()->showMessage("Папка создана: " + folderName, 3000);
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось создать папку");
    }
}

void MainWindow::onPropertiesRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    QStringList paths = treeView->getSelectedPaths();

    if (paths.isEmpty()) {
        return;
    }

    FilePropertyDialog *dialog;
    if (paths.size() == 1) {
        dialog = new FilePropertyDialog(paths.first(), this);
    } else {
        dialog = new FilePropertyDialog(paths, this);
    }

    dialog->exec();
    delete dialog;
}

void MainWindow::onOpenRequested()
{
    FileTreeView *treeView = getActiveTreeView();
    QStringList paths = treeView->getSelectedPaths();

    if (paths.isEmpty()) {
        return;
    }

    for (const QString &path : paths) {
        QFileInfo info(path);
        if (info.isDir()) {
            // Открыть директорию = перейти в нее
            QFileSystemModel *model = isLeftPanel(treeView) ? m_leftModel : m_rightModel;
            navigatePanel(treeView, model, path);
            return;  // Навигация только в первую директорию
        } else if (info.isFile()) {
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
                QMessageBox::warning(this, "Ошибка",
                    "Не удалось открыть: " + info.fileName());
            }
        }
    }
}

// ============================================================================
// Действия меню
// ============================================================================

void MainWindow::onRefresh()
{
    QString leftPath = m_leftModel->rootPath();
    QString rightPath = m_rightModel->rootPath();

    m_leftModel->setRootPath("");
    m_leftModel->setRootPath(leftPath);

    m_rightModel->setRootPath("");
    m_rightModel->setRootPath(rightPath);

    statusBar()->showMessage("Обновлено", 2000);
}

void MainWindow::onToggleHiddenFiles()
{
    QDir::Filters currentFilters = m_leftModel->filter();

    if (currentFilters & QDir::Hidden) {
        m_leftModel->setFilter(currentFilters & ~QDir::Hidden);
        m_rightModel->setFilter(currentFilters & ~QDir::Hidden);
        ui->actionToggleHidden->setChecked(false);
        statusBar()->showMessage("Скрытые файлы: ВЫКЛ", 2000);
    } else {
        m_leftModel->setFilter(currentFilters | QDir::Hidden);
        m_rightModel->setFilter(currentFilters | QDir::Hidden);
        ui->actionToggleHidden->setChecked(true);
        statusBar()->showMessage("Скрытые файлы: ВКЛ", 2000);
    }
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, "О программе",
        "<h2>Файловый менеджер</h2>"
        "<p>Версия 2.0</p>"
        "<p>Современный двухпанельный файловый менеджер на Qt.</p>"
        "<h3>Возможности:</h3>"
        "<ul>"
        "<li>Двухпанельный интерфейс</li>"
        "<li>Навигация по каталогам (двойной клик, Enter, адресная строка)</li>"
        "<li>Назад/Вперед/Вверх навигация с историей</li>"
        "<li>Поддержка drag & drop</li>"
        "<li>Копирование, перемещение, удаление с индикацией прогресса</li>"
        "<li>Диалог разрешения конфликтов</li>"
        "<li>Горячие клавиши</li>"
        "<li>Свойства файлов</li>"
        "<li>Синхронизация панелей</li>"
        "</ul>"
        "<p>&copy; 2025</p>");
}

void MainWindow::onSelectAll()
{
    FileTreeView *treeView = getActiveTreeView();
    treeView->selectAll();
}

void MainWindow::onInvertSelection()
{
    FileTreeView *treeView = getActiveTreeView();
    QItemSelectionModel *selectionModel = treeView->selectionModel();

    QModelIndex rootIndex = treeView->rootIndex();
    int rowCount = treeView->model()->rowCount(rootIndex);

    for (int row = 0; row < rowCount; row++) {
        QModelIndex index = treeView->model()->index(row, 0, rootIndex);
        selectionModel->select(index, QItemSelectionModel::Toggle | QItemSelectionModel::Rows);
    }
}

// ============================================================================
// Панели
// ============================================================================

void MainWindow::onCopyToOtherPanel()
{
    FileTreeView *sourceTree = getActiveTreeView();
    QStringList sources = sourceTree->getSelectedPaths();

    if (sources.isEmpty()) {
        QMessageBox::information(this, "Информация", "Нет выбранных элементов");
        return;
    }

    // Предлагаем путь другой панели как значение по умолчанию
    QString defaultDest = getOtherPanelPath();
    if (defaultDest.isEmpty()) {
        defaultDest = sourceTree->getRootPath();
    }

    // Диалог выбора папки назначения
    QString destination = QFileDialog::getExistingDirectory(this,
        "Копировать в папку:", defaultDest);

    if (destination.isEmpty()) {
        return; // Пользователь отменил
    }

    QFileInfo destInfo(destination);
    if (!destInfo.exists() || !destInfo.isDir()) {
        QMessageBox::warning(this, "Ошибка",
            "Папка назначения не существует:\n" + destination);
        return;
    }

    if (!destInfo.isWritable()) {
        QMessageBox::warning(this, "Ошибка",
            "Нет прав на запись в папку назначения:\n" + destination);
        return;
    }

    // Проверка: не копируем ли в ту же папку
    for (const QString &source : sources) {
        QFileInfo srcInfo(source);
        if (srcInfo.absolutePath() == QDir(destination).absolutePath()) {
            QMessageBox::warning(this, "Ошибка",
                "Нельзя копировать файл в ту же папку, где он находится:\n" + srcInfo.fileName());
            return;
        }
        if (FileUtils::isAncestor(source, destination)) {
            QMessageBox::warning(this, "Ошибка",
                "Нельзя копировать папку в саму себя:\n" + srcInfo.fileName());
            return;
        }
    }

    // Подтверждение
    QString sourceInfo;
    if (sources.size() == 1) {
        sourceInfo = QFileInfo(sources.first()).fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QString message = QString("Копировать:\n%1\n\nв папку:\n%2?")
        .arg(sourceInfo, QDir::toNativeSeparators(destination));

    int ret = QMessageBox::question(this, "Подтверждение копирования", message,
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    startCopyOperation(sources, destination);
}

void MainWindow::onMoveToOtherPanel()
{
    FileTreeView *sourceTree = getActiveTreeView();
    QStringList sources = sourceTree->getSelectedPaths();

    if (sources.isEmpty()) {
        QMessageBox::information(this, "Информация", "Нет выбранных элементов");
        return;
    }

    // Предлагаем путь другой панели как значение по умолчанию
    QString defaultDest = getOtherPanelPath();
    if (defaultDest.isEmpty()) {
        defaultDest = sourceTree->getRootPath();
    }

    // Диалог выбора папки назначения
    QString destination = QFileDialog::getExistingDirectory(this,
        "Переместить в папку:", defaultDest);

    if (destination.isEmpty()) {
        return; // Пользователь отменил
    }

    QFileInfo destInfo(destination);
    if (!destInfo.exists() || !destInfo.isDir()) {
        QMessageBox::warning(this, "Ошибка",
            "Папка назначения не существует:\n" + destination);
        return;
    }

    if (!destInfo.isWritable()) {
        QMessageBox::warning(this, "Ошибка",
            "Нет прав на запись в папку назначения:\n" + destination);
        return;
    }

    // Проверка: не перемещаем ли в ту же папку или в саму себя
    for (const QString &source : sources) {
        QFileInfo srcInfo(source);
        if (srcInfo.absolutePath() == QDir(destination).absolutePath()) {
            QMessageBox::warning(this, "Ошибка",
                "Файл уже находится в этой папке:\n" + srcInfo.fileName());
            return;
        }
        if (FileUtils::isAncestor(source, destination)) {
            QMessageBox::warning(this, "Ошибка",
                "Нельзя переместить папку в саму себя:\n" + srcInfo.fileName());
            return;
        }
    }

    // Подтверждение
    QString sourceInfo;
    if (sources.size() == 1) {
        sourceInfo = QFileInfo(sources.first()).fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QString message = QString("Переместить:\n%1\n\nв папку:\n%2?")
        .arg(sourceInfo, QDir::toNativeSeparators(destination));

    int ret = QMessageBox::question(this, "Подтверждение перемещения", message,
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    startMoveOperation(sources, destination);
}

void MainWindow::onSwapPanels()
{
    // Получаем текущие пути
    QString leftPath = ui->leftTreeView->getRootPath();
    QString rightPath = ui->rightTreeView->getRootPath();

    // Меняем местами через навигацию
    navigatePanel(ui->leftTreeView, m_leftModel, rightPath, false);
    navigatePanel(ui->rightTreeView, m_rightModel, leftPath, false);

    // Обновляем комбо-боксы дисков
    int leftIndex = ui->leftDriveCombo->findData(rightPath);
    int rightIndex = ui->rightDriveCombo->findData(leftPath);

    // Блокируем сигналы чтобы не вызвать повторную навигацию
    ui->leftDriveCombo->blockSignals(true);
    ui->rightDriveCombo->blockSignals(true);

    if (leftIndex >= 0) ui->leftDriveCombo->setCurrentIndex(leftIndex);
    if (rightIndex >= 0) ui->rightDriveCombo->setCurrentIndex(rightIndex);

    ui->leftDriveCombo->blockSignals(false);
    ui->rightDriveCombo->blockSignals(false);

    // Обменяем историю
    QStack<QString> tmpBack = m_leftBackHistory;
    QStack<QString> tmpForward = m_leftForwardHistory;
    m_leftBackHistory = m_rightBackHistory;
    m_leftForwardHistory = m_rightForwardHistory;
    m_rightBackHistory = tmpBack;
    m_rightForwardHistory = tmpForward;

    updateDriveInfo(rightPath, true);
    updateDriveInfo(leftPath, false);
    updateNavigationButtons();

    statusBar()->showMessage("Панели поменяны местами", 2000);
}

void MainWindow::onSyncPanels()
{
    FileTreeView *sourceTree = getActiveTreeView();
    FileTreeView *targetTree = getInactiveTreeView();

    QString sourcePath = sourceTree->getRootPath();

    if (sourcePath.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Не выбрана папка для синхронизации");
        return;
    }

    QFileSystemModel *targetModel = getInactiveModel();
    bool targetIsLeft = isLeftPanel(targetTree);

    // Устанавливаем путь
    navigatePanel(targetTree, targetModel, sourcePath, false);

    // Обновляем комбо-бокс диска
    QComboBox *targetCombo = targetIsLeft ? ui->leftDriveCombo : ui->rightDriveCombo;

    targetCombo->blockSignals(true);
    for (int i = 0; i < targetCombo->count(); ++i) {
        QString comboPath = targetCombo->itemData(i).toString();
        if (sourcePath.startsWith(comboPath)) {
            targetCombo->setCurrentIndex(i);
            break;
        }
    }
    targetCombo->blockSignals(false);

    updateDriveInfo(sourcePath, targetIsLeft);

    statusBar()->showMessage("Панели синхронизированы", 2000);
}

// ============================================================================
// Запуск операций с прогрессом
// ============================================================================

void MainWindow::startCopyOperation(const QStringList &sources, const QString &destination)
{
    // Формируем информационное сообщение откуда-куда
    QString sourceInfo;
    if (sources.size() == 1) {
        QFileInfo info(sources.first());
        sourceInfo = info.fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QFileInfo destInfo(destination);
    QString destName = destInfo.fileName().isEmpty() ? destination : destInfo.fileName();
    QString title = QString("Копирование: %1 -> %2").arg(sourceInfo, destName);

    CopyOperation *operation = new CopyOperation(sources, destination, ConflictResolution::Rename);
    FileOperationWorker *worker = new FileOperationWorker(operation);

    OperationProgressDialog *dialog = new OperationProgressDialog(title, this);

    connect(worker, &FileOperationWorker::progressChanged,
            dialog, &OperationProgressDialog::setOverallProgress);
    connect(worker, &FileOperationWorker::currentFileChanged,
            dialog, &OperationProgressDialog::setCurrentFile);
    connect(worker, &FileOperationWorker::statusChanged,
            dialog, &OperationProgressDialog::setStatus);
    connect(worker, &FileOperationWorker::speedChanged,
            dialog, &OperationProgressDialog::setSpeed);
    connect(worker, &FileOperationWorker::finished,
            dialog, &OperationProgressDialog::onOperationFinished);

    connect(dialog, &OperationProgressDialog::cancelled,
            worker, &FileOperationWorker::cancel);
    connect(dialog, &OperationProgressDialog::paused,
            worker, &FileOperationWorker::pause);
    connect(dialog, &OperationProgressDialog::resumed,
            worker, &FileOperationWorker::resume);

    connect(worker, &FileOperationWorker::finished,
            [worker]() {
                worker->quit();
                worker->wait();
                worker->deleteLater();
            });

    worker->start();
    dialog->exec();
    delete dialog;
}

void MainWindow::startMoveOperation(const QStringList &sources, const QString &destination)
{
    // Формируем информационное сообщение откуда-куда
    QString sourceInfo;
    if (sources.size() == 1) {
        QFileInfo info(sources.first());
        sourceInfo = info.fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QFileInfo destInfo(destination);
    QString destName = destInfo.fileName().isEmpty() ? destination : destInfo.fileName();
    QString title = QString("Перемещение: %1 -> %2").arg(sourceInfo, destName);

    MoveOperation *operation = new MoveOperation(sources, destination, ConflictResolution::Rename);
    FileOperationWorker *worker = new FileOperationWorker(operation);

    OperationProgressDialog *dialog = new OperationProgressDialog(title, this);

    connect(worker, &FileOperationWorker::progressChanged,
            dialog, &OperationProgressDialog::setOverallProgress);
    connect(worker, &FileOperationWorker::currentFileChanged,
            dialog, &OperationProgressDialog::setCurrentFile);
    connect(worker, &FileOperationWorker::statusChanged,
            dialog, &OperationProgressDialog::setStatus);
    connect(worker, &FileOperationWorker::finished,
            dialog, &OperationProgressDialog::onOperationFinished);

    connect(dialog, &OperationProgressDialog::cancelled,
            worker, &FileOperationWorker::cancel);
    connect(dialog, &OperationProgressDialog::paused,
            worker, &FileOperationWorker::pause);
    connect(dialog, &OperationProgressDialog::resumed,
            worker, &FileOperationWorker::resume);

    connect(worker, &FileOperationWorker::finished,
            [worker]() {
                worker->quit();
                worker->wait();
                worker->deleteLater();
            });

    worker->start();
    dialog->exec();
    delete dialog;
}

void MainWindow::startDeleteOperation(const QStringList &paths)
{
    DeleteOperation *operation = new DeleteOperation(paths);
    FileOperationWorker *worker = new FileOperationWorker(operation);

    OperationProgressDialog *dialog = new OperationProgressDialog("Удаление файлов", this);

    connect(worker, &FileOperationWorker::progressChanged,
            dialog, &OperationProgressDialog::setOverallProgress);
    connect(worker, &FileOperationWorker::currentFileChanged,
            dialog, &OperationProgressDialog::setCurrentFile);
    connect(worker, &FileOperationWorker::statusChanged,
            dialog, &OperationProgressDialog::setStatus);
    connect(worker, &FileOperationWorker::finished,
            dialog, &OperationProgressDialog::onOperationFinished);

    connect(dialog, &OperationProgressDialog::cancelled,
            worker, &FileOperationWorker::cancel);

    connect(worker, &FileOperationWorker::finished,
            [worker]() {
                worker->quit();
                worker->wait();
                worker->deleteLater();
            });

    worker->start();
    dialog->exec();
    delete dialog;
}
