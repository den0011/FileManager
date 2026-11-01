#ifndef FILEVIEWER_H
#define FILEVIEWER_H

#include <QDialog>
#include <QString>

// Быстрый просмотр файла (F3): изображения, текст, hex-дамп для бинарных
class FileViewer : public QDialog
{
    Q_OBJECT

public:
    explicit FileViewer(const QString &filePath, QWidget *parent = nullptr);

private:
    bool loadAsImage(const QString &filePath);
    void loadAsTextOrHex(const QString &filePath);

    static bool isProbablyBinary(const QByteArray &sample);
    static QString toHexDump(const QByteArray &data);
};

#endif // FILEVIEWER_H
