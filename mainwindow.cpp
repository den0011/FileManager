#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "fileutils.h"
#include <QDir>
#include <QDebug>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_leftPanel(nullptr)
    , m_rightPanel(nullptr)
    , m_activePanel(nullptr)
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
    m_leftPanel = ui->leftPanel;
    m_rightPanel = ui->rightPanel;
    m_activePanel = m_leftPanel;

    setupIcons();
    setupConnections();

    // Инициализация панелей: левая — первый диск, правая — второй (если есть)
    QFileInfoList drives = QDir::drives();
    QString leftDrive = drives.isEmpty() ? QString() : drives.first().absoluteFilePath();
    QString rightDrive = drives.size() > 1 ? drives.at(1).absoluteFilePath() : leftDrive;

    m_leftPanel->initialize(leftDrive);
    m_rightPanel->initialize(rightDrive);

    m_leftPanel->focusView();

    statusBar()->showMessage("Готов");
}

void MainWindow::setupIcons()
{
    ui->btnCopyToOther->setIcon(QIcon(":/icons/copy.png"));
    ui->btnMoveToOther->setIcon(QIcon(":/icons/cut.png"));
    ui->btnDelete->setIcon(QIcon(":/icons/delete.png"));
    ui->btnNewFolder->setIcon(QIcon(":/icons/folder.png"));

    ui->actionCopy->setIcon(QIcon(":/icons/copy.png"));
    ui->actionCut->setIcon(QIcon(":/icons/cut.png"));
    ui->actionPaste->setIcon(QIcon(":/icons/paste.png"));
    ui->actionDelete->setIcon(QIcon(":/icons/delete.png"));
    ui->actionRefresh->setIcon(QIcon(":/icons/refresh.png"));
    ui->actionNewFolder->setIcon(QIcon(":/icons/folder.png"));

    setWindowIcon(QIcon(":/icons/filemanager.png"));
}

void MainWindow::connectPanelSignals(FilePanel *panel)
{
    connect(panel, &FilePanel::activated, this, &MainWindow::onPanelActivated);

    connect(panel, &FilePanel::filesDropped, this, &MainWindow::onFilesDropped);
    connect(panel, &FilePanel::copyRequested, this, &MainWindow::onCopyRequested);
    connect(panel, &FilePanel::cutRequested, this, &MainWindow::onCutRequested);
    connect(panel, &FilePanel::pasteRequested, this, &MainWindow::onPasteRequested);
    connect(panel, &FilePanel::deleteRequested, this, &MainWindow::onDeleteRequested);
    connect(panel, &FilePanel::renameRequested, this, &MainWindow::onRenameRequested);
    connect(panel, &FilePanel::newFolderRequested, this, &MainWindow::onNewFolderRequested);
    connect(panel, &FilePanel::propertiesRequested, this, &MainWindow::onPropertiesRequested);
    connect(panel, &FilePanel::openRequested, this, &MainWindow::onOpenRequested);
    connect(panel, &FilePanel::viewRequested, this, &MainWindow::onViewRequested);
    connect(panel, &FilePanel::copyToRequested, this, &MainWindow::onCopyToOtherPanel);
    connect(panel, &FilePanel::moveToRequested, this, &MainWindow::onMoveToOtherPanel);
}

void MainWindow::setupConnections()
{
    connectPanelSignals(m_leftPanel);
    connectPanelSignals(m_rightPanel);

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
    connect(ui->actionViewFile, &QAction::triggered, this, &MainWindow::onViewRequested);
    connect(ui->actionSearch, &QAction::triggered, this, &MainWindow::onSearch);
    connect(ui->actionNewTab, &QAction::triggered, this, &MainWindow::onNewTab);
    connect(ui->actionCloseTab, &QAction::triggered, this, &MainWindow::onCloseTab);
    connect(ui->actionPack, &QAction::triggered, this, &MainWindow::onPackToZip);
    connect(ui->actionExtract, &QAction::triggered, this, &MainWindow::onExtractArchive);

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
}

// ============================================================================
// Панели
// ============================================================================

void MainWindow::onPanelActivated(FilePanel *panel)
{
    m_activePanel = panel;
}

FilePanel *MainWindow::activePanel()
{
    return m_activePanel ? m_activePanel : m_leftPanel;
}

FilePanel *MainWindow::inactivePanel()
{
    return activePanel() == m_leftPanel ? m_rightPanel : m_leftPanel;
}

// ============================================================================
// Навигация
// ============================================================================

void MainWindow::onGoUp()
{
    activePanel()->goUp();
}

void MainWindow::onGoBack()
{
    activePanel()->goBack();
}

void MainWindow::onGoForward()
{
    activePanel()->goForward();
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
// Файловые операции -- Буфер обмена (вставка в другую панель)
// ============================================================================

void MainWindow::onCopyRequested()
{
    m_clipboardPaths = activePanel()->selectedPaths();
    m_clipboardIsCut = false;

    if (!m_clipboardPaths.isEmpty()) {
        statusBar()->showMessage(QString("Скопировано в буфер: %1 элементов")
            .arg(m_clipboardPaths.size()), 3000);
    }
}

void MainWindow::onCutRequested()
{
    m_clipboardPaths = activePanel()->selectedPaths();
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

    // Вставляем в другую панель
    QString destination = inactivePanel()->currentPath();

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

    bool allSameDir = true;
    for (const QString &path : m_clipboardPaths) {
        QFileInfo info(path);
        if (info.absolutePath() != QDir(destination).absolutePath()) {
            allSameDir = false;
            break;
        }
    }

    if (allSameDir && !m_clipboardIsCut) {
        destination = QFileDialog::getExistingDirectory(this,
            "Файлы уже находятся в этой папке. Выберите другую папку назначения:",
            destination);
        if (destination.isEmpty()) return;
    }

    QString sourceInfo;
    if (m_clipboardPaths.size() == 1) {
        sourceInfo = QFileInfo(m_clipboardPaths.first()).fileName();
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
    QStringList paths = activePanel()->selectedPaths();

    if (paths.isEmpty()) {
        return;
    }

    QString message;
    if (paths.size() == 1) {
        message = QString("Вы уверены, что хотите удалить:\n%1?")
                      .arg(QFileInfo(paths.first()).fileName());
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
    QStringList paths = activePanel()->selectedPaths();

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
    QString currentPath = activePanel()->currentPath();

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
    QStringList paths = activePanel()->selectedPaths();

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
    FilePanel *panel = activePanel();
    QStringList paths = panel->selectedPaths();

    if (paths.isEmpty()) {
        return;
    }

    for (const QString &path : paths) {
        QFileInfo info(path);
        if (info.isDir()) {
            panel->navigateTo(path);
            return;
        } else if (info.isFile()) {
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
                QMessageBox::warning(this, "Ошибка",
                    "Не удалось открыть: " + info.fileName());
            }
        }
    }
}

void MainWindow::onViewRequested()
{
    FilePanel *panel = activePanel();
    QStringList paths = panel->selectedPaths();

    if (paths.isEmpty()) {
        return;
    }

    if (paths.size() != 1) {
        QMessageBox::information(this, "Информация",
            "Выберите один файл для просмотра");
        return;
    }

    QFileInfo info(paths.first());
    if (info.isDir()) {
        panel->navigateTo(paths.first());
        return;
    }

    FileViewer *viewer = new FileViewer(paths.first(), this);
    viewer->show();
}

// ============================================================================
// Действия меню
// ============================================================================

void MainWindow::onRefresh()
{
    m_leftPanel->refresh();
    m_rightPanel->refresh();
    statusBar()->showMessage("Обновлено", 2000);
}

void MainWindow::onToggleHiddenFiles()
{
    bool show = ui->actionToggleHidden->isChecked();
    m_leftPanel->setShowHidden(show);
    m_rightPanel->setShowHidden(show);
    statusBar()->showMessage(show ? "Скрытые файлы: ВКЛ" : "Скрытые файлы: ВЫКЛ", 2000);
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, "О программе",
        "<h2>Файловый менеджер</h2>"
        "<p>Версия 3.0</p>"
        "<p>Двухпанельный файловый менеджер на Qt.</p>"
        "<h3>Возможности:</h3>"
        "<ul>"
        "<li>Двухпанельный интерфейс с вкладками (Ctrl+T / Ctrl+W)</li>"
        "<li>Быстрый просмотр файлов (F3): текст, изображения, hex</li>"
        "<li>Поиск файлов по маске (Ctrl+F)</li>"
        "<li>Упаковка и распаковка ZIP-архивов (Alt+F5 / Alt+F9)</li>"
        "<li>Фоновые операции копирования/перемещения/удаления</li>"
        "<li>Сортировка по колонкам, быстрый фильтр по имени</li>"
        "<li>Навигация с историей, drag &amp; drop</li>"
        "<li>Диалог разрешения конфликтов при совпадении имён</li>"
        "</ul>"
        "<p>Исходный код: <a href=\"https://github.com/den0011/FileManager\">github.com/den0011/FileManager</a></p>"
        "<p>&copy; 2026</p>");
}

void MainWindow::onSelectAll()
{
    FileTreeView *view = activePanel()->currentView();
    if (view) {
        view->selectAll();
    }
}

void MainWindow::onInvertSelection()
{
    FileTreeView *view = activePanel()->currentView();
    if (!view) {
        return;
    }

    QItemSelectionModel *selectionModel = view->selectionModel();
    QModelIndex rootIndex = view->rootIndex();
    int rowCount = view->model()->rowCount(rootIndex);

    for (int row = 0; row < rowCount; row++) {
        QModelIndex index = view->model()->index(row, 0, rootIndex);
        selectionModel->select(index, QItemSelectionModel::Toggle | QItemSelectionModel::Rows);
    }
}

void MainWindow::onSearch()
{
    SearchDialog *dialog = new SearchDialog(activePanel()->currentPath(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &SearchDialog::goToFile, this, [this](const QString &path) {
        activePanel()->selectFile(path);
    });
    dialog->show();
}

void MainWindow::onNewTab()
{
    activePanel()->newTab();
}

void MainWindow::onCloseTab()
{
    activePanel()->closeCurrentTab();
}

// ============================================================================
// Архивация (через системный tar, Windows 10+)
// ============================================================================

bool MainWindow::isTarAvailable()
{
    static int available = -1;
    if (available < 0) {
        available = QStandardPaths::findExecutable("tar").isEmpty() ? 0 : 1;
    }
    return available == 1;
}

void MainWindow::runTarCommand(const QStringList &args, const QString &description)
{
    QProcess *process = new QProcess(this);

    QProgressDialog *progress = new QProgressDialog(description, "Отмена", 0, 0, this);
    progress->setWindowTitle(description);
    progress->setWindowModality(Qt::NonModal);
    progress->setMinimumDuration(0);
    progress->setMinimumWidth(350);
    progress->setAttribute(Qt::WA_DeleteOnClose);

    connect(progress, &QProgressDialog::canceled, process, [process]() {
        process->kill();
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, process, progress, description](int exitCode, QProcess::ExitStatus status) {
        progress->close();
        if (status == QProcess::NormalExit && exitCode == 0) {
            statusBar()->showMessage(description + ": готово", 5000);
            m_leftPanel->refresh();
            m_rightPanel->refresh();
        } else if (status != QProcess::CrashExit) {
            QMessageBox::warning(this, "Архивация",
                description + " завершилась с ошибкой:\n" +
                QString::fromLocal8Bit(process->readAllStandardError()));
        }
        process->deleteLater();
    });

    process->start("tar", args);
    if (!process->waitForStarted(3000)) {
        QMessageBox::warning(this, "Архивация", "Не удалось запустить tar");
        progress->close();
        process->deleteLater();
        return;
    }
    progress->show();
}

void MainWindow::onPackToZip()
{
    FilePanel *panel = activePanel();
    QStringList sources = panel->selectedPaths();

    if (sources.isEmpty()) {
        QMessageBox::information(this, "Информация", "Нет выбранных элементов");
        return;
    }

    if (!isTarAvailable()) {
        QMessageBox::warning(this, "Архивация",
            "Утилита tar не найдена в системе.\n"
            "Для работы с архивами требуется Windows 10 (1803) или новее.");
        return;
    }

    QString parentDir = QFileInfo(sources.first()).absolutePath();
    QString defaultName = parentDir + QDir::separator()
                        + QFileInfo(sources.first()).completeBaseName() + ".zip";

    QString outFile = QFileDialog::getSaveFileName(this,
        "Упаковать в ZIP", defaultName, "Архивы ZIP (*.zip)");
    if (outFile.isEmpty()) {
        return;
    }

    QStringList args;
    args << "-a" << "-cf" << outFile << "-C" << parentDir;
    for (const QString &source : sources) {
        args << QFileInfo(source).fileName();
    }

    runTarCommand(args, QString("Упаковка в %1").arg(QFileInfo(outFile).fileName()));
}

void MainWindow::onExtractArchive()
{
    FilePanel *panel = activePanel();
    QStringList sources = panel->selectedPaths();

    static const QStringList archiveExtensions = {
        "zip", "tar", "gz", "tgz", "bz2", "tbz2", "xz", "txz"
    };

    QStringList archives;
    for (const QString &path : sources) {
        if (archiveExtensions.contains(QFileInfo(path).suffix().toLower())) {
            archives.append(path);
        }
    }

    if (archives.isEmpty()) {
        QMessageBox::information(this, "Информация",
            "Выберите файлы архивов (zip, tar, tar.gz и т.п.)");
        return;
    }

    if (!isTarAvailable()) {
        QMessageBox::warning(this, "Архивация",
            "Утилита tar не найдена в системе.\n"
            "Для работы с архивами требуется Windows 10 (1803) или новее.");
        return;
    }

    QString destination = QFileDialog::getExistingDirectory(this,
        "Распаковать в папку:", inactivePanel()->currentPath());
    if (destination.isEmpty()) {
        return;
    }

    for (const QString &archive : archives) {
        QStringList args;
        args << "-xf" << archive << "-C" << destination;
        runTarCommand(args, QString("Распаковка %1").arg(QFileInfo(archive).fileName()));
    }
}

// ============================================================================
// Панели: обмен и синхронизация
// ============================================================================

void MainWindow::onSwapPanels()
{
    QString leftPath = m_leftPanel->currentPath();
    QString rightPath = m_rightPanel->currentPath();

    if (!rightPath.isEmpty()) {
        m_leftPanel->navigateTo(rightPath, false);
    }
    if (!leftPath.isEmpty()) {
        m_rightPanel->navigateTo(leftPath, false);
    }

    m_leftPanel->syncDriveComboToPath();
    m_rightPanel->syncDriveComboToPath();

    statusBar()->showMessage("Панели поменяны местами", 2000);
}

void MainWindow::onSyncPanels()
{
    QString sourcePath = activePanel()->currentPath();

    if (sourcePath.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Не выбрана папка для синхронизации");
        return;
    }

    inactivePanel()->navigateTo(sourcePath, false);
    inactivePanel()->syncDriveComboToPath();

    statusBar()->showMessage("Панели синхронизированы", 2000);
}

// ============================================================================
// Копирование/перемещение в выбранную папку (F5/F6)
// ============================================================================

void MainWindow::transferToFolder(const QStringList &sources, bool move)
{
    if (sources.isEmpty()) {
        QMessageBox::information(this, "Информация", "Нет выбранных элементов");
        return;
    }

    QString verb = move ? "Переместить" : "Копировать";

    QString defaultDest = inactivePanel()->currentPath();
    if (defaultDest.isEmpty()) {
        defaultDest = activePanel()->currentPath();
    }

    QString destination = QFileDialog::getExistingDirectory(this,
        verb + " в папку:", defaultDest);
    if (destination.isEmpty()) {
        return;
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

    for (const QString &source : sources) {
        QFileInfo srcInfo(source);
        if (srcInfo.absolutePath() == QDir(destination).absolutePath()) {
            QMessageBox::warning(this, "Ошибка",
                QString("Нельзя %1 файл в ту же папку, где он находится:\n%2")
                    .arg(move ? "переместить" : "копировать", srcInfo.fileName()));
            return;
        }
        if (FileUtils::isAncestor(source, destination)) {
            QMessageBox::warning(this, "Ошибка",
                "Нельзя перенести папку в саму себя:\n" + srcInfo.fileName());
            return;
        }
    }

    QString sourceInfo;
    if (sources.size() == 1) {
        sourceInfo = QFileInfo(sources.first()).fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QString message = QString("%1:\n%2\n\nв папку:\n%3?")
        .arg(verb, sourceInfo, QDir::toNativeSeparators(destination));

    int ret = QMessageBox::question(this, "Подтверждение", message,
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) {
        return;
    }

    if (move) {
        startMoveOperation(sources, destination);
    } else {
        startCopyOperation(sources, destination);
    }
}

void MainWindow::onCopyToOtherPanel()
{
    transferToFolder(activePanel()->selectedPaths(), false);
}

void MainWindow::onMoveToOtherPanel()
{
    transferToFolder(activePanel()->selectedPaths(), true);
}

// ============================================================================
// Диалог конфликтов (вызывается из рабочего потока блокирующе)
// ============================================================================

void MainWindow::onConflictDetected(const QString &sourcePath, const QString &destinationPath)
{
    FileOperation *operation = qobject_cast<FileOperation*>(sender());
    if (!operation) {
        return;
    }

    ConflictDialog dialog(sourcePath, destinationPath, this);
    if (dialog.exec() == QDialog::Accepted) {
        operation->applyConflictResolution(dialog.resolution(), dialog.applyToAll());
    } else {
        // Отмена диалога — пропускаем этот файл
        operation->applyConflictResolution(ConflictResolution::Skip, false);
    }
}

// ============================================================================
// Запуск фоновых операций
// ============================================================================

void MainWindow::runOperation(FileOperation *operation, const QString &title)
{
    FileOperationWorker *worker = new FileOperationWorker(operation);

    OperationProgressDialog *dialog = new OperationProgressDialog(title, this);
    dialog->setModal(false);
    dialog->setAttribute(Qt::WA_DeleteOnClose);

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

    // Диалог конфликтов: блокирующий вызов в GUI-поток из рабочего потока
    connect(operation, &FileOperation::conflictDetected,
            this, &MainWindow::onConflictDetected,
            Qt::BlockingQueuedConnection);

    connect(worker, &FileOperationWorker::finished,
            this, [this, worker](bool success, const QString &message) {
                statusBar()->showMessage(message, 5000);
                if (success) {
                    m_leftPanel->refresh();
                    m_rightPanel->refresh();
                }
                worker->quit();
                worker->wait();
                worker->deleteLater();
            });

    worker->start();
    dialog->show();
}

void MainWindow::startCopyOperation(const QStringList &sources, const QString &destination)
{
    QString sourceInfo;
    if (sources.size() == 1) {
        sourceInfo = QFileInfo(sources.first()).fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QFileInfo destInfo(destination);
    QString destName = destInfo.fileName().isEmpty() ? destination : destInfo.fileName();
    QString title = QString("Копирование: %1 -> %2").arg(sourceInfo, destName);

    runOperation(new CopyOperation(sources, destination, ConflictResolution::Ask), title);
}

void MainWindow::startMoveOperation(const QStringList &sources, const QString &destination)
{
    QString sourceInfo;
    if (sources.size() == 1) {
        sourceInfo = QFileInfo(sources.first()).fileName();
    } else {
        sourceInfo = QString("%1 элементов").arg(sources.size());
    }

    QFileInfo destInfo(destination);
    QString destName = destInfo.fileName().isEmpty() ? destination : destInfo.fileName();
    QString title = QString("Перемещение: %1 -> %2").arg(sourceInfo, destName);

    runOperation(new MoveOperation(sources, destination, ConflictResolution::Ask), title);
}

void MainWindow::startDeleteOperation(const QStringList &paths)
{
    runOperation(new DeleteOperation(paths), "Удаление файлов");
}
