/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "styletreemodel.h"

#include "class.h"
#include "part.h"
#include "state.h"

StyleTreeModel::StyleTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
    , m_rootItem(std::make_unique<StyleTreeItem>(StyleTreeItem::T_ROOT, -1, "", "", 0, nullptr))
{
}

StyleTreeModel::~StyleTreeModel() = default;

QVariant StyleTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    StyleTreeItem *item = static_cast<StyleTreeItem *>(index.internalPointer());
    switch ((ItemRoles)role) {
    case IdRole:
        return item->id();
    case NameRole:
        return item->name();
    case BaseNameRole:
        return item->baseName();
    }

    return {};
}

QHash<int, QByteArray> StyleTreeModel::roleNames() const
{
    QHash<int, QByteArray> names;

    names[IdRole] = "id";
    names[NameRole] = "display";
    names[BaseNameRole] = "baseName";

    return names;
}

QModelIndex StyleTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent)) {
        return {};
    }

    StyleTreeItem *item;
    if (!parent.isValid()) {
        item = m_rootItem.get();
    } else {
        item = static_cast<StyleTreeItem *>(parent.internalPointer());
    }

    if (StyleTreeItem *child = item->childAtIndex(row)) {
        return createIndex(row, column, child);
    }

    return {};
}

QModelIndex StyleTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return {};
    }

    StyleTreeItem *item = static_cast<StyleTreeItem *>(index.internalPointer())->parent();
    QModelIndex returnedIndex{};

    if (item != m_rootItem.get()) {
        returnedIndex = createIndex(item->row(), 0, item);
    }

    return returnedIndex;
}

int StyleTreeModel::rowCount(const QModelIndex &parent) const
{
    int count;

    if (parent.isValid()) {
        count = static_cast<StyleTreeItem *>(parent.internalPointer())->childCount();
    } else {
        count = m_rootItem->childCount();
    }

    return count;
}

int StyleTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 1;
}

int StyleTreeModel::count() const
{
    return rowCount();
}

QString StyleTreeModel::currentSearch() const
{
    return m_currentSearch;
}

void StyleTreeModel::setCurrentSearch(QString currentSearch)
{
    if (m_currentSearch.isEmpty() && !currentSearch.isEmpty()) {
        m_originalClassArray = m_classArray;
    }

    if (!currentSearch.isEmpty()) {
        QList<Qmsstyles::Class *> foundClasses;
        for (Qmsstyles::Class *cls : m_classArray) {
            if (cls->name().contains(currentSearch, Qt::CaseInsensitive)) {
                foundClasses.append(cls);
            }
        }

        setClassArray(foundClasses);
    } else {
        setClassArray(m_originalClassArray);
    }

    m_currentSearch = currentSearch;
    Q_EMIT currentSearchChanged();
}

void StyleTreeModel::setClassArray(const QList<Qmsstyles::Class *> &classArray)
{
    beginRemoveRows({}, 0, m_rootItem->childCount() - 1);
    m_rootItem->clearChildItems();
    endRemoveRows();

    m_classArray = classArray;
    if (!m_classArray.isEmpty()) {
        instantiateItems();
    }
}

void StyleTreeModel::instantiateItems()
{
    beginInsertRows({}, 0, m_classArray.length() - 1);
    for (Qmsstyles::Class *cls : m_classArray) {
        QString baseName;
        if (cls->baseClass()) {
            baseName = cls->baseClass()->name();
        }

        StyleTreeItem *classItem = new StyleTreeItem(StyleTreeItem::T_CLASS,
                                                     cls->id(), cls->name(), baseName,
                                                     m_rootItem->childCount(), m_rootItem.get());
        m_rootItem->addChildItem(classItem);
    }
    endInsertRows();

    for (int i = 0; i < m_classArray.length(); i++) {
        Qmsstyles::Class *cls = m_classArray.at(i);
        StyleTreeItem *classItem = m_rootItem->childAtIndex(i);
        QModelIndex classRoot = index(i, 0, {});

        beginInsertRows(classRoot, 0, cls->parts().length() - 1);
        for (Qmsstyles::Part *part : cls->parts()) {
            StyleTreeItem *partItem = new StyleTreeItem(StyleTreeItem::T_PART,
                                                        part->id(), part->name(), "",
                                                        classItem->childCount(), classItem);
            classItem->addChildItem(partItem);
        }
        endInsertRows();
    }

    for (int i = 0; i < m_classArray.length(); i++) {
        Qmsstyles::Class *cls = m_classArray.at(i);
        StyleTreeItem *classItem = m_rootItem->childAtIndex(i);
        QModelIndex classRoot = index(i, 0, {});

        for (int i = 0; i < cls->parts().length(); i++) {
            Qmsstyles::Part *part = cls->parts().at(i);
            StyleTreeItem *partItem = classItem->childAtIndex(i);
            QModelIndex partRoot = index(i, 0, classRoot);

            beginInsertRows(partRoot, 0, part->states().length() - 1);
            for (Qmsstyles::State *state : part->states()) {
                StyleTreeItem *stateItem = new StyleTreeItem(StyleTreeItem::T_STATE,
                                                             state->id(), state->name(), "",
                                                             partItem->childCount(), partItem);
                partItem->addChildItem(stateItem);
            }
            endInsertRows();
        }
    }
}
