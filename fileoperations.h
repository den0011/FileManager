#ifndef FILEOPERATIONS_H
#define FILEOPERATIONS_H

#include <QObject>
#include <QThread>
#include <QQueue>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <atomic>
#include "fileutils.h"

enum class OperationType {
    Copy,
    Move,
    Delete
};

enum class ConflictResolution {
    Skip,
    Overwrite,
    Rename,
    Ask
};

struct FileTask {
    QString sourcePath;
    QString destinationPath;
    qint64 size;
    bool isDirectory;
};

class FileOperation : public QObject
{
    Q_OBJECT

public:
    explicit FileOperation(ConflictResolution resolution = ConflictResolution::Ask,
                           QObject *parent = nullptr);
    virtual ~FileOperation();

    void cancel();
    void pause();
    void resume();

    // Вызывается из GUI-потока, когда пользователь выбрал решение в диалоге
    // конфликтов (рабочий поток в этот момент заблокирован на ожидании).
    void applyConflictResolution(ConflictResolution resolution, bool applyToAll);

    bool isCancelled() const { return m_cancelled.load(); }
    bool isPaused() const { return m_paused.load(); }

signals:
    void progressChanged(qint64 current, qint64 total);
    void currentFileChanged(const QString &fileName);
    void statusChanged(const QString &status);
    void finished(bool success, const QString &message);
    void speedChanged(double bytesPerSecond);
    void conflictDetected(const QString &sourcePath, const QString &destinationPath);

protected:
    std::atomic<bool> m_cancelled;
    std::atomic<bool> m_paused;
    std::atomic<int> m_resolution;         // ConflictResolution
    std::atomic<int> m_pendingResolution;  // результат диалога для Ask
    qint64 m_totalSize;
    qint64 m_processedSize;

    void checkPause();
    qint64 calculateTotalSize(const QString &path);
    void buildTaskQueue(const QString &source, const QString &destBase, QQueue<FileTask> &queue);
    QString handleConflict(const QString &sourcePath, const QString &destinationPath);
    bool copyWithProgress(const QString &source, const QString &destination);
    static bool createDirectory(const QString &path);
};

class CopyOperation : public FileOperation
{
    Q_OBJECT

public:
    explicit CopyOperation(const QStringList &sources, const QString &destination,
                          ConflictResolution resolution = ConflictResolution::Ask,
                          QObject *parent = nullptr);

    void execute();

private:
    QStringList m_sources;
    QString m_destination;
    qint64 m_startTime;

    bool copyFile(const FileTask &task);
};

class MoveOperation : public FileOperation
{
    Q_OBJECT

public:
    explicit MoveOperation(const QStringList &sources, const QString &destination,
                          ConflictResolution resolution = ConflictResolution::Ask,
                          QObject *parent = nullptr);

    void execute();

private:
    QStringList m_sources;
    QString m_destination;

    bool moveItem(const QString &source, const QString &destination);
    bool moveFile(const QString &source, const QString &destination);
    bool moveDirectory(const QString &source, const QString &destination);
};

class DeleteOperation : public FileOperation
{
    Q_OBJECT

public:
    explicit DeleteOperation(const QStringList &paths, QObject *parent = nullptr);

    void execute();

private:
    QStringList m_paths;
    int m_totalItems;
    int m_processedItems;

    bool deleteItem(const QString &path);
    bool deleteFile(const QString &path);
    bool deleteDirectory(const QString &path);
};

class FileOperationWorker : public QThread
{
    Q_OBJECT

public:
    explicit FileOperationWorker(FileOperation *operation, QObject *parent = nullptr);
    ~FileOperationWorker();

    void cancel();
    void pause();
    void resume();

signals:
    void progressChanged(qint64 current, qint64 total);
    void currentFileChanged(const QString &fileName);
    void statusChanged(const QString &status);
    void finished(bool success, const QString &message);
    void speedChanged(double bytesPerSecond);
    void conflictDetected(const QString &sourcePath, const QString &destinationPath);

protected:
    void run() override;

private:
    FileOperation *m_operation;
};

#endif // FILEOPERATIONS_H
