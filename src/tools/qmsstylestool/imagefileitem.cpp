/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "imagefileitem.h"

#include "class.h"
#include "part.h"
#include "state.h"
#include "property.h"

#include <QPainter>
#include <QMetaEnum>

ImageFileItem::ImageFileItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , m_currentIndex(0)
{
}

ImageFileItem::~ImageFileItem() = default;

void ImageFileItem::paint(QPainter *painter)
{
    QRect itemRect(0, 0, qRound(width()), qRound(height()));

    QPixmap pixmap = getPixmap();
    if (pixmap.isNull()) {
        return;
    }

    QRect rect = pixmap.rect();
    rect.moveCenter(itemRect.center());
    painter->drawPixmap(rect, pixmap);

    QPixmap sectionPixmap(itemRect.size());
    sectionPixmap.fill(Qt::transparent);
    if (!m_sectionRect.isNull() && m_sectionRect.isValid()) {
        QRect fixedSectRect = m_sectionRect - QMargins(-1, -1, 0, 0);

        QRect topLeft = QRect::span(itemRect.topLeft(), fixedSectRect.topLeft()).translated(-1, -1);
        QRect topRight = QRect::span(itemRect.topRight(), fixedSectRect.topRight()).translated(1, -1);
        QRect bottomLeft = QRect::span(itemRect.bottomLeft(), fixedSectRect.bottomLeft()).translated(-1, 1);
        QRect bottomRight = QRect::span(itemRect.bottomRight(), fixedSectRect.bottomRight()).translated(1, 1);

        QPainter pixmapPainter(&sectionPixmap);
        pixmapPainter.setBrush(Qt::transparent);

        QPen pen(Qt::red);
        pen.setWidth(1);
        pixmapPainter.setPen(pen);

        pixmapPainter.drawRect(fixedSectRect);
        pixmapPainter.drawRect(topLeft);
        pixmapPainter.drawRect(topRight);
        pixmapPainter.drawRect(bottomLeft);
        pixmapPainter.drawRect(bottomRight);
    }
    painter->drawPixmap(itemRect, sectionPixmap);
}

QString ImageFileItem::name() const
{
    if (m_currentIndex <= -1 || m_currentIndex >= m_properties.size()) {
        return {};
    }
    Qmsstyles::Property *property = m_properties.at(m_currentIndex);

    Qmsstyles::State *state = qobject_cast<Qmsstyles::State *>(property->parent()->parent());
    if (!state) {
        return {};
    }

    Qmsstyles::Part *part = qobject_cast<Qmsstyles::Part *>(state->parent());
    if (!part) {
        return {};
    }

    Qmsstyles::Class *cls = qobject_cast<Qmsstyles::Class *>(part->parent());
    if (!cls) {
        return {};
    }

    QString name = QString::fromUtf8(QMetaEnum::fromType<Qmsstyles::PropertyId>().valueToKey(property->name()));
    name.replace("PID_", "");

    return QString("%1.%2(%3)-%4%5").arg(cls->name(), QString::number(part->id()),
                                         QString::number(state->id()), name,
                                         QString::number(property->resourceId()));
}

QList<QString> ImageFileItem::imageFiles() const
{
    QStringList list;
    for (Qmsstyles::Property *prop : m_properties) {
        QString name = QString::fromUtf8(QMetaEnum::fromType<Qmsstyles::PropertyId>().valueToKey(prop->name()));
        name.replace("PID_", "");
        list.append(name);
    }
    return list;
}

QRect ImageFileItem::sectionRect() const
{
    return m_sectionRect;
}

void ImageFileItem::setSectionRect(QRect sectionRect)
{
    m_sectionRect = sectionRect;
    update();
}

int ImageFileItem::currentIndex() const
{
    return m_currentIndex;
}

void ImageFileItem::setCurrentIndex(int currentIndex)
{
    if (m_currentIndex == currentIndex) {
        return;
    }

    m_currentIndex = currentIndex;
    Q_EMIT currentIndexChanged();

    QPixmap pixmap = getPixmap();
    if (pixmap.isNull()) {
        setImplicitWidth(0);
        setImplicitHeight(0);
        setTextureSize(QSize(0, 0));
        return;
    }

    setImplicitWidth(pixmap.width());
    setImplicitHeight(pixmap.height());
    setTextureSize(pixmap.size());

    update();
}

void ImageFileItem::extractTo(QUrl path) const
{
    if (path.toLocalFile().isEmpty()) {
        return;
    }

    QPixmap pixmap = getPixmap();
    pixmap.save(path.toLocalFile());
}

void ImageFileItem::addProperty(Qmsstyles::Property *property)
{
    m_properties.append(property);
    Q_EMIT imageFilesChanged();

    if (m_properties.size() == 1) {
        setCurrentIndex(0);
    }
}

void ImageFileItem::clear()
{
    m_currentIndex = 0;
    Q_EMIT currentIndexChanged();

    m_properties.clear();
    Q_EMIT imageFilesChanged();
}

QPixmap ImageFileItem::getPixmap() const
{
    if (m_currentIndex <= -1 || m_currentIndex >= m_properties.size()) {
        return {};
    }

    Qmsstyles::Property *property = m_properties.at(m_currentIndex);
    return property->resource().value<QPixmap>();
}
