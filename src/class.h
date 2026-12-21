/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESCLASS_H
#define QMSSTYLESCLASS_H

#include "qmsstyles_global.h"

#include <QObject>

#include <QMap>

namespace Qmsstyles
{

class Part;

class ClassPrivate;
class QMSSTYLES_EXPORT Class : public QObject
{
    Q_OBJECT
public:
    Class(int id, QString name = {});
    ~Class();

    QString name() const;
    int id() const;

    const Class *baseClass() const;
    void setBaseClass(const Class *baseClass);

    bool hasPart(int partID) const;
    Part *getPart(int partID, bool fallback = true) const;
    // this generates a new list and is slower
    QList<Part *> parts() const;
    void addPart(Part *part);

private:
    std::unique_ptr<ClassPrivate> d;
    friend class ClassPrivate;
};

}

#endif
