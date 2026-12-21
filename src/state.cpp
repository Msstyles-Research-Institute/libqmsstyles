/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "state.h"

#include "property.h"

namespace Qmsstyles
{

class StatePrivate
{
public:
    StatePrivate(int id, QString name, State *q)
        : q(q)
        , name(name)
        , id(id)
        , properties(new PropertiesHandler(q))
    {
    }

    State *q;

    QString name;
    int id;
    PropertiesHandler::Ptr properties;
};

State::State(int id, QString name)
    : QObject(nullptr)
    , d(std::make_unique<StatePrivate>(id, name, this))
{
}

State::~State()
{
    d.reset();
}

QString State::name() const
{
    return d->name;
}

int State::id() const
{
    return d->id;
}

QPointer<PropertiesHandler> State::properties()
{
    return d->properties;
}

void State::addProperty(Property *property)
{
    d->properties->add(property);
}

}
