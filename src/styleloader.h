/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESSTYLELOADER_H
#define QMSSTYLESSTYLELOADER_H

#include "qmsstyles_global.h"

#include <QObject>
#include <QSharedPointer>
#include <QUrl>

namespace Qmsstyles
{

class Style;

class QMSSTYLES_EXPORT StyleLoader : public QObject
{
    Q_OBJECT
public:
    static StyleLoader *self();

    //! Loads a Style onto memory.
    /*!
     * Enabling readonly will make it so that only the parts and states with properties
     * in them get loaded. If clients using this mode want to get properties through the
     * inheritance system, they will have to use Qmsstyles::Style::getProperty() instead
     * of getting properties directly from a state. This also skips out on loading parts
     * and states' names and obviously, it disables msstyles saving.
     *
     * Enabled by default.
     *
     * This function only returns a style if the style is already loaded.
     */
    QSharedPointer<Style> load(const QString &path, const bool readonly = true);
    void unload(const QString &path);
    void unload(QSharedPointer<Style> style);

    QList<QSharedPointer<Style>> styles();

Q_SIGNALS:
    void styleLoaded(QSharedPointer<Style> style);
    void styleUnloaded(QSharedPointer<Style> style);

private:
    StyleLoader();
    ~StyleLoader();
};

}

#endif
