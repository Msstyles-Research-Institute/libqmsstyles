/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef STYLETREEITEM_H
#define STYLETREEITEM_H

#include <QString>
#include <QList>

class StyleTreeItem
{
public:
    enum Type {
        T_ROOT,
        T_CLASS,
        T_PART,
        T_STATE
    };

    StyleTreeItem(Type type, int id, QString name, QString baseName, int row, StyleTreeItem *parent);
    ~StyleTreeItem();

    Type type() const;
    int id() const;
    QString name() const;
    QString baseName() const;

    int row() const;
    StyleTreeItem *parent() const;

    int childCount() const;
    StyleTreeItem *childAtIndex(int index) const;
    void addChildItem(StyleTreeItem *item);
    void clearChildItems();

private:
    Type m_type;
    int m_id;
    QString m_name;
    QString m_baseName;

    int m_row;
    StyleTreeItem *m_parent;
    QList<StyleTreeItem *> m_childItems;
};

#endif
