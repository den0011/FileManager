#ifndef FILEPANEL_H
#define FILEPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTabWidget>
#include <QStack>
#include <QVector>
#include <QFileSystemModel>
#include <QStorageInfo>

#include "filetreeview.h"
#include "filesortproxymodel.h"

// Одна панель файлового менеджера: выбор диска, навигация, адресная строка,
// фильтр, вкладки со списками файлов, информационные строки.
class FilePanel : public QWidget
{
    Q_OBJECT

public:
    explicit FilePanel(QWidget *parent = nullptr);

    // Первичная инициализация: список дисков и первая вкладка
    void initialize(const QString &preferredDrive = QString());

    FileTreeView *currentView() const;
    QString currentPath() const;
    QStringList selectedPaths() const;

    void navigateTo(const QString &path, bool addToHistory = true);
    void goUp();
    void goBack();
    void goForward();

    void newTab(const QString &path = QString());
    void closeCurrentTab();
    int tabCount() const;

    void refresh();
    void setShowHidden(bool show);
    bool showHidden() const;

    // Перейти в папку файла и выделить его
    void selectFile(const QString &path);

    void focusView();
    void syncDriveComboToPath();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void activated(FilePanel *panel);
    void navigationChanged();

    // Ретранслированные сигналы текущего представления
    void filesDropped(const QStringList &sources, const QString &destination, Qt::DropAction action);
    void copyRequested();
    void cutRequested();
    void pasteRequested();
    void deleteRequested();
    void renameRequested();
    void newFolderRequested();
    void propertiesRequested();
    void openRequested();
    void viewRequested();
    void copyToRequested();
    void moveToRequested();

private slots:
    void onDriveChanged(int index);
    void onPathEditReturnPressed();
    void onFilterChanged(const QString &text);
    void onTabChanged(int index);
    void onTabCloseRequested(int index);
    void onSelectionChanged();
    void updateNavigationButtons();

private:
    FileTreeView *createTabView();
    void connectViewSignals(FileTreeView *view);
    void setupHeader(FileTreeView *view);
    void navigateCurrentTab(const QString &path, bool addToHistory);
    void updatePathEdit();
    void updateDriveInfo();
    void updateInfoLabel();
    void updateTabTitle(int index);
    QString tabTitleForPath(const QString &path) const;

    struct TabState {
        QStack<QString> backHistory;
        QStack<QString> forwardHistory;
    };

    QFileSystemModel *m_model;
    FileSortProxyModel *m_proxy;
    QVector<TabState> m_tabStates;

    QComboBox *m_driveCombo;
    QPushButton *m_btnBack;
    QPushButton *m_btnForward;
    QPushButton *m_btnUp;
    QLineEdit *m_pathEdit;
    QLineEdit *m_filterEdit;
    QTabWidget *m_tabs;
    QLabel *m_driveInfoLabel;
    QLabel *m_statusLabel;

    bool m_showHidden;
};

#endif // FILEPANEL_H
