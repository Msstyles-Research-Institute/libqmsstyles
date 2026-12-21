/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef STYLETREEMODEL_H
#define STYLETREEMODEL_H

#include "styletreeitem.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QHash>
#include <QByteArray>

namespace Qmsstyles
{
class Class;
}

class StyleTreeModel : public QAbstractItemModel
{
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY classArrayChanged)
    Q_PROPERTY(QString currentSearch READ currentSearch WRITE setCurrentSearch NOTIFY currentSearchChanged)
public:
    explicit StyleTreeModel(QObject *parent = nullptr);
    ~StyleTreeModel();

    enum ItemRoles {
        IdRole,
        NameRole,
        BaseNameRole,
    };
    Q_ENUM(ItemRoles)

    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    QModelIndex index(int row, int column, const QModelIndex &parent = {}) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;

    int count() const; // QML

    QString currentSearch() const;
    void setCurrentSearch(QString currentSearch);

    void setClassArray(const QList<Qmsstyles::Class *> &classArray);

Q_SIGNALS:
    void classArrayChanged();
    void currentSearchChanged();

private:
    void instantiateItems();

    QString m_currentSearch;

    QList<Qmsstyles::Class *> m_classArray;
    QList<Qmsstyles::Class *> m_originalClassArray;
    std::unique_ptr<StyleTreeItem> m_rootItem;
};

#endif
