/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "styleloader.h"

#include "style.h"

#include <QApplication>

#include <QDir>
#include <QProcess>
#include <QFileInfo>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(QMSSTYLES, "qmsstyles.styleloader")

namespace Qmsstyles
{

// I doubt anyone's gonna want to load and frequently access 50 styles in their application, right?
static QMap<QString, Style::Ptr> s_loadedStyles;

StyleLoader *StyleLoader::self()
{
    static StyleLoader *s_instance = new StyleLoader;
    return s_instance;
}

Style::Ptr StyleLoader::load(const QString &path, const bool readonly)
{
    Style::Ptr style;
    if(s_loadedStyles.contains(path)) {
        style = s_loadedStyles.value(path);
    } else {
        style = nullptr;
    }

    // this style is already loaded
    if (style) {
        return style;
    }

    // empty
    if (path.isEmpty()) {
        qCWarning(QMSSTYLES) << "Attempting to load an empty path";
        return nullptr;
    }

    // does not exist
    QFileInfo info(path);
    if (!info.exists()) {
        qCWarning(QMSSTYLES) << "Attempting to load a non-existent style";
        return nullptr;
    }

    // otherwise, attempt to load it
    style.reset(new Style(info.completeBaseName(), path, readonly, this));

    // TODO: maybe return in what it failed also
    if (!style->invalid()) {
        style->load();
        s_loadedStyles[path] = style;
        Q_EMIT styleLoaded(style);
    } else {
        style.clear();
    }

    return style;
}

void StyleLoader::unload(const QString &path)
{
    if (s_loadedStyles.contains(path)) {
        unload(s_loadedStyles.value(path));
    }
}

void StyleLoader::unload(Style::Ptr style)
{
    s_loadedStyles.remove(style->path());

    Q_EMIT styleUnloaded(style);
    style.clear();
}

QList<Style::Ptr> StyleLoader::styles()
{
    return s_loadedStyles.values();
}

StyleLoader::StyleLoader()
    : QObject(nullptr)
{
}

StyleLoader::~StyleLoader()
{
}

}
