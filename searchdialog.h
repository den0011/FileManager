#ifndef SEARCHDIALOG_H
#define SEARCHDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QLabel>
#include <QThread>
#include <atomic>

// Рабочий объект поиска, выполняется в отдельном потоке
class SearchWorker : public QObject
{
    Q_OBJECT

public:
    SearchWorker();

public slots:
    void startSearch(const QString &rootPath, const QString &pattern,
                     bool recursive, bool caseSensitive);
    void cancel();

signals:
    void resultsFound(const QStringList &paths);
    void statusText(const QString &text);
    void finishedSearch(int totalFound);

private:
    bool matches(const QString &fileName) const;

    std::atomic<bool> m_cancelled;
    QStringList m_patterns;   // подготовленные маски
    bool m_caseSensitive;
};

class SearchDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SearchDialog(const QString &startPath, QWidget *parent = nullptr);
    ~SearchDialog();

signals:
    void goToFile(const QString &path);

private slots:
    void onStartStop();
    void onBrowse();
    void onResultsFound(const QStringList &paths);
    void onStatusText(const QString &text);
    void onFinishedSearch(int totalFound);
    void onResultActivated();
    void onOpenExternal();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void stopSearch();
    QString selectedResultPath() const;

    QLineEdit *m_patternEdit;
    QLineEdit *m_pathEdit;
    QCheckBox *m_recursiveCheck;
    QCheckBox *m_caseCheck;
    QPushButton *m_browseButton;
    QPushButton *m_startStopButton;
    QPushButton *m_goToButton;
    QPushButton *m_openButton;
    QPushButton *m_closeButton;
    QTreeWidget *m_resultsTree;
    QLabel *m_statusLabel;

    QThread *m_thread;
    SearchWorker *m_worker;
    bool m_searching;
    int m_foundCount;
};

#endif // SEARCHDIALOG_H
