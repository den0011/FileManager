#include "searchdialog.h"
#include "fileutils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QDirIterator>
#include <QFileInfo>
#include <QRegularExpression>
#include <QDesktopServices>
#include <QUrl>
#include <QHeaderView>
#include <QCloseEvent>
#include <QDateTime>
#include <QElapsedTimer>

// ============================================================================
// SearchWorker
// ============================================================================

SearchWorker::SearchWorker()
    : m_cancelled(false)
    , m_caseSensitive(false)
{
}

void SearchWorker::cancel()
{
    m_cancelled.store(true);
}

bool SearchWorker::matches(const QString &fileName) const
{
    Qt::CaseSensitivity cs = m_caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;

    for (const QString &pattern : m_patterns) {
        if (pattern.contains('*') || pattern.contains('?')) {
            QRegularExpression re(
                QRegularExpression::wildcardToRegularExpression(pattern),
                m_caseSensitive ? QRegularExpression::NoPatternOption
                                : QRegularExpression::CaseInsensitiveOption);
            if (re.match(fileName).hasMatch()) {
                return true;
            }
        } else if (fileName.contains(pattern, cs)) {
            return true;
        }
    }
    return false;
}

void SearchWorker::startSearch(const QString &rootPath, const QString &pattern,
                               bool recursive, bool caseSensitive)
{
    m_cancelled.store(false);
    m_caseSensitive = caseSensitive;

    m_patterns.clear();
    QString raw = pattern.trimmed();
    if (raw.isEmpty()) {
        raw = "*";
    }
    // Поддержка нескольких масок через ; или ,
    for (const QString &part : raw.split(QRegularExpression("[;,]"), QString::SkipEmptyParts)) {
        QString p = part.trimmed();
        if (!p.isEmpty()) {
            m_patterns.append(p);
        }
    }
    if (m_patterns.isEmpty()) {
        m_patterns.append("*");
    }

    emit statusText("Поиск...");

    QDirIterator::IteratorFlags flags = QDirIterator::NoIteratorFlags;
    if (recursive) {
        flags |= QDirIterator::Subdirectories;
    }

    QDirIterator it(rootPath,
                    QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden,
                    flags);

    QStringList batch;
    int found = 0;
    QElapsedTimer batchTimer;
    batchTimer.start();

    while (it.hasNext() && !m_cancelled.load()) {
        QString path = it.next();

        if (matches(it.fileInfo().fileName())) {
            batch.append(path);
            found++;
        }

        if (batch.size() >= 100 || batchTimer.elapsed() > 200) {
            if (!batch.isEmpty()) {
                emit resultsFound(batch);
                batch.clear();
            }
            emit statusText(QString("Найдено: %1 | %2").arg(found).arg(path));
            batchTimer.restart();
        }
    }

    if (!batch.isEmpty()) {
        emit resultsFound(batch);
    }

    emit finishedSearch(found);
}

// ============================================================================
// SearchDialog
// ============================================================================

SearchDialog::SearchDialog(const QString &startPath, QWidget *parent)
    : QDialog(parent)
    , m_thread(nullptr)
    , m_worker(nullptr)
    , m_searching(false)
    , m_foundCount(0)
{
    setWindowTitle("Поиск файлов");
    setMinimumSize(700, 450);
    setModal(false);

    m_patternEdit = new QLineEdit(this);
    m_patternEdit->setPlaceholderText("Имя или маска, например: *.txt; *.md");

    m_pathEdit = new QLineEdit(startPath, this);
    m_browseButton = new QPushButton("Обзор...", this);

    m_recursiveCheck = new QCheckBox("Искать в подпапках", this);
    m_recursiveCheck->setChecked(true);
    m_caseCheck = new QCheckBox("Учитывать регистр", this);

    m_startStopButton = new QPushButton("Найти", this);
    m_startStopButton->setDefault(true);

    m_resultsTree = new QTreeWidget(this);
    m_resultsTree->setColumnCount(4);
    m_resultsTree->setHeaderLabels(QStringList() << "Имя" << "Папка" << "Размер" << "Изменён");
    m_resultsTree->setRootIsDecorated(false);
    m_resultsTree->setUniformRowHeights(true);
    m_resultsTree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_resultsTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_resultsTree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_resultsTree->header()->resizeSection(2, 90);
    m_resultsTree->header()->resizeSection(3, 140);

    m_statusLabel = new QLabel("Введите маску и нажмите «Найти»", this);

    m_goToButton = new QPushButton("Перейти к файлу", this);
    m_openButton = new QPushButton("Открыть", this);
    m_closeButton = new QPushButton("Закрыть", this);

    QFormLayout *formLayout = new QFormLayout();
    QHBoxLayout *pathLayout = new QHBoxLayout();
    pathLayout->addWidget(m_pathEdit, 1);
    pathLayout->addWidget(m_browseButton);
    formLayout->addRow("Маска:", m_patternEdit);
    formLayout->addRow("Папка:", pathLayout);

    QHBoxLayout *optionsLayout = new QHBoxLayout();
    optionsLayout->addWidget(m_recursiveCheck);
    optionsLayout->addWidget(m_caseCheck);
    optionsLayout->addStretch();
    optionsLayout->addWidget(m_startStopButton);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(m_statusLabel, 1);
    buttonLayout->addWidget(m_goToButton);
    buttonLayout->addWidget(m_openButton);
    buttonLayout->addWidget(m_closeButton);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(formLayout);
    mainLayout->addLayout(optionsLayout);
    mainLayout->addWidget(m_resultsTree, 1);
    mainLayout->addLayout(buttonLayout);

    connect(m_browseButton, &QPushButton::clicked, this, &SearchDialog::onBrowse);
    connect(m_startStopButton, &QPushButton::clicked, this, &SearchDialog::onStartStop);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::close);
    connect(m_goToButton, &QPushButton::clicked, this, &SearchDialog::onResultActivated);
    connect(m_openButton, &QPushButton::clicked, this, &SearchDialog::onOpenExternal);
    connect(m_resultsTree, &QTreeWidget::itemDoubleClicked,
            this, [this](QTreeWidgetItem *, int) { onResultActivated(); });
    connect(m_patternEdit, &QLineEdit::returnPressed, this, &SearchDialog::onStartStop);

    m_patternEdit->setFocus();
}

SearchDialog::~SearchDialog()
{
    stopSearch();
}

void SearchDialog::closeEvent(QCloseEvent *event)
{
    stopSearch();
    QDialog::closeEvent(event);
}

void SearchDialog::stopSearch()
{
    if (m_worker) {
        m_worker->cancel();
    }
    if (m_thread) {
        m_thread->quit();
        m_thread->wait(3000);
        delete m_thread;
        m_thread = nullptr;
        m_worker = nullptr;
    }
    m_searching = false;
    m_startStopButton->setText("Найти");
}

void SearchDialog::onBrowse()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Папка для поиска",
                                                    m_pathEdit->text());
    if (!dir.isEmpty()) {
        m_pathEdit->setText(dir);
    }
}

void SearchDialog::onStartStop()
{
    if (m_searching) {
        stopSearch();
        m_statusLabel->setText(QString("Поиск остановлен. Найдено: %1").arg(m_foundCount));
        return;
    }

    QString rootPath = QDir::fromNativeSeparators(m_pathEdit->text().trimmed());
    if (rootPath.isEmpty() || !QFileInfo(rootPath).isDir()) {
        m_statusLabel->setText("Укажите существующую папку для поиска");
        return;
    }

    stopSearch();

    m_resultsTree->clear();
    m_foundCount = 0;

    m_thread = new QThread();
    m_worker = new SearchWorker();
    m_worker->moveToThread(m_thread);

    connect(m_thread, &QThread::started, this, [this, rootPath]() {
        m_worker->startSearch(rootPath, m_patternEdit->text(),
                              m_recursiveCheck->isChecked(),
                              m_caseCheck->isChecked());
    });
    connect(m_worker, &SearchWorker::resultsFound, this, &SearchDialog::onResultsFound);
    connect(m_worker, &SearchWorker::statusText, this, &SearchDialog::onStatusText);
    connect(m_worker, &SearchWorker::finishedSearch, this, &SearchDialog::onFinishedSearch);

    m_thread->start();
    m_searching = true;
    m_startStopButton->setText("Остановить");
}

void SearchDialog::onResultsFound(const QStringList &paths)
{
    for (const QString &path : paths) {
        QFileInfo info(path);
        QTreeWidgetItem *item = new QTreeWidgetItem(m_resultsTree);
        item->setText(0, info.fileName());
        item->setText(1, QDir::toNativeSeparators(info.absolutePath()));
        item->setText(2, info.isDir() ? "<папка>" : FileUtils::formatSize(info.size()));
        item->setText(3, FileUtils::formatDateTime(info.lastModified()));
        item->setData(0, Qt::UserRole, path);
        item->setToolTip(0, QDir::toNativeSeparators(path));
    }
    m_foundCount += paths.size();
}

void SearchDialog::onStatusText(const QString &text)
{
    m_statusLabel->setText(text);
}

void SearchDialog::onFinishedSearch(int totalFound)
{
    m_statusLabel->setText(QString("Поиск завершён. Найдено: %1").arg(totalFound));
    stopSearch();
}

QString SearchDialog::selectedResultPath() const
{
    QTreeWidgetItem *item = m_resultsTree->currentItem();
    return item ? item->data(0, Qt::UserRole).toString() : QString();
}

void SearchDialog::onResultActivated()
{
    QString path = selectedResultPath();
    if (!path.isEmpty()) {
        emit goToFile(path);
    }
}

void SearchDialog::onOpenExternal()
{
    QString path = selectedResultPath();
    if (!path.isEmpty()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    }
}
