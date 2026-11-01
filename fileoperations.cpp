#include "fileoperations.h"
#include <QElapsedTimer>
#include <QDateTime>

// FileOperation - Базовый класс
FileOperation::FileOperation(ConflictResolution resolution, QObject *parent)
    : QObject(parent)
    , m_cancelled(false)
    , m_paused(false)
    , m_resolution(static_cast<int>(resolution))
    , m_pendingResolution(static_cast<int>(ConflictResolution::Skip))
    , m_totalSize(0)
    , m_processedSize(0)
{
}

FileOperation::~FileOperation()
{
}

void FileOperation::cancel()
{
    m_cancelled.store(true);
}

void FileOperation::pause()
{
    m_paused.store(true);
}

void FileOperation::resume()
{
    m_paused.store(false);
}

void FileOperation::applyConflictResolution(ConflictResolution resolution, bool applyToAll)
{
    m_pendingResolution.store(static_cast<int>(resolution));
    if (applyToAll) {
        m_resolution.store(static_cast<int>(resolution));
    }
}

void FileOperation::checkPause()
{
    while (m_paused.load() && !m_cancelled.load()) {
        QThread::msleep(100);
    }
}

qint64 FileOperation::calculateTotalSize(const QString &path)
{
    return FileUtils::calculateTotalSize(path, &m_cancelled);
}

void FileOperation::buildTaskQueue(const QString &source, const QString &destBase, QQueue<FileTask> &queue)
{
    if (m_cancelled.load()) {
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
            if (m_cancelled.load()) {
                break;
            }
            buildTaskQueue(entry.absoluteFilePath(),
                         dirTask.destinationPath,
                         queue);
        }
    }
}

QString FileOperation::handleConflict(const QString &sourcePath, const QString &destinationPath)
{
    ConflictResolution resolution = static_cast<ConflictResolution>(m_resolution.load());

    if (resolution == ConflictResolution::Ask) {
        // Слот в GUI-потоке подключён через BlockingQueuedConnection и
        // обязательно вызовет applyConflictResolution() до возврата emit.
        emit conflictDetected(sourcePath, destinationPath);
        if (m_cancelled.load()) {
            return QString();
        }
        resolution = static_cast<ConflictResolution>(m_pendingResolution.load());
    }

    switch (resolution) {
        case ConflictResolution::Skip:
            return QString();

        case ConflictResolution::Overwrite: {
            QFileInfo destInfo(destinationPath);
            if (destInfo.isDir()) {
                QDir(destinationPath).removeRecursively();
            } else {
                QFile::setPermissions(destinationPath,
                    QFile::permissions(destinationPath) | QFile::WriteUser);
                QFile::remove(destinationPath);
            }
            return destinationPath;
        }

        case ConflictResolution::Rename: {
            QFileInfo info(destinationPath);
            return FileUtils::generateUniqueFileName(
                info.absolutePath(),
                info.completeBaseName(),
                info.suffix()
            );
        }

        case ConflictResolution::Ask:
            return QString();
    }

    return QString();
}

bool FileOperation::copyWithProgress(const QString &source, const QString &destination)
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
    qint64 lastUpdate = 0;
    qint64 lastSpeedUpdate = QDateTime::currentMSecsSinceEpoch();
    qint64 speedStartTime = lastSpeedUpdate;
    qint64 speedStartProcessed = m_processedSize;

    while (!sourceFile.atEnd() && !m_cancelled.load()) {
        checkPause();

        QByteArray buffer = sourceFile.read(bufferSize);
        if (buffer.isEmpty() && !sourceFile.atEnd()) {
            sourceFile.close();
            destFile.close();
            return false;
        }

        qint64 written = destFile.write(buffer);
        if (written == -1) {
            sourceFile.close();
            destFile.close();
            return false;
        }

        m_processedSize += written;

        if (m_processedSize - lastUpdate > 100 * 1024) {
            emit progressChanged(m_processedSize, m_totalSize);
            lastUpdate = m_processedSize;
        }

        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        if (currentTime - lastSpeedUpdate > 1000) {
            qint64 elapsed = currentTime - speedStartTime;
            if (elapsed > 0) {
                double speed = ((m_processedSize - speedStartProcessed) * 1000.0) / elapsed;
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

    return !m_cancelled.load();
}

bool FileOperation::createDirectory(const QString &path)
{
    QDir dir;
    return dir.mkpath(path);
}

// CopyOperation - Копирование
CopyOperation::CopyOperation(const QStringList &sources, const QString &destination,
                           ConflictResolution resolution, QObject *parent)
    : FileOperation(resolution, parent)
    , m_sources(sources)
    , m_destination(destination)
    , m_startTime(0)
{
}

void CopyOperation::execute()
{
    emit statusChanged("Подсчет размера...");

    m_totalSize = 0;
    for (const QString &source : m_sources) {
        if (m_cancelled.load()) {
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
        if (m_cancelled.load()) {
            emit finished(false, "Отменено");
            return;
        }

        QFileInfo sourceInfo(source);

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

    while (!taskQueue.isEmpty() && !m_cancelled.load()) {
        checkPause();

        FileTask task = taskQueue.dequeue();

        if (!copyFile(task)) {
            emit finished(false, "Не удалось скопировать: " + task.sourcePath);
            return;
        }
    }

    if (m_cancelled.load()) {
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
        destPath = handleConflict(task.sourcePath, destPath);
        if (destPath.isEmpty()) {
            m_processedSize += task.size;
            emit progressChanged(m_processedSize, m_totalSize);
            return !m_cancelled.load();
        }
    }

    QFileInfo destInfo(destPath);
    if (!createDirectory(destInfo.absolutePath())) {
        return false;
    }

    emit currentFileChanged(sourceInfo.fileName());

    return copyWithProgress(task.sourcePath, destPath);
}

// MoveOperation - Перемещение
MoveOperation::MoveOperation(const QStringList &sources, const QString &destination,
                           ConflictResolution resolution, QObject *parent)
    : FileOperation(resolution, parent)
    , m_sources(sources)
    , m_destination(destination)
{
}

void MoveOperation::execute()
{
    emit statusChanged("Подсчет размера...");

    m_totalSize = 0;
    for (const QString &source : m_sources) {
        if (m_cancelled.load()) {
            emit finished(false, "Отменено");
            return;
        }
        m_totalSize += calculateTotalSize(source);
    }

    if (m_totalSize == 0) {
        emit finished(true, "Нечего перемещать");
        return;
    }

    emit statusChanged("Перемещение файлов...");

    int successCount = 0;
    for (const QString &source : m_sources) {
        if (m_cancelled.load()) {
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

        emit progressChanged(m_processedSize, m_totalSize);
    }

    if (m_cancelled.load()) {
        emit finished(false, QString("Отменено. Перемещено %1 из %2 элементов")
                    .arg(successCount).arg(m_sources.size()));
    } else {
        emit finished(true, QString("Перемещено %1 элементов успешно").arg(successCount));
    }
}

bool MoveOperation::moveItem(const QString &source, const QString &destination)
{
    QFileInfo sourceInfo(source);

    QString destPath = destination;
    if (QFile::exists(destPath)) {
        destPath = handleConflict(source, destPath);
        if (destPath.isEmpty()) {
            m_processedSize += calculateTotalSize(source);
            emit progressChanged(m_processedSize, m_totalSize);
            return !m_cancelled.load();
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
    // Быстрое переименование в пределах одного тома
    if (QFile::rename(source, destination)) {
        m_processedSize += QFileInfo(destination).size();
        emit progressChanged(m_processedSize, m_totalSize);
        return true;
    }

    // Между дисками: копирование с прогрессом + удаление исходника
    emit currentFileChanged(QFileInfo(source).fileName());
    if (!copyWithProgress(source, destination)) {
        return false;
    }

    QFile::setPermissions(source, QFile::permissions(source) | QFile::WriteUser);
    return QFile::remove(source);
}

bool MoveOperation::moveDirectory(const QString &source, const QString &destination)
{
    QDir dir;
    if (dir.rename(source, destination)) {
        m_processedSize += calculateTotalSize(destination);
        emit progressChanged(m_processedSize, m_totalSize);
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
        if (m_cancelled.load()) {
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

// DeleteOperation - Удаление
DeleteOperation::DeleteOperation(const QStringList &paths, QObject *parent)
    : FileOperation(ConflictResolution::Skip, parent)
    , m_paths(paths)
    , m_totalItems(0)
    , m_processedItems(0)
{
}

void DeleteOperation::execute()
{
    emit statusChanged("Подсчет элементов...");

    m_totalItems = 0;
    for (const QString &path : m_paths) {
        if (m_cancelled.load()) {
            emit finished(false, "Отменено");
            return;
        }
        int files = 0, dirs = 0;
        FileUtils::countItems(path, files, dirs, &m_cancelled);
        m_totalItems += files + dirs;
    }

    if (m_totalItems == 0) {
        emit finished(true, "Нечего удалять");
        return;
    }

    emit statusChanged("Удаление элементов...");

    m_processedItems = 0;
    int successCount = 0;
    for (const QString &path : m_paths) {
        if (m_cancelled.load()) {
            emit finished(false, QString("Отменено. Удалено %1 из %2 элементов")
                        .arg(successCount).arg(m_paths.size()));
            return;
        }

        checkPause();

        if (deleteItem(path)) {
            successCount++;
        } else {
            emit finished(false, "Не удалось удалить: " + path);
            return;
        }
    }

    emit finished(true, QString("Удалено %1 элементов успешно").arg(successCount));
}

bool DeleteOperation::deleteItem(const QString &path)
{
    QFileInfo info(path);

    if (info.isFile() || info.isSymLink()) {
        return deleteFile(path);
    } else if (info.isDir()) {
        return deleteDirectory(path);
    }

    return false;
}

bool DeleteOperation::deleteFile(const QString &path)
{
    emit currentFileChanged(QFileInfo(path).fileName());

    if (!QFile::remove(path)) {
        // На Windows файлы «только для чтения» не удаляются — снимаем атрибут
        QFile::setPermissions(path, QFile::permissions(path) | QFile::WriteUser);
        if (!QFile::remove(path)) {
            return false;
        }
    }

    m_processedItems++;
    emit progressChanged(m_processedItems, m_totalItems);
    return true;
}

bool DeleteOperation::deleteDirectory(const QString &path)
{
    QDir dir(path);

    QFileInfoList entries = dir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
        QDir::Hidden | QDir::System
    );

    for (const QFileInfo &entry : entries) {
        if (m_cancelled.load()) {
            return false;
        }

        checkPause();

        if (!deleteItem(entry.absoluteFilePath())) {
            return false;
        }
    }

    if (!dir.rmdir(path)) {
        return false;
    }

    m_processedItems++;
    emit progressChanged(m_processedItems, m_totalItems);
    return true;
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
    if (isRunning()) {
        if (m_operation) {
            m_operation->cancel();
        }
        wait();
    }
    // Поток завершён — объект можно удалить напрямую
    delete m_operation;
    m_operation = nullptr;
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
