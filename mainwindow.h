#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileSystemModel>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QClipboard>
#include <QShortcut>
#include <QMessageBox>
#include <QInputDialog>
#include <QStorageInfo>
#include <QDesktopServices>
#include <QMenu>
#include <QStack>
#include <QFileDialog>

#include "filetreeview.h"
#include "operationprogressdialog.h"
#include "filepropertydialog.h"
#include "fileoperations.h"
#include "conflictdialog.h"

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
    // Выбор дисков
    void onLeftDriveChanged(int index);
    void onRightDriveChanged(int index);

    // Изменение выбора
    void onLeftSelectionChanged();
    void onRightSelectionChanged();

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

    // Навигация
    void onNavigateToDirectory(const QString &path);
    void onGoUp();
    void onGoBack();
    void onGoForward();
    void onLeftPathEditReturnPressed();
    void onRightPathEditReturnPressed();

    // Действия меню
    void onRefresh();
    void onToggleHiddenFiles();
    void onAbout();
    void onSelectAll();
    void onInvertSelection();

    // Действия панели инструментов
    void onCopyToOtherPanel();
    void onMoveToOtherPanel();
    void onSwapPanels();
    void onSyncPanels();

private:
    Ui::MainWindow *ui;

    // Модели
    QFileSystemModel *m_leftModel;
    QFileSystemModel *m_rightModel;

    // Буфер обмена
    QStringList m_clipboardPaths;
    bool m_clipboardIsCut;

    // История навигации
    QStack<QString> m_leftBackHistory;
    QStack<QString> m_leftForwardHistory;
    QStack<QString> m_rightBackHistory;
    QStack<QString> m_rightForwardHistory;

    // Вспомогательные методы
    void initializeUI();
    void setupUI();
    void setupConnections();
    void setupIcons();
    void loadDrives();
    void updateDriveInfo(const QString &path, bool isLeft);
    void updateInfoLabel(FileTreeView *treeView, QLabel *label);
    void updateNavigationButtons();
    FileTreeView* getActiveTreeView();
    FileTreeView* getInactiveTreeView();
    QString getOtherPanelPath();
    QFileSystemModel* getActiveModel();
    QFileSystemModel* getInactiveModel();
    bool isLeftPanel(FileTreeView *treeView);

    // Навигация
    void navigatePanel(FileTreeView *treeView, QFileSystemModel *model,
                       const QString &path, bool addToHistory = true);
    void updatePathEdit(bool isLeft, const QString &path);

    // Методы операций
    void startCopyOperation(const QStringList &sources, const QString &destination);
    void startMoveOperation(const QStringList &sources, const QString &destination);
    void startDeleteOperation(const QStringList &paths);

    // Помощники UI
    QString formatSize(qint64 bytes);
};

#endif // MAINWINDOW_H
