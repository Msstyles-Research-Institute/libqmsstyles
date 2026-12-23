/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESSTYLE_H
#define QMSSTYLESSTYLE_H

#include "qmsstyles_global.h"

#include "symbols.h"

#include <QObject>
#include <QDir>
#include <QUrl>
#include <QHash>

namespace Qmsstyles
{

class Class;
class Part;
class State;
class Property;

class StylePrivate;
class QMSSTYLES_EXPORT Style : public QObject
{
    Q_OBJECT
public:
    using Ptr = QSharedPointer<Style>;

    Style(const QString &name, const QString &path, const bool readonly, QObject *parent = nullptr);
    ~Style();

    bool invalid();

    QString name() const;
    QString path() const;
    bool isReadonly() const;
    StyleStandard standard() const;

    const QList<Class *> &classes() const;
    const QList<QString> &variantNames() const;
    const QHash<int, QString> &stringTable() const;

    int idForClass(QString name);
    PropertyId idForProperty(QString property);

    Class *getClass(int classID);
    Part *getPart(int classID, int partID);
    State *getState(int classID, int partID, int stateID);
    Property *getProperty(int classID, int partID, int stateID, PropertyId nameID);

    bool load();
    bool save();

Q_SIGNALS:
    void loaded();
    void saved();

    void invalidChanged();

    void nameChanged(QString name);
    void pathChanged(QString path);
    void versionChanged(Qmsstyles::StyleStandard version);

private:
    std::unique_ptr<StylePrivate> d;
    friend class StylePrivate;
};

}

#endif
