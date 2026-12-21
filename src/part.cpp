/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "part.h"

#include "state.h"
#include "class.h"

#include <QHash>

namespace Qmsstyles
{

class PartPrivate
{
public:
    PartPrivate(int id, QString name, Part *q)
        : q(q)
        , name(name)
        , id(id)
        , parentClass(nullptr)
    {
    }

    Part *q;

    QString name;
    int id;
    QHash<int, State *> states;
    Class *parentClass;
};

Part::Part(int id, QString name)
    : QObject(nullptr)
    , d(std::make_unique<PartPrivate>(id, name, this))
{
}

Part::~Part()
{
    d.reset();
}

QString Part::name() const
{
    return d->name;
}

int Part::id() const
{
    return d->id;
}

bool Part::hasState(int stateID) const
{
    return d->states.contains(stateID);
}

State *Part::getState(int stateID, bool fallback) const
{
    State *state = nullptr;

    auto it = d->states.find(stateID);
    if (it != d->states.end()) {
        state = it.value();
    }

    if (!state && fallback && d->parentClass && d->parentClass->baseClass()) {
        Part *otherPart = d->parentClass->baseClass()->getPart(d->id);
        Q_ASSERT(otherPart != this);
        if (otherPart) {
            state = otherPart->getState(stateID);
        }
    }

    return state;
}

QList<State *> Part::states()
{
    return d->states.values();
}

void Part::addState(State *state)
{
    state->setParent(this);
    d->states[state->id()] = state;
}

Class *Part::parentClass() const
{
    return d->parentClass;
}

void Part::setParentClass(Class *parentClass)
{
    d->parentClass = parentClass;
    setParent(d->parentClass);
}

}
