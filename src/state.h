/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESSTATE_H
#define QMSSTYLESSTATE_H

#include "qmsstyles_global.h"

#include <QObject>
#include <QSharedPointer>

namespace Qmsstyles
{

class Property;
class PropertiesHandler;

class StatePrivate;
class QMSSTYLES_EXPORT State : public QObject
{
    Q_OBJECT
public:
    State(int id, QString name = {});
    ~State();

    QString name() const;
    int id() const;

    QPointer<PropertiesHandler> properties();
    void addProperty(Property *property);

private:
    std::unique_ptr<StatePrivate> d;
    friend class StatePrivate;
};

}

#endif
