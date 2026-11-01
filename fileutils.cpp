#include "fileutils.h"
#include <QFileIconProvider>
#include <QDateTime>
#include <QRegularExpression>

QString FileUtils::formatSize(qint64 bytes)
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;
    const qint64 TB = GB * 1024;

    if (bytes >= TB) {
        return QString::number(bytes / (double)TB, 'f', 2) + " ТБ";
    } else if (bytes >= GB) {
        return QString::number(bytes / (double)GB, 'f', 2) + " ГБ";
    } else if (bytes >= MB) {
        return QString::number(bytes / (double)MB, 'f', 2) + " МБ";
    } else if (bytes >= KB) {
        return QString::number(bytes / (double)KB, 'f', 2) + " КБ";
    } else {
        return QString::number(bytes) + " Б";
    }
}

QString FileUtils::formatTime(qint64 seconds)
{
    if (seconds < 0) {
        return "--:--:--";
    }

    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(secs, 2, 10, QChar('0'));
    } else {
        return QString("%1:%2")
            .arg(minutes, 2, 10, QChar('0'))
            .arg(secs, 2, 10, QChar('0'));
    }
}

QString FileUtils::formatDateTime(const QDateTime &dateTime)
{
    if (!dateTime.isValid()) {
        return "Неизвестно";
    }
    return dateTime.toString("dd.MM.yyyy hh:mm:ss");
}

QIcon FileUtils::getFileIcon(const QString &filePath)
{
    static QFileIconProvider iconProvider;
    QFileInfo info(filePath);
    return iconProvider.icon(info);
}

bool FileUtils::isAncestor(const QString &ancestor, const QString &path)
{
    QString canonicalAncestor = QFileInfo(ancestor).canonicalFilePath();
    QString canonicalPath = QFileInfo(path).canonicalFilePath();

    if (canonicalAncestor.isEmpty() || canonicalPath.isEmpty()) {
        return false;
    }

    return canonicalPath.startsWith(canonicalAncestor + QDir::separator()) ||
           canonicalPath == canonicalAncestor;
}

qint64 FileUtils::calculateTotalSize(const QString &path, std::atomic<bool> *cancelled)
{
    if (cancelled && cancelled->load()) {
        return 0;
    }

    QFileInfo info(path);

    if (!info.exists()) {
        return 0;
    }

    if (info.isFile()) {
        return info.size();
    }

    if (info.isDir()) {
        qint64 totalSize = 0;
        QDir dir(path);

        QFileInfoList entries = dir.entryInfoList(
            QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
            QDir::Hidden | QDir::System
        );

        for (const QFileInfo &entry : entries) {
            if (cancelled && cancelled->load()) {
                break;
            }
            totalSize += calculateTotalSize(entry.absoluteFilePath(), cancelled);
        }

        return totalSize;
    }

    return 0;
}

void FileUtils::countItems(const QString &path, int &fileCount, int &dirCount, std::atomic<bool> *cancelled)
{
    if (cancelled && cancelled->load()) {
        return;
    }

    QFileInfo info(path);

    if (!info.exists()) {
        return;
    }

    if (info.isFile()) {
        fileCount++;
        return;
    }

    if (info.isDir()) {
        dirCount++;
        QDir dir(path);

        QFileInfoList entries = dir.entryInfoList(
            QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot |
            QDir::Hidden | QDir::System
        );

        for (const QFileInfo &entry : entries) {
            if (cancelled && cancelled->load()) {
                break;
            }
            countItems(entry.absoluteFilePath(), fileCount, dirCount, cancelled);
        }
    }
}

QString FileUtils::generateUniqueFileName(const QString &directory, const QString &baseName, const QString &extension)
{
    QString fileName = baseName;
    if (!extension.isEmpty()) {
        fileName += "." + extension;
    }

    QString fullPath = directory + QDir::separator() + fileName;

    if (!QFile::exists(fullPath)) {
        return fullPath;
    }

    int counter = 1;
    while (true) {
        QString newFileName = QString("%1 (%2)").arg(baseName).arg(counter);
        if (!extension.isEmpty()) {
            newFileName += "." + extension;
        }

        fullPath = directory + QDir::separator() + newFileName;

        if (!QFile::exists(fullPath)) {
            return fullPath;
        }

        counter++;
    }
}

bool FileUtils::isWritable(const QString &path)
{
    QFileInfo info(path);

    if (info.exists()) {
        return info.isWritable();
    }

    QDir dir = info.dir();
    return dir.exists() && QFileInfo(dir.absolutePath()).isWritable();
}

QString FileUtils::getFileExtension(const QString &fileName)
{
    QFileInfo info(fileName);
    return info.suffix();
}

QString FileUtils::getFileBaseName(const QString &fileName)
{
    QFileInfo info(fileName);
    return info.completeBaseName();
}

QString FileUtils::getFileTypeDescription(const QString &fileName)
{
    QString extension = getFileExtension(fileName).toLower();

    if (extension.isEmpty()) {
        return "Файл";
    }

    // Изображения
    if (extension == "jpg" || extension == "jpeg") return "Изображение JPEG";
    if (extension == "png") return "Изображение PNG";
    if (extension == "gif") return "Изображение GIF";
    if (extension == "bmp") return "Растровое изображение";
    if (extension == "svg") return "Изображение SVG";
    if (extension == "ico") return "Значок";

    // Документы
    if (extension == "txt") return "Текстовый документ";
    if (extension == "pdf") return "Документ PDF";
    if (extension == "doc" || extension == "docx") return "Документ Word";
    if (extension == "xls" || extension == "xlsx") return "Таблица Excel";
    if (extension == "ppt" || extension == "pptx") return "Презентация PowerPoint";

    // Архивы
    if (extension == "zip") return "Архив ZIP";
    if (extension == "rar") return "Архив RAR";
    if (extension == "7z") return "Архив 7-Zip";
    if (extension == "tar") return "Архив TAR";
    if (extension == "gz") return "Архив GZIP";

    // Видео
    if (extension == "mp4") return "Видео MP4";
    if (extension == "avi") return "Видео AVI";
    if (extension == "mkv") return "Видео MKV";
    if (extension == "mov") return "Видео QuickTime";
    if (extension == "wmv") return "Видео Windows Media";

    // Аудио
    if (extension == "mp3") return "Аудио MP3";
    if (extension == "wav") return "Аудио WAV";
    if (extension == "flac") return "Аудио FLAC";
    if (extension == "ogg") return "Аудио OGG";
    if (extension == "m4a") return "Аудио M4A";

    // Код
    if (extension == "cpp" || extension == "cc" || extension == "cxx") return "Исходный код C++";
    if (extension == "h" || extension == "hpp") return "Заголовок C++";
    if (extension == "c") return "Исходный код C";
    if (extension == "py") return "Скрипт Python";
    if (extension == "java") return "Исходный код Java";
    if (extension == "js") return "JavaScript";
    if (extension == "html" || extension == "htm") return "Документ HTML";
    if (extension == "css") return "Таблица стилей CSS";
    if (extension == "xml") return "Документ XML";
    if (extension == "json") return "Файл JSON";

    // Исполняемые
    if (extension == "exe") return "Приложение";
    if (extension == "dll") return "Библиотека DLL";
    if (extension == "so") return "Разделяемая библиотека";

    return "Файл " + extension.toUpper();
}

bool FileUtils::isValidFileName(const QString &fileName)
{
    if (fileName.isEmpty()) {
        return false;
    }

    static QRegularExpression invalidChars("[<>:\"/\\\\|?*]");
    if (invalidChars.match(fileName).hasMatch()) {
        return false;
    }

    static QStringList reservedNames = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };

    QString baseName = getFileBaseName(fileName).toUpper();
    if (reservedNames.contains(baseName)) {
        return false;
    }

    return true;
}

QString FileUtils::sanitizeFileName(const QString &fileName)
{
    QString result = fileName;

    static QRegularExpression invalidChars("[<>:\"/\\\\|?*]");
    result.replace(invalidChars, "_");

    result = result.trimmed();

    static QStringList reservedNames = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };

    QString baseName = getFileBaseName(result).toUpper();
    if (reservedNames.contains(baseName)) {
        result = "_" + result;
    }

    return result;
}
