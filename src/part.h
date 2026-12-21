/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESPART_H
#define QMSSTYLESPART_H

#include "qmsstyles_global.h"

#include <QObject>
#include <QList>

namespace Qmsstyles
{

class State;
class Class;

class PartPrivate;
class QMSSTYLES_EXPORT Part : public QObject
{
    Q_OBJECT
public:
    Part(int id, QString name = {});
    ~Part();

    QString name() const;
    int id() const;

    bool hasState(int stateID) const;
    State *getState(int stateID, bool fallback = true) const;
    // this generates a new list and is slower
    QList<State *> states();
    void addState(State *state);

    Class *parentClass() const;
    void setParentClass(Class *parentClass);

private:
    std::unique_ptr<PartPrivate> d;
    friend class PartPrivate;
};

}

#endif
