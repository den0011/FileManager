#include "filetreeview.h"
#include <QHeaderView>
#include <QFileInfo>
#include <QDesktopServices>
#include <QUrl>

FileTreeView::FileTreeView(QWidget *parent)
    : QTreeView(parent)
{
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    setDragDropMode(QAbstractItemView::DragDrop);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setContextMenuPolicy(Qt::DefaultContextMenu);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setSortingEnabled(true);
}

QStringList FileTreeView::getSelectedPaths() const
{
    QStringList paths;
    QModelIndexList indexes = selectionModel()->selectedRows();

    for (const QModelIndex &index : indexes) {
        QString path = model()->data(index, QFileSystemModel::FilePathRole).toString();
        if (!path.isEmpty()) {
            paths.append(path);
        }
    }

    return paths;
}

QString FileTreeView::getCurrentPath() const
{
    QModelIndex index = currentIndex();
    if (!index.isValid()) {
        return getRootPath();
    }

    QString path = model()->data(index, QFileSystemModel::FilePathRole).toString();
    QFileInfo info(path);

    return info.isDir() ? path : info.absolutePath();
}

QString FileTreeView::getRootPath() const
{
    QModelIndex rootIdx = rootIndex();
    return model()->data(rootIdx, QFileSystemModel::FilePathRole).toString();
}

QString FileTreeView::getPathAtPosition(const QPoint &pos) const
{
    QModelIndex index = indexAt(pos);
    if (index.isValid()) {
        QString path = model()->data(index, QFileSystemModel::FilePathRole).toString();
        QFileInfo info(path);
        return info.isDir() ? path : info.absolutePath();
    }

    return getCurrentPath();
}

void FileTreeView::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    } else {
        QTreeView::dragEnterEvent(event);
    }
}

void FileTreeView::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    } else {
        QTreeView::dragMoveEvent(event);
    }
}

void FileTreeView::dropEvent(QDropEvent *event)
{
    const QMimeData *mimeData = event->mimeData();

    if (!mimeData->hasUrls()) {
        QTreeView::dropEvent(event);
        return;
    }

    QString destinationPath = getPathAtPosition(event->pos());

    if (destinationPath.isEmpty()) {
        event->ignore();
        return;
    }

    QStringList sourcePaths;
    for (const QUrl &url : mimeData->urls()) {
        sourcePaths.append(url.toLocalFile());
    }

    if (sourcePaths.isEmpty()) {
        event->ignore();
        return;
    }

    emit filesDropped(sourcePaths, destinationPath, event->dropAction());
    event->acceptProposedAction();
}

QStringList FileTreeView::mimeTypes() const
{
    return QStringList() << "text/uri-list";
}

Qt::DropActions FileTreeView::supportedDropActions() const
{
    return Qt::CopyAction | Qt::MoveAction;
}

void FileTreeView::contextMenuEvent(QContextMenuEvent *event)
{
    showContextMenu(event->pos());
}

void FileTreeView::showContextMenu(const QPoint &pos)
{
    QMenu menu(this);
    menu.setStyleSheet("QMenu { padding: 4px; } QMenu::item { padding: 5px 25px 5px 25px; }");

    QStringList selectedPaths = getSelectedPaths();
    bool hasSelection = !selectedPaths.isEmpty();
    bool singleSelection = selectedPaths.size() == 1;

    // === Открыть ===
    if (singleSelection) {
        QFileInfo info(selectedPaths.first());
        if (info.isDir()) {
            menu.addAction(QIcon(":/icons/folder.png"), "Открыть папку", [this, selectedPaths]() {
                emit navigateToDirectory(selectedPaths.first());
            });
        } else {
            menu.addAction(QIcon(":/icons/file.png"), "Открыть", this, &FileTreeView::openRequested);
        }
        menu.addSeparator();
    }

    // === Операции с файлами (с диалогом выбора папки) ===
    if (hasSelection) {
        QAction *copyToAction = menu.addAction(QIcon(":/icons/copy.png"),
            "Копировать в...", this, &FileTreeView::copyToRequested);
        copyToAction->setShortcut(Qt::Key_F5);

        QAction *moveToAction = menu.addAction(QIcon(":/icons/cut.png"),
            "Переместить в...", this, &FileTreeView::moveToRequested);
        moveToAction->setShortcut(Qt::Key_F6);

        menu.addSeparator();
    }

    // === Создание ===
    menu.addAction(QIcon(":/icons/folder.png"), "Новая папка", this, &FileTreeView::newFolderRequested);
    menu.addSeparator();

    // === Буфер обмена ===
    QAction *cutAction = menu.addAction(QIcon(":/icons/cut.png"),
        "Вырезать (Ctrl+X)", this, &FileTreeView::cutRequested);
    QAction *copyAction = menu.addAction(QIcon(":/icons/copy.png"),
        "Копировать (Ctrl+C)", this, &FileTreeView::copyRequested);
    QAction *pasteAction = menu.addAction(QIcon(":/icons/paste.png"),
        "Вставить (Ctrl+V)", this, &FileTreeView::pasteRequested);

    cutAction->setEnabled(hasSelection);
    copyAction->setEnabled(hasSelection);
    Q_UNUSED(pasteAction);

    menu.addSeparator();

    // === Удаление / Переименование ===
    if (hasSelection) {
        QAction *deleteAction = menu.addAction(QIcon(":/icons/delete.png"),
            "Удалить", this, &FileTreeView::deleteRequested);
        deleteAction->setShortcut(QKeySequence::Delete);

        if (singleSelection) {
            QAction *renameAction = menu.addAction(
                "Переименовать", this, &FileTreeView::renameRequested);
            renameAction->setShortcut(Qt::Key_F2);
        }

        menu.addSeparator();

        // === Свойства ===
        menu.addAction("Свойства", this, &FileTreeView::propertiesRequested);
    }

    menu.exec(mapToGlobal(pos));
}

void FileTreeView::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
        case Qt::Key_Delete:
            emit deleteRequested();
            break;

        case Qt::Key_F2:
            emit renameRequested();
            break;

        case Qt::Key_Return:
        case Qt::Key_Enter: {
            QStringList paths = getSelectedPaths();
            if (paths.size() == 1) {
                QFileInfo info(paths.first());
                if (info.isDir()) {
                    emit navigateToDirectory(paths.first());
                } else {
                    emit openRequested();
                }
            }
            break;
        }

        case Qt::Key_Backspace:
            emit goUpRequested();
            break;

        default:
            QTreeView::keyPressEvent(event);
            break;
    }
}

void FileTreeView::mouseDoubleClickEvent(QMouseEvent *event)
{
    QModelIndex index = indexAt(event->pos());
    if (index.isValid()) {
        QString path = model()->data(index, QFileSystemModel::FilePathRole).toString();
        QFileInfo info(path);

        if (info.isDir()) {
            emit navigateToDirectory(path);
        } else if (info.isFile()) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        }
    } else {
        QTreeView::mouseDoubleClickEvent(event);
    }
}
