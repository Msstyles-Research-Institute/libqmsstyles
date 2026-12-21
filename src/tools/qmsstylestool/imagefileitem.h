/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef IMAGEFILEITEM_H
#define IMAGEFILEITEM_H

#include <QtQml/qqmlregistration.h>
#include <QQuickPaintedItem>

#include <QRect>
#include <QString>

namespace Qmsstyles
{
class Property;
}

class ImageFileItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString name READ name NOTIFY currentIndexChanged)

    Q_PROPERTY(QList<QString> imageFiles READ imageFiles NOTIFY imageFilesChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
public:
    explicit ImageFileItem(QQuickItem *parent = nullptr);
    ~ImageFileItem();

    void paint(QPainter *painter) override;

    QString name() const;

    QList<QString> imageFiles() const;

    QRect sectionRect() const;
    void setSectionRect(QRect sectionRect);

    int currentIndex() const;
    void setCurrentIndex(int index);

    Q_INVOKABLE void extractTo(QUrl path) const;

    void addProperty(Qmsstyles::Property *property);
    void clear();

Q_SIGNALS:
    void imageFilesChanged();
    void currentIndexChanged();

private:
    QPixmap getPixmap() const;

    QRect m_sectionRect;
    int m_currentIndex;
    QList<Qmsstyles::Property *> m_properties;
};

#endif
