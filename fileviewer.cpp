#include "fileviewer.h"
#include "fileutils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QScrollArea>
#include <QPixmap>
#include <QFile>
#include <QFileInfo>
#include <QDesktopServices>
#include <QUrl>
#include <QFontDatabase>
#include <QTextCodec>

// Максимальный объём данных, загружаемых в просмотрщик
static const qint64 MAX_VIEW_SIZE = 16 * 1024 * 1024;

FileViewer::FileViewer(const QString &filePath, QWidget *parent)
    : QDialog(parent)
{
    QFileInfo info(filePath);
    setWindowTitle("Просмотр: " + info.fileName());
    resize(800, 600);
    setModal(false);
    setAttribute(Qt::WA_DeleteOnClose);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *infoLabel = new QLabel(
        QString("%1 | %2 | %3")
            .arg(QDir::toNativeSeparators(filePath))
            .arg(FileUtils::formatSize(info.size()))
            .arg(FileUtils::formatDateTime(info.lastModified())), this);
    infoLabel->setStyleSheet("color: #555; font-size: 8pt;");
    mainLayout->addWidget(infoLabel);

    bool shown = loadAsImage(filePath);
    if (!shown) {
        loadAsTextOrHex(filePath);
    }

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    QPushButton *openExternalButton = new QPushButton("Открыть внешне", this);
    connect(openExternalButton, &QPushButton::clicked, this, [filePath]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
    });
    buttonLayout->addWidget(openExternalButton);

    QPushButton *closeButton = new QPushButton("Закрыть", this);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);
    buttonLayout->addWidget(closeButton);

    mainLayout->addLayout(buttonLayout);
}

bool FileViewer::loadAsImage(const QString &filePath)
{
    static const QStringList imageExtensions = {
        "png", "jpg", "jpeg", "bmp", "gif", "svg", "ico", "webp"
    };

    QString ext = QFileInfo(filePath).suffix().toLower();
    if (!imageExtensions.contains(ext)) {
        return false;
    }

    QPixmap pixmap(filePath);
    if (pixmap.isNull()) {
        return false;
    }

    QScrollArea *scrollArea = new QScrollArea(this);
    QLabel *imageLabel = new QLabel();
    imageLabel->setPixmap(pixmap);
    imageLabel->setAlignment(Qt::AlignCenter);
    scrollArea->setWidget(imageLabel);
    scrollArea->setWidgetResizable(true);

    static_cast<QVBoxLayout*>(layout())->insertWidget(1, scrollArea, 1);
    return true;
}

void FileViewer::loadAsTextOrHex(const QString &filePath)
{
    QPlainTextEdit *textEdit = new QPlainTextEdit(this);
    textEdit->setReadOnly(true);
    textEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        textEdit->setPlainText("Не удалось открыть файл:\n" + filePath);
    } else {
        QByteArray data = file.read(MAX_VIEW_SIZE);
        bool truncated = !file.atEnd();
        file.close();

        QString content;
        if (isProbablyBinary(data.left(8192))) {
            content = toHexDump(data.left(256 * 1024));
        } else {
            // Пробуем UTF-8, при неудаче — системную кодировку (Windows-1251)
            QTextCodec *utf8 = QTextCodec::codecForName("UTF-8");
            QTextCodec::ConverterState state;
            QString text = utf8->toUnicode(data.constData(), data.size(), &state);
            if (state.invalidChars > 0) {
                text = QString::fromLocal8Bit(data);
            }
            content = text;
        }

        if (truncated) {
            content.prepend(QString("[Показаны первые %1, файл больше]\n\n")
                            .arg(FileUtils::formatSize(MAX_VIEW_SIZE)));
        }
        textEdit->setPlainText(content);
    }

    static_cast<QVBoxLayout*>(layout())->insertWidget(1, textEdit, 1);
}

bool FileViewer::isProbablyBinary(const QByteArray &sample)
{
    if (sample.isEmpty()) {
        return false;
    }
    int suspicious = 0;
    for (char c : sample) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (uc == 0) {
            return true;
        }
        if (uc < 8 || (uc > 13 && uc < 32)) {
            suspicious++;
        }
    }
    return suspicious > sample.size() / 20;
}

QString FileViewer::toHexDump(const QByteArray &data)
{
    QString result;
    result.reserve(data.size() * 4);

    for (int offset = 0; offset < data.size(); offset += 16) {
        QByteArray line = data.mid(offset, 16);

        result += QString("%1  ").arg(offset, 8, 16, QChar('0'));

        QString hexPart;
        QString asciiPart;
        for (int i = 0; i < 16; ++i) {
            if (i < line.size()) {
                unsigned char uc = static_cast<unsigned char>(line[i]);
                hexPart += QString("%1 ").arg(uc, 2, 16, QChar('0'));
                asciiPart += (uc >= 32 && uc < 127) ? QChar(uc) : QChar('.');
            } else {
                hexPart += "   ";
            }
            if (i == 7) {
                hexPart += ' ';
            }
        }

        result += hexPart + " |" + asciiPart + "|\n";
    }

    return result;
}
