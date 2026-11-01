#include "filepanel.h"
#include "fileutils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>
#include <QToolButton>
#include <QEvent>

FilePanel::FilePanel(QWidget *parent)
    : QWidget(parent)
    , m_showHidden(false)
{
    m_model = new QFileSystemModel(this);
    m_model->setRootPath("");
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs);
    m_model->setReadOnly(false);

    m_proxy = new FileSortProxyModel(this);
    m_proxy->setSourceModel(m_model);

    // --- Виджеты ---
    m_driveCombo = new QComboBox(this);
    m_driveCombo->setMaximumHeight(24);

    m_btnBack = new QPushButton("<", this);
    m_btnForward = new QPushButton(">", this);
    m_btnUp = new QPushButton("..", this);
    for (QPushButton *btn : {m_btnBack, m_btnForward, m_btnUp}) {
        btn->setFixedSize(26, 22);
    }
    m_btnBack->setToolTip("Назад (Alt+Left)");
    m_btnForward->setToolTip("Вперед (Alt+Right)");
    m_btnUp->setToolTip("Вверх (Backspace)");

    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setPlaceholderText("Путь...");
    m_pathEdit->setMaximumHeight(22);

    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText("Фильтр: *.txt");
    m_filterEdit->setMaximumHeight(22);
    m_filterEdit->setMaximumWidth(150);
    m_filterEdit->setClearButtonEnabled(true);
    m_filterEdit->setToolTip("Быстрый фильтр по имени: подстрока или маска (*.txt)");

    m_tabs = new QTabWidget(this);
    m_tabs->setDocumentMode(true);
    m_tabs->setMovable(true);

    QToolButton *newTabButton = new QToolButton(this);
    newTabButton->setText("+");
    newTabButton->setAutoRaise(true);
    newTabButton->setToolTip("Новая вкладка (Ctrl+T)");
    m_tabs->setCornerWidget(newTabButton, Qt::TopRightCorner);

    m_driveInfoLabel = new QLabel("Информация о диске", this);
    m_driveInfoLabel->setMaximumHeight(18);
    m_driveInfoLabel->setStyleSheet("font-size: 8pt; color: #555;");

    m_statusLabel = new QLabel("Нет выбора", this);
    m_statusLabel->setMaximumHeight(18);
    m_statusLabel->setStyleSheet("font-size: 8pt;");

    // --- Компоновка ---
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(1);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    mainLayout->addWidget(m_driveCombo);

    QHBoxLayout *navLayout = new QHBoxLayout();
    navLayout->setSpacing(1);
    navLayout->addWidget(m_btnBack);
    navLayout->addWidget(m_btnForward);
    navLayout->addWidget(m_btnUp);
    navLayout->addWidget(m_pathEdit, 1);
    navLayout->addWidget(m_filterEdit);
    mainLayout->addLayout(navLayout);

    mainLayout->addWidget(m_tabs, 1);
    mainLayout->addWidget(m_driveInfoLabel);
    mainLayout->addWidget(m_statusLabel);

    // --- Соединения ---
    connect(m_driveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &FilePanel::onDriveChanged);
    connect(m_pathEdit, &QLineEdit::returnPressed,
            this, &FilePanel::onPathEditReturnPressed);
    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &FilePanel::onFilterChanged);
    connect(m_tabs, &QTabWidget::currentChanged,
            this, &FilePanel::onTabChanged);
    connect(m_tabs, &QTabWidget::tabCloseRequested,
            this, &FilePanel::onTabCloseRequested);
    connect(newTabButton, &QToolButton::clicked, this, [this]() { newTab(); });

    connect(m_btnBack, &QPushButton::clicked, this, [this]() { goBack(); focusView(); });
    connect(m_btnForward, &QPushButton::clicked, this, [this]() { goForward(); focusView(); });
    connect(m_btnUp, &QPushButton::clicked, this, [this]() { goUp(); focusView(); });

    // Активация панели при фокусе в адресной строке и фильтре
    m_pathEdit->installEventFilter(this);
    m_filterEdit->installEventFilter(this);
}

bool FilePanel::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == m_pathEdit || watched == m_filterEdit) &&
        event->type() == QEvent::FocusIn) {
        emit activated(this);
    }
    return QWidget::eventFilter(watched, event);
}

void FilePanel::initialize(const QString &preferredDrive)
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
        m_driveCombo->addItem(displayName, path);
    }

    QString startPath;
    if (!preferredDrive.isEmpty()) {
        int idx = m_driveCombo->findData(preferredDrive);
        if (idx >= 0) {
            m_driveCombo->setCurrentIndex(idx);
        }
        startPath = preferredDrive;
    }
    if (startPath.isEmpty() && !drives.isEmpty()) {
        startPath = drives.first().absoluteFilePath();
    }
    if (startPath.isEmpty()) {
        startPath = QDir::homePath();
    }

    newTab(startPath);
    updateDriveInfo();
    updateNavigationButtons();
}

FileTreeView *FilePanel::createTabView()
{
    FileTreeView *view = new FileTreeView(this);
    view->setModel(m_proxy);
    setupHeader(view);
    view->sortByColumn(0, Qt::AscendingOrder);
    connectViewSignals(view);
    return view;
}

void FilePanel::setupHeader(FileTreeView *view)
{
    QHeaderView *header = view->header();
    if (!header) {
        return;
    }
    header->setStretchLastSection(false);
    if (header->count() > 0) {
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        if (header->count() > 1) header->resizeSection(1, 100);
        if (header->count() > 2) header->resizeSection(2, 120);
        if (header->count() > 3) header->resizeSection(3, 150);
    }
}

void FilePanel::connectViewSignals(FileTreeView *view)
{
    connect(view, &FileTreeView::focused, this, [this]() { emit activated(this); });

    connect(view, &FileTreeView::filesDropped, this, &FilePanel::filesDropped);
    connect(view, &FileTreeView::copyRequested, this, &FilePanel::copyRequested);
    connect(view, &FileTreeView::cutRequested, this, &FilePanel::cutRequested);
    connect(view, &FileTreeView::pasteRequested, this, &FilePanel::pasteRequested);
    connect(view, &FileTreeView::deleteRequested, this, &FilePanel::deleteRequested);
    connect(view, &FileTreeView::renameRequested, this, &FilePanel::renameRequested);
    connect(view, &FileTreeView::newFolderRequested, this, &FilePanel::newFolderRequested);
    connect(view, &FileTreeView::propertiesRequested, this, &FilePanel::propertiesRequested);
    connect(view, &FileTreeView::openRequested, this, &FilePanel::openRequested);
    connect(view, &FileTreeView::viewRequested, this, &FilePanel::viewRequested);
    connect(view, &FileTreeView::copyToRequested, this, &FilePanel::copyToRequested);
    connect(view, &FileTreeView::moveToRequested, this, &FilePanel::moveToRequested);

    connect(view, &FileTreeView::navigateToDirectory, this, [this](const QString &path) {
        navigateTo(path);
    });
    connect(view, &FileTreeView::goUpRequested, this, &FilePanel::goUp);

    connect(view->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &FilePanel::onSelectionChanged);
}

FileTreeView *FilePanel::currentView() const
{
    return qobject_cast<FileTreeView*>(m_tabs->currentWidget());
}

QString FilePanel::currentPath() const
{
    FileTreeView *view = currentView();
    return view ? view->getRootPath() : QString();
}

QStringList FilePanel::selectedPaths() const
{
    FileTreeView *view = currentView();
    return view ? view->getSelectedPaths() : QStringList();
}

int FilePanel::tabCount() const
{
    return m_tabs->count();
}

QString FilePanel::tabTitleForPath(const QString &path) const
{
    QString cleaned = QDir(path).absolutePath();
    if (cleaned.endsWith('/')) {
        cleaned.chop(1);
    }
    QString name = cleaned.section('/', -1);
    return name.isEmpty() ? cleaned : name;
}

void FilePanel::newTab(const QString &path)
{
    QString tabPath = path;
    if (tabPath.isEmpty()) {
        tabPath = currentPath();
    }
    if (tabPath.isEmpty()) {
        tabPath = QDir::homePath();
    }

    FileTreeView *view = createTabView();
    int index = m_tabs->addTab(view, tabTitleForPath(tabPath));
    m_tabStates.append(TabState());
    m_tabs->setTabsClosable(m_tabs->count() > 1);
    m_tabs->setCurrentIndex(index);

    navigateCurrentTab(tabPath, false);
}

void FilePanel::closeCurrentTab()
{
    if (m_tabs->count() <= 1) {
        return;
    }
    onTabCloseRequested(m_tabs->currentIndex());
}

void FilePanel::onTabCloseRequested(int index)
{
    if (m_tabs->count() <= 1 || index < 0 || index >= m_tabs->count()) {
        return;
    }

    QWidget *widget = m_tabs->widget(index);
    m_tabs->removeTab(index);
    m_tabStates.remove(index);
    widget->deleteLater();

    m_tabs->setTabsClosable(m_tabs->count() > 1);
    onTabChanged(m_tabs->currentIndex());
}

void FilePanel::onTabChanged(int index)
{
    Q_UNUSED(index);
    updatePathEdit();
    updateDriveInfo();
    updateNavigationButtons();
    updateInfoLabel();
    emit navigationChanged();
}

void FilePanel::updateTabTitle(int index)
{
    FileTreeView *view = qobject_cast<FileTreeView*>(m_tabs->widget(index));
    if (view) {
        m_tabs->setTabText(index, tabTitleForPath(view->getRootPath()));
        m_tabs->setTabToolTip(index, QDir::toNativeSeparators(view->getRootPath()));
    }
}

void FilePanel::navigateTo(const QString &path, bool addToHistory)
{
    navigateCurrentTab(path, addToHistory);
}

void FilePanel::navigateCurrentTab(const QString &path, bool addToHistory)
{
    QFileInfo pathInfo(path);
    if (!pathInfo.exists() || !pathInfo.isDir()) {
        return;
    }

    FileTreeView *view = currentView();
    int tabIndex = m_tabs->currentIndex();
    if (!view || tabIndex < 0 || tabIndex >= m_tabStates.size()) {
        return;
    }

    TabState &state = m_tabStates[tabIndex];
    QString cleanPath = pathInfo.absoluteFilePath();

    if (addToHistory) {
        QString current = view->getRootPath();
        if (!current.isEmpty() &&
            QDir(current).absolutePath() != QDir(cleanPath).absolutePath()) {
            state.backHistory.push(current);
            state.forwardHistory.clear();
        }
    }

    // setRootPath возвращает индекс корня — используем его напрямую,
    // model->index(path) может вернуть невалидный индекс при асинхронной загрузке
    QModelIndex sourceRoot = m_model->setRootPath(cleanPath);
    view->setRootIndex(m_proxy->mapFromSource(sourceRoot));

    updatePathEdit();
    updateTabTitle(tabIndex);
    updateDriveInfo();
    updateNavigationButtons();
    emit navigationChanged();
}

void FilePanel::goUp()
{
    QString path = currentPath();
    if (path.isEmpty()) {
        return;
    }
    QDir dir(path);
    if (dir.cdUp()) {
        navigateTo(dir.absolutePath());
    }
}

void FilePanel::goBack()
{
    int tabIndex = m_tabs->currentIndex();
    if (tabIndex < 0 || tabIndex >= m_tabStates.size()) {
        return;
    }
    TabState &state = m_tabStates[tabIndex];
    if (state.backHistory.isEmpty()) {
        return;
    }

    QString current = currentPath();
    if (!current.isEmpty()) {
        state.forwardHistory.push(current);
    }
    navigateCurrentTab(state.backHistory.pop(), false);
}

void FilePanel::goForward()
{
    int tabIndex = m_tabs->currentIndex();
    if (tabIndex < 0 || tabIndex >= m_tabStates.size()) {
        return;
    }
    TabState &state = m_tabStates[tabIndex];
    if (state.forwardHistory.isEmpty()) {
        return;
    }

    QString current = currentPath();
    if (!current.isEmpty()) {
        state.backHistory.push(current);
    }
    navigateCurrentTab(state.forwardHistory.pop(), false);
}

void FilePanel::updateNavigationButtons()
{
    int tabIndex = m_tabs->currentIndex();
    bool validTab = tabIndex >= 0 && tabIndex < m_tabStates.size();

    m_btnBack->setEnabled(validTab && !m_tabStates[tabIndex].backHistory.isEmpty());
    m_btnForward->setEnabled(validTab && !m_tabStates[tabIndex].forwardHistory.isEmpty());

    QString path = currentPath();
    QDir dir(path);
    m_btnUp->setEnabled(!path.isEmpty() && dir.cdUp());
}

void FilePanel::updatePathEdit()
{
    m_pathEdit->setText(QDir::toNativeSeparators(currentPath()));
}

void FilePanel::onPathEditReturnPressed()
{
    QString path = QDir::fromNativeSeparators(m_pathEdit->text().trimmed());

    QFileInfo info(path);
    if (info.exists() && info.isDir()) {
        navigateTo(path);
        focusView();
    } else {
        QMessageBox::warning(this, "Ошибка",
            "Путь не существует или не является папкой:\n" + path);
        updatePathEdit();
    }
}

void FilePanel::onFilterChanged(const QString &text)
{
    m_proxy->setNameFilter(text);
    updateInfoLabel();
}

void FilePanel::onDriveChanged(int index)
{
    QString path = m_driveCombo->itemData(index).toString();
    if (path.isEmpty()) {
        return;
    }

    int tabIndex = m_tabs->currentIndex();
    if (tabIndex >= 0 && tabIndex < m_tabStates.size()) {
        m_tabStates[tabIndex].backHistory.clear();
        m_tabStates[tabIndex].forwardHistory.clear();
    }

    navigateCurrentTab(path, false);
}

void FilePanel::updateDriveInfo()
{
    QString path = currentPath();
    if (path.isEmpty()) {
        m_driveInfoLabel->setText("Информация о диске");
        return;
    }

    QStorageInfo storage(path);
    QString info = QString("%1 | Всего: %2 | Свободно: %3 | Занято: %4")
        .arg(storage.displayName().isEmpty() ? storage.rootPath() : storage.displayName())
        .arg(FileUtils::formatSize(storage.bytesTotal()))
        .arg(FileUtils::formatSize(storage.bytesAvailable()))
        .arg(FileUtils::formatSize(storage.bytesTotal() - storage.bytesAvailable()));
    m_driveInfoLabel->setText(info);
}

void FilePanel::onSelectionChanged()
{
    updateInfoLabel();
}

void FilePanel::updateInfoLabel()
{
    QStringList paths = selectedPaths();

    if (paths.isEmpty()) {
        m_statusLabel->setText("Нет выбора");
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
                .arg(FileUtils::formatSize(info.size()))
                .arg(FileUtils::formatDateTime(info.lastModified()));
        }
        m_statusLabel->setText(text);
    } else {
        qint64 totalSize = 0;
        for (const QString &path : paths) {
            QFileInfo info(path);
            if (info.isFile()) {
                totalSize += info.size();
            }
        }
        m_statusLabel->setText(QString("Выбрано: %1 | Размер: %2")
            .arg(paths.size())
            .arg(FileUtils::formatSize(totalSize)));
    }
}

void FilePanel::refresh()
{
    QString path = currentPath();
    if (path.isEmpty()) {
        return;
    }
    // Сброс корня модели заставляет её перечитать каталог
    m_model->setRootPath("");
    navigateCurrentTab(path, false);
}

void FilePanel::setShowHidden(bool show)
{
    m_showHidden = show;

    QDir::Filters filters = m_model->filter();
    if (show) {
        filters |= QDir::Hidden;
    } else {
        filters &= ~QDir::Hidden;
    }
    m_model->setFilter(filters);
}

void FilePanel::selectFile(const QString &path)
{
    QFileInfo info(path);
    if (!info.exists()) {
        return;
    }

    navigateTo(info.absolutePath());

    // Модель загружается асинхронно — пробуем выделить сразу и с задержкой
    auto trySelect = [this, path]() {
        FileTreeView *view = currentView();
        if (!view) {
            return;
        }
        QModelIndex sourceIndex = m_model->index(path);
        if (sourceIndex.isValid()) {
            QModelIndex proxyIndex = m_proxy->mapFromSource(sourceIndex);
            if (proxyIndex.isValid()) {
                view->setCurrentIndex(proxyIndex);
                view->selectionModel()->select(proxyIndex,
                    QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                view->scrollTo(proxyIndex);
            }
        }
    };

    trySelect();
    QTimer::singleShot(300, this, trySelect);
}

void FilePanel::syncDriveComboToPath()
{
    QString path = currentPath();
    if (path.isEmpty()) {
        return;
    }

    QString bestRoot;
    int bestIndex = -1;
    for (int i = 0; i < m_driveCombo->count(); ++i) {
        QString root = m_driveCombo->itemData(i).toString();
        if (path.startsWith(root, Qt::CaseInsensitive) && root.length() > bestRoot.length()) {
            bestRoot = root;
            bestIndex = i;
        }
    }

    if (bestIndex >= 0) {
        m_driveCombo->blockSignals(true);
        m_driveCombo->setCurrentIndex(bestIndex);
        m_driveCombo->blockSignals(false);
    }
}

void FilePanel::focusView()
{
    FileTreeView *view = currentView();
    if (view) {
        view->setFocus();
    }
}
