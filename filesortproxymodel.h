#ifndef FILESORTPROXYMODEL_H
#define FILESORTPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QCollator>
#include <QRegularExpression>

// Прокси-модель поверх QFileSystemModel:
//  - папки всегда выше файлов при любой сортировке
//  - «естественная» сортировка имён (file2 < file10) без учёта регистра
//  - корректная сортировка по размеру и дате
//  - быстрый фильтр по имени (подстрока или маска *.txt)
class FileSortProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit FileSortProxyModel(QObject *parent = nullptr);

    void setNameFilter(const QString &filter);
    QString nameFilter() const { return m_filterText; }

protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QCollator m_collator;
    QString m_filterText;
    QRegularExpression m_filterRe;
};

#endif // FILESORTPROXYMODEL_H
