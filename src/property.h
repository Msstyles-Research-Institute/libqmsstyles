/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESPROPERTY_H
#define QMSSTYLESPROPERTY_H

#include "qmsstyles_global.h"

#include "symbols.h"

#include <QObject>
#include <QVariant>
#include <QPixmap>
#include <QPointer>

namespace Qmsstyles
{

class PropertyPrivate;
class PropertiesHandlerPrivate;

class QMSSTYLES_EXPORT Property : public QObject
{
    Q_OBJECT
public:
    Property(PropertyId name, PropertyId type, int resourceId);
    ~Property();

    PropertyId name() const;
    void setName(PropertyId name);

    PropertyId type() const;
    void setType(PropertyId type);

    QVariant variant() const;
    void setVariant(QVariant variant);

    int resourceId() const;
    QVariant resource() const;
    void setResource(QVariant resource);

private:
    std::unique_ptr<PropertyPrivate> d;
    friend class PropertyPrivate;
};

class QMSSTYLES_EXPORT PropertiesHandler : public QObject
{
    Q_OBJECT
public:
    using Ptr = QPointer<PropertiesHandler>;

    PropertiesHandler(QObject *parent = nullptr);
    ~PropertiesHandler();

    QList<Property *> internalList() const;

    bool contains(PropertyId nameID, bool fallback = true);
    Property *get(PropertyId nameID, bool fallback = true);

    void add(Property *property);

    void setFirstFallback(QPointer<PropertiesHandler> firstFallback);
    void setSecondFallback(QPointer<PropertiesHandler> secondFallback);
    void setThirdFallback(QPointer<PropertiesHandler> thirdFallback);

private:
    std::unique_ptr<PropertiesHandlerPrivate> d;
    friend class PropertiesHandlerPrivate;
};

}

#endif
