#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <QString>
#include <QStringList>
#include <QFileInfo>
#include <QDir>
#include <QIcon>
#include <QDateTime>
#include <atomic>

class FileUtils
{
public:
    static QString formatSize(qint64 bytes);
    static QString formatTime(qint64 seconds);
    static QString formatDateTime(const QDateTime &dateTime);
    static QIcon getFileIcon(const QString &filePath);
    static bool isAncestor(const QString &ancestor, const QString &path);
    static qint64 calculateTotalSize(const QString &path, std::atomic<bool> *cancelled = nullptr);
    static void countItems(const QString &path, int &fileCount, int &dirCount, std::atomic<bool> *cancelled = nullptr);
    static QString generateUniqueFileName(const QString &directory, const QString &baseName, const QString &extension);
    static bool isWritable(const QString &path);
    static QString getFileExtension(const QString &fileName);
    static QString getFileBaseName(const QString &fileName);
    static QString getFileTypeDescription(const QString &fileName);
    static bool isValidFileName(const QString &fileName);
    static QString sanitizeFileName(const QString &fileName);

private:
    FileUtils() = delete;
};

#endif // FILEUTILS_H
