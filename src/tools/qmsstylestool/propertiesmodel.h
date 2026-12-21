/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef PROPERTIESMODEL_H
#define PROPERTIESMODEL_H

#include <QAbstractListModel>
#include <QObject>
#include <QHash>
#include <QByteArray>
#include <QVariant>

namespace Qmsstyles
{
class State;
class Property;
}

class PropertiesModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    explicit PropertiesModel(QObject *parent = nullptr);
    ~PropertiesModel();

    enum ItemRoles {
        NameRole = Qt::DisplayRole,
        FormatHelpRole = Qt::ToolTipRole,
    };
    Q_ENUM(ItemRoles)

    Q_INVOKABLE QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Q_INVOKABLE QVariant data(const QModelIndex &index, int role) const override;
    Q_INVOKABLE bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const; // QML again

    void setState(Qmsstyles::State *state);

Q_SIGNALS:
    void countChanged();

private:
    QString getName(Qmsstyles::Property *property) const;
    QString getValueStr(Qmsstyles::Property *property) const;

    Qmsstyles::State *m_state = nullptr;
};

#endif
