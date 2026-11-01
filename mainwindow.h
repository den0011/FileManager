#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QClipboard>
#include <QMessageBox>
#include <QInputDialog>
#include <QMenu>
#include <QFileDialog>
#include <QDesktopServices>
#include <QProcess>
#include <QProgressDialog>
#include <QStandardPaths>

#include "filepanel.h"
#include "operationprogressdialog.h"
#include "filepropertydialog.h"
#include "fileoperations.h"
#include "conflictdialog.h"
#include "searchdialog.h"
#include "fileviewer.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onPanelActivated(FilePanel *panel);

    // Файловые операции
    void onFilesDropped(const QStringList &sources, const QString &destination, Qt::DropAction action);
    void onCopyRequested();
    void onCutRequested();
    void onPasteRequested();
    void onDeleteRequested();
    void onRenameRequested();
    void onNewFolderRequested();
    void onPropertiesRequested();
    void onOpenRequested();
    void onViewRequested();

    // Действия меню
    void onRefresh();
    void onToggleHiddenFiles();
    void onAbout();
    void onSelectAll();
    void onInvertSelection();
    void onSearch();
    void onNewTab();
    void onCloseTab();
    void onPackToZip();
    void onExtractArchive();

    // Навигация
    void onGoUp();
    void onGoBack();
    void onGoForward();

    // Действия панели инструментов
    void onCopyToOtherPanel();
    void onMoveToOtherPanel();
    void onSwapPanels();
    void onSyncPanels();

    // Диалог конфликтов из рабочего потока (BlockingQueuedConnection)
    void onConflictDetected(const QString &sourcePath, const QString &destinationPath);

private:
    Ui::MainWindow *ui;

    FilePanel *m_leftPanel;
    FilePanel *m_rightPanel;
    FilePanel *m_activePanel;

    // Буфер обмена
    QStringList m_clipboardPaths;
    bool m_clipboardIsCut;

    void initializeUI();
    void setupIcons();
    void setupConnections();
    void connectPanelSignals(FilePanel *panel);

    FilePanel *activePanel();
    FilePanel *inactivePanel();

    // Запуск фоновых операций
    void startCopyOperation(const QStringList &sources, const QString &destination);
    void startMoveOperation(const QStringList &sources, const QString &destination);
    void startDeleteOperation(const QStringList &paths);
    void runOperation(FileOperation *operation, const QString &title);

    // Архивация через системный tar (Windows 10+)
    bool isTarAvailable();
    void runTarCommand(const QStringList &args, const QString &description);

    // Подтверждение и запуск копирования/перемещения в выбранную папку
    void transferToFolder(const QStringList &sources, bool move);
};

#endif // MAINWINDOW_H
