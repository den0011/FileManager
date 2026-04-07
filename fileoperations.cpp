#include "fileoperations.h"
#include <QElapsedTimer>
#include <QDateTime>

// FileOperation - Базовый класс
FileOperation::FileOperation(QObject *parent)
    : QObject(parent)
    , m_cancelled(false)
    , m_paused(false)
    , m_totalSize(0)
    , m_processedSize(0)
{
}

FileOperation::~FileOperation()
{
}

void FileOperation::cancel()
{
    m_cancelled = true;
}

void FileOperation::pause()
{
    m_paused = true;
}

void FileOperation::resume()
{
    m_paused = false;
}

void FileOperation::checkPause()
{
    while (m_paused && !m_cancelled) {
        QThread::msleep(100);
    }
}

qint64 FileOperation::calculateTotalSize(const QString &path)
{
    return FileUtils::calculateTotalSize(path, &m_cancelled);
}

void FileOperation::buildTaskQueue(const QString &source, const QString &destBase, QQueue<FileTask> &queue)
{
    if (m_cancelled) {
        return;
    }

    QFileInfo sourceInfo(source);

    if (!sourceInfo.exists()) {
        return;
    }

    if (sourceInfo.isFile()) {
        FileTask task;
        task.sourcePath = source;
        task.destinationPath = destBase + QDir::separator() + sourceInfo.fileName();
        task.size = sourceInfo.size();
        task.isDirectory = false;
        queue.enqueue(task);
        return;
    }

    if (sourceInfo.isDir()) {
        FileTask dirTask;
        dirTask.sourcePath = source;
        dirTask.destinationPath = destBase + QDir::separator() + sourceInfo.fileName();
        dirTask.size = 0;
        dirTask.isDirectory = true;
        queue.enqueue(dirTask);

        QDir sourceDir(source);
        QFileInfoList entries = sourceDir.entryInfoList(
            QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
            QDir::Hidden | QDir::System
        );

        for (const QFileInfo &entry : entries) {
            if (m_cancelled) {
                break;
            }
            buildTaskQueue(entry.absoluteFilePath(),
                         dirTask.destinationPath,
                         queue);
        }
    }
}

// CopyOperation - Копирование
CopyOperation::CopyOperation(const QStringList &sources, const QString &destination,
                           ConflictResolution resolution, QObject *parent)
    : FileOperation(parent)
    , m_sources(sources)
    , m_destination(destination)
    , m_resolution(resolution)
    , m_startTime(0)
{
}

void CopyOperation::execute()
{
    emit statusChanged("Подсчет размера...");

    m_totalSize = 0;
    for (const QString &source : m_sources) {
        if (m_cancelled) {
            emit finished(false, "Отменено");
            return;
        }
        m_totalSize += calculateTotalSize(source);
    }

    if (m_totalSize == 0) {
        emit finished(true, "Нечего копировать");
        return;
    }

    emit statusChanged("Построение списка файлов...");

    QQueue<FileTask> taskQueue;
    for (const QString &source : m_sources) {
        if (m_cancelled) {
            emit finished(false, "Отменено");
            return;
        }

        QFileInfo sourceInfo(source);
        QString destPath = m_destination;

        QFileInfo destInfo(m_destination);
        if (destInfo.isDir()) {
            buildTaskQueue(source, m_destination, taskQueue);
        } else {
            FileTask task;
            task.sourcePath = source;
            task.destinationPath = m_destination;
            task.size = sourceInfo.size();
            task.isDirectory = sourceInfo.isDir();
            taskQueue.enqueue(task);
        }
    }

    emit statusChanged("Копирование файлов...");
    m_startTime = QDateTime::currentMSecsSinceEpoch();

    while (!taskQueue.isEmpty() && !m_cancelled) {
        checkPause();

        FileTask task = taskQueue.dequeue();

        if (!copyFile(task)) {
            emit finished(false, "Не удалось скопировать: " + task.sourcePath);
            return;
        }
    }

    if (m_cancelled) {
        emit finished(false, "Отменено пользователем");
    } else {
        emit finished(true, "Копирование завершено успешно");
    }
}

bool CopyOperation::copyFile(const FileTask &task)
{
    QFileInfo sourceInfo(task.sourcePath);

    if (task.isDirectory) {
        return createDirectory(task.destinationPath);
    }

    QString destPath = task.destinationPath;
    if (QFile::exists(destPath)) {
        destPath = handleConflict(destPath);
        if (destPath.isEmpty()) {
            m_processedSize += task.size;
            emit progressChanged(m_processedSize, m_totalSize);
            return true;
        }
    }

    QFileInfo destInfo(destPath);
    if (!createDirectory(destInfo.absolutePath())) {
        return false;
    }

    emit currentFileChanged(sourceInfo.fileName());

    return copyFileContents(task.sourcePath, destPath, task.size);
}

bool CopyOperation::copyFileContents(const QString &source, const QString &destination, qint64 fileSize)
{
    QFile sourceFile(source);
    QFile destFile(destination);

    if (!sourceFile.open(QIODevice::ReadOnly)) {
        return false;
    }

    if (!destFile.open(QIODevice::WriteOnly)) {
        sourceFile.close();
        return false;
    }

    const qint64 bufferSize = 1024 * 1024;
    qint64 copied = 0;
    qint64 lastUpdate = 0;
    qint64 lastSpeedUpdate = QDateTime::currentMSecsSinceEpoch();

    while (!sourceFile.atEnd() && !m_cancelled) {
        checkPause();

        QByteArray buffer = sourceFile.read(bufferSize);
        qint64 written = destFile.write(buffer);

        if (written == -1) {
            sourceFile.close();
            destFile.close();
            return false;
        }

        copied += written;
        m_processedSize += written;

        if (m_processedSize - lastUpdate > 100 * 1024) {
            emit progressChanged(m_processedSize, m_totalSize);
            lastUpdate = m_processedSize;
        }

        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        if (currentTime - lastSpeedUpdate > 1000) {
            qint64 elapsed = currentTime - m_startTime;
            if (elapsed > 0) {
                double speed = (m_processedSize * 1000.0) / elapsed;
                emit speedChanged(speed);
            }
            lastSpeedUpdate = currentTime;
        }
    }

    QFile::Permissions sourcePerms = sourceFile.permissions();
    sourceFile.close();
    destFile.close();

    QFile(destination).setPermissions(sourcePerms);

    emit progressChanged(m_processedSize, m_totalSize);

    return !m_cancelled;
}

QString CopyOperation::handleConflict(const QString &destinationPath)
{
    switch (m_resolution) {
        case ConflictResolution::Skip:
            return QString();

        case ConflictResolution::Overwrite:
            QFile::remove(destinationPath);
            return destinationPath;

        case ConflictResolution::Rename: {
            QFileInfo info(destinationPath);
            return FileUtils::generateUniqueFileName(
                info.absolutePath(),
                info.completeBaseName(),
                info.suffix()
            );
        }

        case ConflictResolution::Ask:
            emit conflictDetected(destinationPath, destinationPath);
            return destinationPath;
    }

    return destinationPath;
}

bool CopyOperation::createDirectory(const QString &path)
{
    QDir dir;
    return dir.mkpath(path);
}

// MoveOperation - Перемещение
MoveOperation::MoveOperation(const QStringList &sources, const QString &destination,
                           ConflictResolution resolution, QObject *parent)
    : FileOperation(parent)
    , m_sources(sources)
    , m_destination(destination)
    , m_resolution(resolution)
{
}

void MoveOperation::execute()
{
    emit statusChanged("Перемещение файлов...");

    int successCount = 0;
    for (const QString &source : m_sources) {
        if (m_cancelled) {
            emit finished(false, QString("Отменено. Перемещено %1 из %2 элементов")
                        .arg(successCount).arg(m_sources.size()));
            return;
        }

        checkPause();

        QFileInfo sourceInfo(source);
        QString destPath = m_destination;

        QFileInfo destInfo(m_destination);
        if (destInfo.isDir()) {
            destPath = m_destination + QDir::separator() + sourceInfo.fileName();
        }

        emit currentFileChanged(sourceInfo.fileName());

        if (moveItem(source, destPath)) {
            successCount++;
        } else {
            emit finished(false, "Не удалось переместить: " + source);
            return;
        }

        emit progressChanged(successCount, m_sources.size());
    }

    emit finished(true, QString("Перемещено %1 элементов успешно").arg(successCount));
}

bool MoveOperation::moveItem(const QString &source, const QString &destination)
{
    QFileInfo sourceInfo(source);

    QString destPath = destination;
    if (QFile::exists(destPath)) {
        destPath = handleConflict(destPath);
        if (destPath.isEmpty()) {
            return true;
        }
    }

    if (FileUtils::isAncestor(source, destPath)) {
        return false;
    }

    if (sourceInfo.isFile()) {
        return moveFile(source, destPath);
    } else if (sourceInfo.isDir()) {
        return moveDirectory(source, destPath);
    }

    return false;
}

bool MoveOperation::moveFile(const QString &source, const QString &destination)
{
    if (QFile::rename(source, destination)) {
        return true;
    }

    QFile sourceFile(source);
    if (!QFile::copy(source, destination)) {
        return false;
    }

    QFile destFile(destination);
    destFile.setPermissions(sourceFile.permissions());

    return QFile::remove(source);
}

bool MoveOperation::moveDirectory(const QString &source, const QString &destination)
{
    QDir dir;
    if (dir.rename(source, destination)) {
        return true;
    }

    if (!dir.mkpath(destination)) {
        return false;
    }

    QDir sourceDir(source);
    QFileInfoList entries = sourceDir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
        QDir::Hidden | QDir::System
    );

    for (const QFileInfo &entry : entries) {
        if (m_cancelled) {
            return false;
        }

        QString sourcePath = entry.absoluteFilePath();
        QString destPath = destination + QDir::separator() + entry.fileName();

        if (!moveItem(sourcePath, destPath)) {
            return false;
        }
    }

    return sourceDir.rmdir(source);
}

QString MoveOperation::handleConflict(const QString &destinationPath)
{
    switch (m_resolution) {
        case ConflictResolution::Skip:
            return QString();

        case ConflictResolution::Overwrite:
            QFile::remove(destinationPath);
            return destinationPath;

        case ConflictResolution::Rename: {
            QFileInfo info(destinationPath);
            return FileUtils::generateUniqueFileName(
                info.absolutePath(),
                info.completeBaseName(),
                info.suffix()
            );
        }

        case ConflictResolution::Ask:
            emit conflictDetected(destinationPath, destinationPath);
            return destinationPath;
    }

    return destinationPath;
}

// DeleteOperation - Удаление
DeleteOperation::DeleteOperation(const QStringList &paths, QObject *parent)
    : FileOperation(parent)
    , m_paths(paths)
{
}

void DeleteOperation::execute()
{
    emit statusChanged("Удаление элементов...");

    int successCount = 0;
    for (const QString &path : m_paths) {
        if (m_cancelled) {
            emit finished(false, QString("Отменено. Удалено %1 из %2 элементов")
                        .arg(successCount).arg(m_paths.size()));
            return;
        }

        checkPause();

        QFileInfo info(path);
        emit currentFileChanged(info.fileName());

        if (deleteItem(path)) {
            successCount++;
        } else {
            emit finished(false, "Не удалось удалить: " + path);
            return;
        }

        emit progressChanged(successCount, m_paths.size());
    }

    emit finished(true, QString("Удалено %1 элементов успешно").arg(successCount));
}

bool DeleteOperation::deleteItem(const QString &path)
{
    QFileInfo info(path);

    if (info.isFile()) {
        return deleteFile(path);
    } else if (info.isDir()) {
        return deleteDirectory(path);
    }

    return false;
}

bool DeleteOperation::deleteFile(const QString &path)
{
    return QFile::remove(path);
}

bool DeleteOperation::deleteDirectory(const QString &path)
{
    QDir dir(path);

    QFileInfoList entries = dir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
        QDir::Hidden | QDir::System
    );

    for (const QFileInfo &entry : entries) {
        if (m_cancelled) {
            return false;
        }

        checkPause();

        if (!deleteItem(entry.absoluteFilePath())) {
            return false;
        }
    }

    return dir.rmdir(path);
}

// FileOperationWorker - Worker thread
FileOperationWorker::FileOperationWorker(FileOperation *operation, QObject *parent)
    : QThread(parent)
    , m_operation(operation)
{
    m_operation->moveToThread(this);

    connect(m_operation, &FileOperation::progressChanged,
            this, &FileOperationWorker::progressChanged);
    connect(m_operation, &FileOperation::currentFileChanged,
            this, &FileOperationWorker::currentFileChanged);
    connect(m_operation, &FileOperation::statusChanged,
            this, &FileOperationWorker::statusChanged);
    connect(m_operation, &FileOperation::finished,
            this, &FileOperationWorker::finished);
    connect(m_operation, &FileOperation::speedChanged,
            this, &FileOperationWorker::speedChanged);
    connect(m_operation, &FileOperation::conflictDetected,
            this, &FileOperationWorker::conflictDetected);
}

FileOperationWorker::~FileOperationWorker()
{
    if (m_operation) {
        m_operation->deleteLater();
    }
}

void FileOperationWorker::cancel()
{
    if (m_operation) {
        m_operation->cancel();
    }
}

void FileOperationWorker::pause()
{
    if (m_operation) {
        m_operation->pause();
    }
}

void FileOperationWorker::resume()
{
    if (m_operation) {
        m_operation->resume();
    }
}

void FileOperationWorker::run()
{
    if (CopyOperation *copyOp = qobject_cast<CopyOperation*>(m_operation)) {
        copyOp->execute();
    } else if (MoveOperation *moveOp = qobject_cast<MoveOperation*>(m_operation)) {
        moveOp->execute();
    } else if (DeleteOperation *deleteOp = qobject_cast<DeleteOperation*>(m_operation)) {
        deleteOp->execute();
    }
}
