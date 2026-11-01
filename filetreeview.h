#ifndef FILETREEVIEW_H
#define FILETREEVIEW_H

#include <QTreeView>
#include <QFileSystemModel>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMenu>
#include <QApplication>

class FileTreeView : public QTreeView
{
    Q_OBJECT

public:
    explicit FileTreeView(QWidget *parent = nullptr);

    QStringList getSelectedPaths() const;
    QString getCurrentPath() const;
    QString getPathAtPosition(const QPoint &pos) const;
    QString getRootPath() const;

signals:
    void filesDropped(const QStringList &sources, const QString &destination, Qt::DropAction action);
    void deleteRequested();
    void renameRequested();
    void copyRequested();       // Ctrl+C - в буфер
    void cutRequested();        // Ctrl+X - в буфер
    void pasteRequested();      // Ctrl+V - вставить из буфера
    void copyToRequested();     // Копировать в... (с диалогом выбора папки)
    void moveToRequested();     // Переместить в... (с диалогом выбора папки)
    void propertiesRequested();
    void newFolderRequested();
    void openRequested();
    void viewRequested();       // F3 - быстрый просмотр
    void navigateToDirectory(const QString &path);
    void goUpRequested();
    void focused();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    QStringList mimeTypes() const;
    Qt::DropActions supportedDropActions() const;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;

private:
    void showContextMenu(const QPoint &pos);
    QString filePathFromIndex(const QModelIndex &index) const;
};

#endif // FILETREEVIEW_H
