/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "property.h"

#include "transitiondurations.h"

namespace Qmsstyles
{

// Property
class PropertyPrivate
{
public:
    PropertyPrivate(PropertyId name, PropertyId type, int resourceId, Property *q)
        : q(q)
        , name(name)
        , type(type)
        , resourceId(resourceId)
    {
    }

    Property *q;

    PropertyId name;
    PropertyId type;

    QVariant variant;

    int resourceId;
    QVariant resource;
};

Property::Property(PropertyId name, PropertyId type, int resourceId)
    : QObject(nullptr)
    , d(std::make_unique<PropertyPrivate>(name, type, resourceId, this))
{
}

Property::~Property()
{
    if (d->variant.canConvert<TransitionDurations *>()) {
        delete d->variant.value<TransitionDurations *>();
    }
    d.reset();
}

PropertyId Property::name() const
{
    return d->name;
}

void Property::setName(PropertyId name)
{
    d->name = name;
}

PropertyId Property::type() const
{
    return d->type;
}

void Property::setType(PropertyId type)
{
    d->type = type;
}

QVariant Property::variant() const
{
    return d->variant;
}

void Property::setVariant(QVariant variant)
{
    d->variant = variant;
}

int Property::resourceId() const
{
    return d->resourceId;
}

QVariant Property::resource() const
{
    return d->resource;
}

void Property::setResource(QVariant resource)
{
    d->resource = resource;
}

// PropertiesHandler
class PropertiesHandlerPrivate
{
public:
    PropertiesHandlerPrivate(PropertiesHandler *q)
        : q(q)
    {
    }

    PropertiesHandler *q;

    PropertiesHandler::Ptr firstFallback;
    PropertiesHandler::Ptr secondFallback;
    PropertiesHandler::Ptr thirdFallback;
    QHash<PropertyId, Property *> properties;
};

PropertiesHandler::PropertiesHandler(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<PropertiesHandlerPrivate>(this))
{
}

PropertiesHandler::~PropertiesHandler()
{
}

QList<Property *> PropertiesHandler::internalList() const
{
    return d->properties.values();
}

bool PropertiesHandler::contains(PropertyId nameID, bool fallback)
{
    Property *prop = get(nameID, fallback);
    return !!prop;
}

Property *PropertiesHandler::get(PropertyId nameID, bool fallback)
{
    auto it = d->properties.find(nameID);
    if (it != d->properties.end()) {
        return it.value();
    } else if (fallback) {
        if (d->firstFallback && d->firstFallback->contains(nameID)) {
            // States set in Common Properties
            return d->firstFallback->get(nameID);
        } else if (d->secondFallback && d->secondFallback->contains(nameID)) {
            // Common Properties in the same part
            return d->secondFallback->get(nameID);
        } else if (d->thirdFallback && d->thirdFallback->contains(nameID)) {
            // State in a different class
            return d->thirdFallback->get(nameID);
        }
    }

    return nullptr;
}

void PropertiesHandler::add(Property *property)
{
    property->setParent(this);
    d->properties[property->name()] = property;
}

void PropertiesHandler::setFirstFallback(PropertiesHandler::Ptr firstFallback)
{
    Q_ASSERT(firstFallback.data() != this);
    d->firstFallback = firstFallback;
}

void PropertiesHandler::setSecondFallback(PropertiesHandler::Ptr secondFallback)
{
    Q_ASSERT(secondFallback.data() != this);
    d->secondFallback = secondFallback;
}

void PropertiesHandler::setThirdFallback(PropertiesHandler::Ptr thirdFallback)
{
    Q_ASSERT(thirdFallback.data() != this);
    d->thirdFallback = thirdFallback;
}

}

#include "moc_property.cpp"
