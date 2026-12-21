/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "styletreeitem.h"

StyleTreeItem::StyleTreeItem(Type type, int id, QString name, QString baseName, int row, StyleTreeItem *parent)
    : m_type(type)
    , m_id(id)
    , m_name(name)
    , m_baseName(baseName)
    , m_row(row)
    , m_parent(parent)
{
}

StyleTreeItem::~StyleTreeItem()
{
    qDeleteAll(m_childItems);
}

StyleTreeItem::Type StyleTreeItem::type() const
{
    return m_type;
}

int StyleTreeItem::id() const
{
    return m_id;
}

QString StyleTreeItem::name() const
{
    return m_name;
}

QString StyleTreeItem::baseName() const
{
    return m_baseName;
}

int StyleTreeItem::row() const
{
    return m_row;
}

StyleTreeItem *StyleTreeItem::parent() const
{
    return m_parent;
}

int StyleTreeItem::childCount() const
{
    return m_childItems.length();
}

StyleTreeItem *StyleTreeItem::childAtIndex(int index) const
{
    return m_childItems.at(index);
}

void StyleTreeItem::addChildItem(StyleTreeItem *item)
{
    m_childItems.append(item);
}

void StyleTreeItem::clearChildItems()
{
    qDeleteAll(m_childItems);
    m_childItems.clear();
}
