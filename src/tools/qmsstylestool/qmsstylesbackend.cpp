/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "qmsstylesbackend.h"

#include "styleloader.h"

#include "class.h"
#include "state.h"
#include "property.h"

#include "imagefileitem.h"
#include "styletreeitem.h"

QmsstylesBackend::QmsstylesBackend(QObject *parent)
    : QObject(parent)
    , m_currentStyleName("Unknown")
    , m_currentStylePath("Unknown")
    , m_structureModel(new StyleTreeModel(this))
    , m_propertiesModel(new PropertiesModel(this))
{
}

QmsstylesBackend::~QmsstylesBackend() = default;

void QmsstylesBackend::load(QUrl path)
{
    load(path.toLocalFile());
}

void QmsstylesBackend::load(QString path)
{
    if (m_currentStyle) {
        Qmsstyles::StyleLoader::self()->unload(m_currentStyle);
    }

    m_currentStylePath = path;
    m_currentStyle = Qmsstyles::StyleLoader::self()->load(path, false);
    if (m_currentStyle) {
        m_currentStyleName = m_currentStyle->name();

        switch (m_currentStyle->standard())
        {
        case Qmsstyles::SS_UNKNOWN:
            m_currentStyleStandard = "Unknown";
            break;
        case Qmsstyles::SS_WINXP:
            m_currentStyleStandard = "Windows XP";
            break;
        case Qmsstyles::SS_WINLONGHORN_4008:
            m_currentStyleStandard = "Windows Longhorn 4008";
            break;
        case Qmsstyles::SS_WINLONGHORN_4039:
            m_currentStyleStandard = "Windows Longhorn 4039";
            break;
        case Qmsstyles::SS_WINLONGHORN_4074:
            m_currentStyleStandard = "Windows Longhorn 4074";
            break;
        case Qmsstyles::SS_WINLONGHORN_O13:
            m_currentStyleStandard = "Windows Longhorn Omega 13";
            break;
        case Qmsstyles::SS_WINVISTAB1:
            m_currentStyleStandard = "Windows Vista Beta 1";
            break;
        case Qmsstyles::SS_WINVISTAB2:
            m_currentStyleStandard = "Windows Vista Beta 2";
            break;
        case Qmsstyles::SS_WINVISTA:
            m_currentStyleStandard = "Windows Vista";
            break;
        case Qmsstyles::SS_WIN7:
            m_currentStyleStandard = "Windows 7";
            break;
        case Qmsstyles::SS_WIN8DP:
            m_currentStyleStandard = "Windows 8 Developer Preview";
            break;
        case Qmsstyles::SS_WIN8CONP:
            m_currentStyleStandard = "Windows 8 Consumer Preview";
            break;
        case Qmsstyles::SS_WIN8RP:
            m_currentStyleStandard = "Windows 8 Release Preview";
            break;
        case Qmsstyles::SS_WIN8:
            m_currentStyleStandard = "Windows 8";
            break;
        case Qmsstyles::SS_WIN81:
            m_currentStyleStandard = "Windows 8.1";
            break;
        case Qmsstyles::SS_WIN10:
            m_currentStyleStandard = "Windows 10";
            break;
        case Qmsstyles::SS_WIN11:
            m_currentStyleStandard = "Windows 11";
            break;
        }

        m_structureModel->setClassArray(m_currentStyle->classes());
    }

    Q_EMIT loadedChanged();
}

bool QmsstylesBackend::loaded() const
{
    return !!m_currentStyle;
}

Qmsstyles::Style::Ptr QmsstylesBackend::currentStyle() const
{
    return m_currentStyle;
}

QString QmsstylesBackend::currentStyleName() const
{
    return m_currentStyleName;
}

QString QmsstylesBackend::currentStylePath() const
{
    return m_currentStylePath;
}

QString QmsstylesBackend::currentStyleStandard() const
{
    return m_currentStyleStandard;
}

QModelIndex QmsstylesBackend::currentElement()
{
    return m_currentElement;
}

void QmsstylesBackend::setCurrentElement(QModelIndex index)
{
    if (m_imageFileItem) {
        m_imageFileItem->clear();
        m_imageFileItem->update();
    }

    if (!index.isValid() || !m_currentStyle || !index.internalPointer()) {
        return;
    }

    int classIdx = -1;
    int partIdx = 0;
    int stateIdx = 0;

    StyleTreeItem *item = reinterpret_cast<StyleTreeItem *>(index.internalPointer());
    switch (item->type())
    {
    case StyleTreeItem::T_CLASS:
        classIdx = item->id();
        break;
    case StyleTreeItem::T_PART:
        if (item->parent()) {
            classIdx = item->parent()->id();
        }
        partIdx = item->id();
        break;
    case StyleTreeItem::T_STATE:
        if (item->parent()) {
            if (item->parent()->parent()) {
                classIdx = item->parent()->parent()->id();
            }

            partIdx = item->parent()->id();
        }
        stateIdx = item->id();
        break;

    default:
        break;
    }

    m_currentElement = index;
    Q_EMIT currentElementChanged();

    m_propertiesModel->setState(m_currentStyle->getState(classIdx, partIdx, stateIdx));

    if (m_imageFileItem) {
        QList<Qmsstyles::PropertyId> ids = {
            Qmsstyles::PID_IMAGEFILE,
            Qmsstyles::PID_IMAGEFILE1,
            Qmsstyles::PID_IMAGEFILE2,
            Qmsstyles::PID_IMAGEFILE3,
            Qmsstyles::PID_IMAGEFILE4,
            Qmsstyles::PID_IMAGEFILE5,
            Qmsstyles::PID_IMAGEFILE6,
            Qmsstyles::PID_IMAGEFILE7,
            Qmsstyles::PID_GLYPHIMAGEFILE,
        };
        if (m_currentStyle->standard() < Qmsstyles::SS_WINVISTAB2) {
            ids.append(Qmsstyles::PID_BITMAPREF);
        } else {
            ids.append(Qmsstyles::PID_STREAM);
        }

        for (Qmsstyles::PropertyId id : ids) {
            Qmsstyles::Property *prop = m_currentStyle->getProperty(classIdx, partIdx, stateIdx, id);
            if (prop) {
                m_imageFileItem->addProperty(prop);
            }

            prop = m_currentStyle->getProperty(classIdx, partIdx, stateIdx, Qmsstyles::PID_ATLASRECT);
            if (prop) {
                m_imageFileItem->setSectionRect(prop->variant().value<QRect>());
            } else {
                m_imageFileItem->setSectionRect({});
            }
        }
    }
}

ImageFileItem *QmsstylesBackend::imageFileItem()
{
    return m_imageFileItem;
}

void QmsstylesBackend::setImageFileItem(ImageFileItem *imageFileItem)
{
    m_imageFileItem = imageFileItem;
    Q_EMIT imageFileItemChanged();
    setCurrentElement(m_currentElement);
}

StyleTreeModel *QmsstylesBackend::structureModel()
{
    return m_structureModel;
}

PropertiesModel *QmsstylesBackend::propertiesModel()
{
    return m_propertiesModel;
}

Q_INVOKABLE void QmsstylesBackend::dumpCMAP(QUrl path) const
{
    QFile file(path.toLocalFile());
    if (!file.open(QIODeviceBase::ReadWrite)) {
        return;
    }

    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);

    QString desc(QString::number(m_currentStyle->classes().size()) + " classes:\n");
    stream.writeRawData(desc.toUtf8().constData(), desc.size());

    for (Qmsstyles::Class *cls : m_currentStyle->classes()) {
        QString encodedNameIdk(cls->name() + '\n');
        stream.writeRawData(encodedNameIdk.toUtf8().constData(), encodedNameIdk.size());
    }

    file.close();
}
