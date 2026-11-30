#ifndef QMSSTYLESPROPERTY_H
#define QMSSTYLESPROPERTY_H

#include "definitions.h"

#include <QObject>
#include <QVariant>
#include <QPixmap>
#include <QSharedPointer>

namespace VisualStyle
{

class Property : public QObject
{
    Q_OBJECT
public:
    Property(IDENTIFIER name, IDENTIFIER type, int resourceId);

    IDENTIFIER name() const;
    void setName(IDENTIFIER name);

    IDENTIFIER type() const;
    void setType(IDENTIFIER type);

    QVariant variant() const;
    void setVariant(QVariant variant);

    int resourceId() const;
    QVariant resource() const;
    void setResource(QVariant resource);

private:
    IDENTIFIER m_name;
    IDENTIFIER m_type;

    QVariant m_variant;

    int m_resourceId;
    QVariant m_resource;
};

class PropertiesHandler : public QObject
{
    Q_OBJECT
public:
    using Ptr = QSharedPointer<PropertiesHandler>;

    PropertiesHandler(QObject *parent = nullptr);

    QList<Property *> internalList() const;
    bool contains(IDENTIFIER nameID, bool fallback = true);
    Property *get(IDENTIFIER nameID, bool fallback = true);
    void add(Property *property);
    void setFirstFallback(QSharedPointer<PropertiesHandler> firstFallback);
    void setSecondFallback(QSharedPointer<PropertiesHandler> secondFallback);
    void setThirdFallback(QSharedPointer<PropertiesHandler> thirdFallback);

private:
    QSharedPointer<PropertiesHandler> m_firstFallback;
    QSharedPointer<PropertiesHandler> m_secondFallback;
    QSharedPointer<PropertiesHandler> m_thirdFallback;
    QList<Property *> m_properties;
};

}

#endif
