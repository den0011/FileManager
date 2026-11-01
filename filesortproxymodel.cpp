#include "filesortproxymodel.h"
#include <QFileSystemModel>
#include <QFileInfo>
#include <QDateTime>

FileSortProxyModel::FileSortProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setDynamicSortFilter(true);
}

void FileSortProxyModel::setNameFilter(const QString &filter)
{
    m_filterText = filter.trimmed();

    if (m_filterText.isEmpty()) {
        m_filterRe = QRegularExpression();
    } else if (m_filterText.contains('*') || m_filterText.contains('?')) {
        m_filterRe = QRegularExpression(
            QRegularExpression::wildcardToRegularExpression(m_filterText),
            QRegularExpression::CaseInsensitiveOption);
    } else {
        m_filterRe = QRegularExpression(
            QRegularExpression::escape(m_filterText),
            QRegularExpression::CaseInsensitiveOption);
    }

    invalidateFilter();
}

bool FileSortProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_filterText.isEmpty()) {
        return true;
    }

    QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!index.isValid()) {
        return false;
    }

    QString name = sourceModel()->data(index, QFileSystemModel::FileNameRole).toString();
    return m_filterRe.match(name).hasMatch();
}

bool FileSortProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    QFileSystemModel *fsModel = qobject_cast<QFileSystemModel*>(sourceModel());
    if (!fsModel) {
        return QSortFilterProxyModel::lessThan(left, right);
    }

    QFileInfo leftInfo = fsModel->fileInfo(left);
    QFileInfo rightInfo = fsModel->fileInfo(right);

    // Папки всегда выше файлов, независимо от направления сортировки
    bool leftIsDir = leftInfo.isDir();
    bool rightIsDir = rightInfo.isDir();
    if (leftIsDir != rightIsDir) {
        return leftIsDir;
    }

    switch (left.column()) {
    case 0: // Имя
        return m_collator.compare(leftInfo.fileName(), rightInfo.fileName()) < 0;
    case 1: // Размер
        return leftInfo.size() < rightInfo.size();
    case 2: // Тип
        return m_collator.compare(leftInfo.suffix(), rightInfo.suffix()) < 0;
    case 3: // Дата изменения
        return leftInfo.lastModified() < rightInfo.lastModified();
    default:
        return QSortFilterProxyModel::lessThan(left, right);
    }
}
