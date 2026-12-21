/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "class.h"

#include "part.h"

#include <QDebug>

namespace Qmsstyles
{

class ClassPrivate
{
public:
    ClassPrivate(int id, QString name, Class *q)
        : name(name)
        , baseClass(nullptr)
        , id(id)
    {
    }

    QString name;
    const Class *baseClass;
    int id;
    QMap<int, Part *> parts;
};

Class::Class(int id, QString name)
    : QObject(nullptr)
    , d(std::make_unique<ClassPrivate>(id, name, this))
{
}

Class::~Class()
{
    d.reset();
}

QString Class::name() const
{
    return d->name;
}

int Class::id() const
{
    return d->id;
}

const Class *Class::baseClass() const
{
    return d->baseClass;
}

void Class::setBaseClass(const Class *baseClass)
{
    d->baseClass = baseClass;
}

bool Class::hasPart(int partID) const
{
    return d->parts.contains(partID);
}

Part *Class::getPart(int partID, bool fallback) const
{
    Part *part = nullptr;

    auto it = d->parts.find(partID);
    if (it != d->parts.end()) {
        part = it.value();
    }

    if (!part && fallback && d->baseClass) {
        part = d->baseClass->getPart(partID);
    }

    return part;
}

QList<Part *> Class::parts() const
{
    return d->parts.values();
}

void Class::addPart(Part *part)
{
    part->setParentClass(this);
    d->parts[part->id()] = part;
}

}
