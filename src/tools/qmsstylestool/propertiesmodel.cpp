/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "propertiesmodel.h"

#include "qmsstylesbackend.h"
#include "state.h"
#include "property.h"

#include <QMetaType>
#include <QMetaEnum>
#include <QMetaObject>
#include <QRect>
#include <QFont>

PropertiesModel::PropertiesModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

PropertiesModel::~PropertiesModel()
{
}

QVariant PropertiesModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (section == 0) {
        return "Name";
    } else {
        return "Value";
    }
}

QVariant PropertiesModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !m_state) {
        return {};
    }

    Qmsstyles::Property *property = m_state->properties()->internalList().at(index.row());
    switch ((ItemRoles)role)
    {
    case ItemRoles::NameRole:
        if (index.column() == 0) {
            return getName(property);
        } else {
            return getValueStr(property);
        }
        break;
    case ItemRoles::FormatHelpRole:
        break;

    default:
        break;
    }

    return {};
}

bool PropertiesModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || !m_state) {
        return false;
    }

    Qmsstyles::Property *property = m_state->properties()->internalList().at(index.row());
    const QVariant &variant = property->variant();
    if (role == ItemRoles::NameRole) {
        switch (index.column())
        {
        // TODO: need to make something that maps every name to type
        case 0:
            return false;
        case 1: {
            QString inputStr = value.value<QString>();
            if (variant.canConvert<QString>()) {
                property->setVariant(inputStr);
            } else if (variant.canConvert<QMargins>()) {
                QStringList split = inputStr.replace(" ", "").split(",");
                if (split.isEmpty() || split.length() != 4) {
                    return false;
                }

                QMargins margins;
                margins.setLeft(split[0].toInt());
                margins.setRight(split[1].toInt());
                margins.setTop(split[2].toInt());
                margins.setBottom(split[3].toInt());

                property->setVariant(QVariant::fromValue(margins));
            } else if (variant.canConvert<QPoint>()) {
                QStringList split = inputStr.replace(" ", "").split(",");
                if (split.isEmpty() || split.length() != 2) {
                    return false;
                }

                QPoint point;
                point.setX(split[0].toInt());
                point.setY(split[1].toInt());

                property->setVariant(point);
            } else if (variant.canConvert<QRect>()) {
                QStringList split = inputStr.replace("(", "").replace(") ", ",").replace(")", "").replace("x", "").split(",");
                if (split.isEmpty() || split.length() != 4) {
                    return false;
                }

                QRect rect;
                rect.moveLeft(split[0].toInt());
                rect.moveTop(split[1].toInt());
                rect.setWidth(split[2].toInt());
                rect.setHeight(split[3].toInt());
                property->setVariant(rect);
            }
        }

        default:
            break;
        }
    }


    Q_EMIT dataChanged(index, index);

    return true;
}

int PropertiesModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    if (m_state) {
        return m_state->properties()->internalList().length();
    } else {
        return 0;
    }
}

int PropertiesModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 2;
}

Qt::ItemFlags PropertiesModel::flags(const QModelIndex &index) const
{
    Q_UNUSED(index)
    return Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsEditable;
}

QHash<int, QByteArray> PropertiesModel::roleNames() const
{
    return QHash<int, QByteArray>{
        { ItemRoles::NameRole, "name" },
        { ItemRoles::FormatHelpRole, "formatHelp" }
    };
}

int PropertiesModel::count() const
{
    return rowCount();
}

void PropertiesModel::setState(Qmsstyles::State *state)
{
    beginResetModel();
    m_state = state;
    endResetModel();

    Q_EMIT countChanged();
}

QString PropertiesModel::getName(Qmsstyles::Property *property) const
{
    QString prefix;
    QmsstylesBackend *backend = qobject_cast<QmsstylesBackend *>(parent());

    const char *cname = nullptr;
    if (backend->currentStyle()->standard() < Qmsstyles::SS_WINVISTAB2 && backend->currentStyle()->standard() > Qmsstyles::SS_WINXP) {
        cname = QMetaEnum::fromType<Qmsstyles::LHPropertyId>().valueToKey((int)property->name());
        prefix = "LHPID_";
    }

    if (!cname) {
        cname = QMetaEnum::fromType<Qmsstyles::PropertyId>().valueToKey(property->name());
        prefix = "PID_";
    }

    QString name = QString::fromUtf8(cname);
    name.replace(prefix, "");
    return name;
}

QString PropertiesModel::getValueStr(Qmsstyles::Property *property) const
{
    const QVariant &variant = property->variant();
    QString string("Could not show");

    switch (property->type())
    {
    case Qmsstyles::PID_STRING:
        string = variant.toString();
        break;
    case Qmsstyles::PID_HIGHCONTRASTCOLORTYPE:
    case Qmsstyles::PID_ENUM: {
        const QMetaObject metaObject = Qmsstyles::staticMetaObject;
        QString name = getName(property);
        QMetaEnum enumerator = metaObject.enumerator(metaObject.indexOfEnumerator(name.toUtf8().constData()));
        string = QString::fromUtf8(enumerator.valueToKey(property->variant().toInt()));
        string.remove(0, string.indexOf("_") + 1);
        break;
    }
    case Qmsstyles::PID_MARGINS: {
        QMargins margins = variant.value<QMargins>();
        string = QString("%1, %2, %3, %4").arg(QString::number(margins.left()), QString::number(margins.right()),
                                               QString::number(margins.top()), QString::number(margins.bottom()));
        break;
    }
    case Qmsstyles::PID_POSITION: {
        QPoint position = variant.value<QPoint>();
        string = QString("%1, %2").arg(QString::number(position.x()), QString::number(position.y()));
        break;
    }
    case Qmsstyles::PID_RECTTYPE: {
        QRect rect = variant.value<QRect>();
        string = QString("(%1, %2) (%3x%4)").arg(QString::number(rect.x()), QString::number(rect.y()),
                                                 QString::number(rect.width()), QString::number(rect.height()));
        break;
    }
    case Qmsstyles::PID_FONT: {
        QFont font = property->resource().value<QFont>();
        string = font.toString();
        break;
    }
    case Qmsstyles::PID_DISKSTREAM:
    case Qmsstyles::LHPID_D3DXSTREAM:
    case Qmsstyles::LHPID_PNGSTREAM:
    case Qmsstyles::PID_FILENAME:
        string = QString::number(property->resourceId());
        break;
    case Qmsstyles::PID_COLOR:
        string = variant.value<QColor>().name(QColor::HexRgb);
        break;
    case Qmsstyles::PID_BOOLTYPE:
        string = variant.toBool() ? "true" : "false";
        break;
    case Qmsstyles::PID_INT:
    case Qmsstyles::PID_SIZE:
        string = QString::number(variant.toInt());
        break;

    default:
        break;
    }

    return string;
}
