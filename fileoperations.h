#ifndef FILEOPERATIONS_H
#define FILEOPERATIONS_H

#include <QObject>
#include <QThread>
#include <QQueue>
#include <QFileInfo>
#include <QDir>
#include <QFile>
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
    explicit FileOperation(QObject *parent = nullptr);
    virtual ~FileOperation();

    void cancel();
    void pause();
    void resume();

    bool isCancelled() const { return m_cancelled; }
    bool isPaused() const { return m_paused; }

signals:
    void progressChanged(qint64 current, qint64 total);
    void currentFileChanged(const QString &fileName);
    void statusChanged(const QString &status);
    void finished(bool success, const QString &message);
    void speedChanged(double bytesPerSecond);
    void conflictDetected(const QString &sourcePath, const QString &destinationPath);

protected:
    bool m_cancelled;
    bool m_paused;
    qint64 m_totalSize;
    qint64 m_processedSize;

    void checkPause();
    qint64 calculateTotalSize(const QString &path);
    void buildTaskQueue(const QString &source, const QString &destBase, QQueue<FileTask> &queue);
};

class CopyOperation : public FileOperation
{
    Q_OBJECT

public:
    explicit CopyOperation(const QStringList &sources, const QString &destination,
                          ConflictResolution resolution = ConflictResolution::Rename,
                          QObject *parent = nullptr);

    void execute();

private:
    QStringList m_sources;
    QString m_destination;
    ConflictResolution m_resolution;
    qint64 m_startTime;

    bool copyFile(const FileTask &task);
    bool copyFileContents(const QString &source, const QString &destination, qint64 fileSize);
    QString handleConflict(const QString &destinationPath);
    bool createDirectory(const QString &path);
};

class MoveOperation : public FileOperation
{
    Q_OBJECT

public:
    explicit MoveOperation(const QStringList &sources, const QString &destination,
                          ConflictResolution resolution = ConflictResolution::Rename,
                          QObject *parent = nullptr);

    void execute();

private:
    QStringList m_sources;
    QString m_destination;
    ConflictResolution m_resolution;

    bool moveItem(const QString &source, const QString &destination);
    bool moveFile(const QString &source, const QString &destination);
    bool moveDirectory(const QString &source, const QString &destination);
    QString handleConflict(const QString &destinationPath);
};

class DeleteOperation : public FileOperation
{
    Q_OBJECT

public:
    explicit DeleteOperation(const QStringList &paths, QObject *parent = nullptr);

    void execute();

private:
    QStringList m_paths;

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
