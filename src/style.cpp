/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "style.h"

#include "class.h"
#include "part.h"
#include "state.h"
#include "property.h"
#include "transitiondurations.h"
#include "definitions_p.h"

#include <QFileInfo>
#include <QByteArrayView>
#include <QApplication>
#include <QRegularExpression>
#include <QtEndian>
#include <QtLogging>
#include <QLoggingCategory>
#include <QHash>
#include <QFont>
#include <QMetaEnum>

#include <wres/winlibrary.h>

Q_LOGGING_CATEGORY(QMSSTYLES_VISUALSTYLE_STYLE, "qmsstyles.style")

namespace Qmsstyles
{

static const int s_propheaderSection = 4;
static const int s_propheaderSize = s_propheaderSection * 8;

struct PropertyHashId
{
    int classID;
    int partID;
    int stateID;
    PropertyId nameID;

    friend bool operator==(const PropertyHashId &l, const PropertyHashId &r) noexcept
    {
        return l.classID == r.classID && l.partID == r.partID && l.stateID == r.stateID && l.nameID == r.nameID;
    }

    friend size_t qHash(const PropertyHashId &obj, size_t seed = 0) noexcept
    {
        return qHashMulti(seed, obj.classID, obj.partID, obj.stateID, obj.nameID);
    }
};

class StylePrivate
{
public:
    StylePrivate(Style *q, const QString &name, const QString &path, bool readonly)
        : q(q)
        , invalid(false)
        , name(name)
        , path(path)
        , readonly(readonly)
        , globalsIdx(0)
        , resourceTree(path.toStdString())
    {
    }

    QByteArray dibToBmp(QByteArray data, QList<quint8> *pixelAlpha = nullptr) const
    {
        int headerSize = qFromLittleEndian<int>(data.sliced(0, 4).constData());

        QByteArray bmpData;
        bmpData.reserve(14 + data.size());

        QDataStream stream(&bmpData, QIODeviceBase::ReadWrite);
        stream.setByteOrder(QDataStream::LittleEndian);

        // BITMAPFILEHEADER
        stream.writeRawData("BM", 2);
        stream << quint32(14 + data.size());
        stream << quint16(0);
        stream << quint16(0);
        stream << quint32(14 + headerSize);

        bmpData.append(data);

        if (pixelAlpha) {
            // BMP pixel data is laid out as BGRA, not ARGB.
            // please don't do the same mistake I did and try to read it as ARGB
            int offset = headerSize + 3;
            while (offset < data.size()) {
                pixelAlpha->append(qFromLittleEndian<quint8>(data.sliced(offset, sizeof(quint8))));
                offset += sizeof(quint32);
            }
        }

        return bmpData;
    }

    void loadStringTables()
    {
        // 6 is STRINGTABLE
        wres::WinResource *stringtableRes = resourceTree.findResource("6", "", "");
        if (!stringtableRes) {
            return;
        }

        for (wres::WinResource &res : stringtableRes->children()) {
            if (Q_UNLIKELY(res.idType() != wres::WinResource::Numeric)) {
                continue;
            }
            int resID = std::stoi(res.id());

            for (wres::WinResource &resChild : res.children()) {
                QByteArray data(resChild.offset(), resChild.size());

                int offset = 0;
                int readStrings = 0;
                while (offset < data.size()) {
                    // https://github.com/Msstyles-Research-Institute/pymstheme/blob/wip/rewrite/new/data.py#L255
                    quint16 strlen = qFromLittleEndian<quint16>(data.sliced(offset, 2).constData());
                    const char16_t *strdata = reinterpret_cast<const char16_t *>(data.sliced(offset + sizeof(quint16), strlen * 2).constData());

                    QString string = QString::fromUtf16(strdata, strlen);
                    if (string.isEmpty()) {
                        offset += sizeof(quint16) + strlen * 2;
                        readStrings += 1;
                        continue;
                    }

                    stringtable.insert(16 * (resID - 1) + readStrings, string);

                    offset += sizeof(quint16) + strlen * 2;
                    readStrings += 1;
                }
            }
        }
    }

    void loadCMAP()
    {
        wres::WinResource res = resourceTree.findResource("CMAP", "CMAP", "")->children().at(0);
        QByteArray data = QByteArray(res.offset(), res.size());

        int lastPos = 0;
        for (int i = 0; i < data.length(); i += 2) {
            if (data[i] == 0 && data[i + 1] == 0) {
                // to avoid grabbing null bytes and trying to make a name out of that
                if (i - lastPos > 2) {
                    // TODO FIXME: it's UTF-16
                    QString cname = QString::fromLocal8Bit(data.sliced(lastPos, i - lastPos)).replace('\x00', "");
                    int id = classes.length();

                    if (cname == "globals") {
                        globalsIdx = id;
                    }
                    classes.append(new Class(id, cname));
                }
                lastPos = i + 2;
            }
        }

        // handle sane inheritance
        for (Class *cls : classes) {
            QStringList classStrs = cls->name().split("::");
            if (classStrs.length() > 1) {
                QString baseClass = classStrs.at(1);
                int idx = q->idForClass(baseClass);
                if (idx == -1) {
                    qCCritical(QMSSTYLES_VISUALSTYLE_STYLE) << cls->name() << "attempting to inherit from non-existent class" << baseClass;
                    continue;
                }

                cls->setBaseClass(classes.at(idx));
            }
        }
    }

    // handle the insane inheritance
    void loadBCMAP()
    {
        wres::WinResource res = resourceTree.findResource("BCMAP", "BCMAP", "")->children().at(0);
        QByteArray data = QByteArray(res.offset(), res.size());

        quint32 count = qFromLittleEndian<quint32>(data.sliced(0, 4).constData());
        QList<int> parents;

        for (int i = 4; i < data.length(); i += 4) {
            int index = qFromLittleEndian<quint32>(data.sliced(i, 4).constData());
            // out of range (there's tons of 0xFFFFFFFF for whatever reason which i guess means a class won't use the BCMAP?)
            if (index >= count) {
                index = -1;
            }
            parents.append(static_cast<int>(index));
        }

        // the indices are offset by globals' index
        for (int i = globalsIdx; i < count; i++) {
            int idx = i + globalsIdx;
            if (idx > count) {
                return;
            }
            Class *cls = classes.at(idx);
            if (i < parents.length()) {
                int parent = parents.at(i);
                if (parent > 0) {
                    cls->setBaseClass(classes.at(parent + globalsIdx));
                }
            }
        }
    }

    void loadVMAP()
    {
        wres::WinResource res = resourceTree.findResource("VMAP", "VMAP", "")->children().at(0);
        QByteArray data = QByteArray(res.offset(), res.size());

        int offset = 0;
        while (offset < data.size()) {
            quint32 stringSize = qFromLittleEndian<quint32>(data.sliced(offset, 4).constData());

            int dataSize = sizeof(quint32) + stringSize * 2;
            int padding = qCeil((qreal)dataSize / 4.0) * 4 - dataSize;
            int nextOffset = offset + dataSize + padding;

            offset += sizeof(quint32);
            QString variantName;
            for (int i = 0; i < stringSize * 2; i += 2) {
                variantName.append(data.sliced(offset + i, 1).constData());
            }

            variants.append(variantName);
            offset = nextOffset;
        }
    }

    void readPropertyHeaders()
    {
        // TODO: optimize this somehow
        auto readProperties = [&](QString type, QString name) {
            wres::WinResource res = resourceTree.findResource(type.toStdString(), name.toStdString(), "")->children().at(0);
            QByteArray data(res.offset(), res.size());

            int offset = 0;
            while (offset < data.size()) {
                // see DOCUMENTATION.md for more info
                quint32 nameID     = qFromLittleEndian<quint32>(data.sliced(offset, 4).constData());
                quint32 typeID     = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection, 4).constData());
                quint32 classID    = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection * 2, 4).constData());
                quint32 partID     = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection * 3, 4).constData());
                quint32 stateID    = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection * 4, 4).constData());
                quint32 resourceId = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection * 5, 4).constData());
                quint32 reserved   = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection * 6, 4).constData());
                quint32 dataSize   = qFromLittleEndian<quint32>(data.sliced(offset + s_propheaderSection * 7, 4).constData());

                QByteArray propData{};
                // the ones that aren't 0x0 don't have any data that follows
                if (resourceId == 0x0) {
                    propData = data.sliced(offset + s_propheaderSize, dataSize);
                } else {
                    dataSize = 0;
                }

                int propertySize = s_propheaderSize + dataSize;
                int padding = qCeil((qreal)propertySize / 8.0) * 8 - propertySize;
                int nextOffset = offset + propertySize + padding;

                Class *parentClass = q->getClass((qint32)classID);
                if (!parentClass) { // this should be VERY unlikely
                    parentClass = new Class((qint32)classID, "");
                    classes.append(parentClass);
                }

                QString baseClassName;
                if (!readonly) {
                    const Class *baseClass = parentClass->baseClass();
                    while (baseClass) {
                        baseClassName = baseClass->name();
                        baseClass = baseClass->baseClass();
                    }
                }

                Part *parentPart = parentClass->getPart((int)partID, false);
                if (!parentPart) {
                    QString name;
                    if (!readonly) {
                        name = Definitions::self()->nameForPart(standard, parentClass->name(), partID, baseClassName);
                    }

                    parentPart = new Part((int)partID, name);
                    parentClass->addPart(parentPart);
                }

                State *parentState = parentPart->getState((int)stateID, false);
                if (!parentState) {
                    QString name;
                    if (!readonly) {
                        name = Definitions::self()->nameForState(standard, parentClass->name(), partID, stateID, baseClassName);
                    }

                    parentState = new State((int)stateID, name);
                    parentPart->addState(parentState);
                }

                PropertyId name = (PropertyId)nameID;
                PropertyId type = (PropertyId)typeID;

                Property *property = new Property(name, type, (qint32)resourceId);
                interpretPropData(propData, resourceId, property);
                parentState->addProperty(property);

                offset = nextOffset;
            }
        };

        // documentation crap or something
        readProperties("RMAP", "RMAP");

        // element properties
        readProperties("VARIANT", variants.first().toUpper());
    }

    // TODO: and this
    void interpretPropData(QByteArray data, quint32 resourceId, Property *property)
    {
        switch (property->type())
        {
            case PID_INTLIST: {
                QList<int> list;

                int count = qFromLittleEndian<int>(data.sliced(0, 4).constData());
                for (int i = 0; i < count; i++) {
                    list.append(qFromLittleEndian<int>(data.sliced(i * 4, 4).constData()));
                }

                if (property->name() == PID_TRANSITIONDURATIONS && standard >= SS_WINVISTA) {
                    property->setVariant(QVariant::fromValue(new TransitionDurations(list)));
                } else {
                    property->setVariant(QVariant::fromValue(list));
                }
                break;
            }

            case PID_COLORLIST: {
                QList<QColor> list;

                for (int i = 0; i < data.size(); i++) {
                    quint8 r = qFromLittleEndian<quint8>(data.sliced(i, 1).constData());
                    quint8 g = qFromLittleEndian<quint8>(data.sliced(i + 1, 1).constData());
                    quint8 b = qFromLittleEndian<quint8>(data.sliced(i + 2, 1).constData());

                    list.append(QColor::fromRgb(r, g, b));
                }

                property->setVariant(QVariant::fromValue(list));
                break;
            }

            case PID_STRING: {
                QString string;
                int charCount = data.size();

                for (int i = 0; i < charCount - 1; i += 2) {
                    string.append(data.sliced(i, 1).constData());
                }

                property->setVariant(string);
                break;
            }

            case PID_FILENAME: {
                property->setVariant(resourceId);

                QString groupName;
                QString fileType;
                if (standard <= SS_WINVISTAB2) {
                    groupName = "2"; // Bitmap
                    fileType = "BMP";
                } else {
                    groupName = "IMAGE";
                    fileType = "PNG";
                }

                wres::WinResource imageRes;
                wres::WinResource *parent = resourceTree.findResource(groupName.toStdString(), std::to_string(resourceId), "");
                if (parent && parent->children().size() > 0) {
                    imageRes = parent->children().at(0);
                } else {
                    break;
                }

                QByteArray imageData(imageRes.offset(), imageRes.size());

                QList<quint8> pixelAlpha;
                if (standard <= SS_WINVISTAB2) {
                    imageData = dibToBmp(imageData, &pixelAlpha);
                }

                QImage image;
                image.loadFromData(imageData, fileType.toUtf8().constData());
                if (image.isNull()) {
                    break;
                }

                if (standard <= SS_WINVISTAB2) {
                    image.reinterpretAsFormat(QImage::Format_ARGB32);
                    image.flip(Qt::Vertical);

                    int i = 0;
                    for (int y = 0; y < image.height(); y++) {
                        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
                        for (int x = 0; x < image.width(); x++) {
                            if (i < pixelAlpha.size()) {
                                QColor color = QColor::fromRgba(line[x]);
                                color.setAlpha(pixelAlpha[i++]);
                                line[x] = color.rgba();
                            }
                        }
                    }

                    image.flip(Qt::Vertical);
                    image.reinterpretAsFormat(QImage::Format_ARGB32_Premultiplied);
                } else {
                    image.reinterpretAsFormat(QImage::Format_ARGB32_Premultiplied);
                }

                property->setResource(QPixmap::fromImage(image));
                break;
            }

            case PID_BITMAPREF:
            case PID_DISKSTREAM: {
                property->setVariant(resourceId);
                // DISKSTREAM is BAMLSTREAM
                // BITMAPREF is PNGSTREAM
                if (standard < SS_WINVISTAB2 && property->type() != PID_BITMAPREF) {
                    break;
                }

                QString groupName;
                if (standard < SS_WINLONGHORN_4039) {
                    groupName = "BLOB";
                } else {
                    groupName = "STREAM";
                }

                wres::WinResource streamRes = resourceTree.findResource(groupName.toStdString(), std::to_string(resourceId), "")->children().at(0);
                QByteArray imageData(streamRes.offset(), streamRes.size());

                QImage image;
                image.loadFromData(imageData, "PNG");
                if (image.isNull()) {
                    break;
                }

                property->setResource(QPixmap::fromImage(image));
                break;
            }

            // TODO: look into what this is
            case PID_FILENAME_LITE:
                break;

            case PID_FONT: {
                QString string;
                auto it = stringtable.find(resourceId);
                if (it != stringtable.end()) {
                    string = it.value();
                    property->setVariant(string);
                } else {
                    property->setVariant(resourceId);
                    break;
                }

                bool antialiased = string.contains("Quality:Cleartype", Qt::CaseInsensitive);
                bool bold = string.contains("bold", Qt::CaseInsensitive);
                bool underlined = string.contains("underline", Qt::CaseInsensitive);

                QStringList split = string.split(", ");
                if (split.size() < 2) {
                    break;
                }

                QString family = split.first();
                int pointSize = split.at(1).toInt();

                QFont font(family, pointSize);
                font.setBold(bold);
                font.setUnderline(underlined);
                if (antialiased) {
                    font.setStyleStrategy(QFont::PreferAntialias);
                } else {
                    font.setStyleStrategy(QFont::NoAntialias);
                }

                property->setResource(font);
                break;
            }

            case PID_INT:
            case PID_SIZE:
            case PID_ENUM:
            case PID_HIGHCONTRASTCOLORTYPE: {
                if (resourceId == 0x0) {
                    property->setVariant(qFromLittleEndian<quint32>(data.sliced(0, 4).constData()));
                } else {
                    property->setVariant(0);
                }
                break;
            }

            case PID_BOOLTYPE: {
                if (resourceId == 0x0) {
                    property->setVariant(qFromLittleEndian<bool>(data.sliced(0, 4).constData()));
                } else {
                    property->setVariant(false);
                }
                break;
            }

            case PID_COLOR: {
                if (resourceId == 0x0) {
                    quint8 r = qFromLittleEndian<quint8>(data.sliced(0, 1).constData());
                    quint8 g = qFromLittleEndian<quint8>(data.sliced(1, 1).constData());
                    quint8 b = qFromLittleEndian<quint8>(data.sliced(2, 1).constData());

                    property->setVariant(QColor::fromRgb(r, g, b));
                } else {
                    property->setVariant(QColor());
                }
                break;
            }

            case PID_POSITION: {
                if (resourceId == 0x0) {
                    int x = qFromLittleEndian<int>(data.sliced(0, 4).constData());
                    int y = qFromLittleEndian<int>(data.sliced(4, 4).constData());

                    property->setVariant(QVariant::fromValue(QPoint(x, y)));
                } else {
                    property->setVariant(QVariant::fromValue(QPoint()));
                }
                break;
            }

            case PID_RECTTYPE: {
                if (resourceId == 0x0) {
                    int x = qFromLittleEndian<int>(data.sliced(0, 4).constData());
                    int y = qFromLittleEndian<int>(data.sliced(4, 4).constData());
                    int w = qFromLittleEndian<int>(data.sliced(8, 4).constData());
                    int h = qFromLittleEndian<int>(data.sliced(12, 4).constData());

                    property->setVariant(QVariant::fromValue(QRect(x, y, w - x, h - y)));
                } else {
                    property->setVariant(QVariant::fromValue(QRect()));
                }
                break;
            }

            case PID_MARGINS: {
                if (resourceId == 0x0) {
                    int l = qFromLittleEndian<int>(data.sliced(0, 4).constData());
                    int r = qFromLittleEndian<int>(data.sliced(4, 4).constData());
                    int t = qFromLittleEndian<int>(data.sliced(8, 4).constData());
                    int b = qFromLittleEndian<int>(data.sliced(12, 4).constData());

                    property->setVariant(QVariant::fromValue(QMargins(l, t, r, b)));
                } else {
                    property->setVariant(QVariant::fromValue(QMargins()));
                }
                break;
            }

            default: {
                if (resourceId == 0x0) {
                    property->setVariant(data);
                }
                break;
            }

        }
    }

    // this is such a mess
    void handlePropertiesInheritance()
    {
        for (Class *cls : classes) {
            for (Part *part : cls->parts()) {
                for (State *state : part->states()) {

                    State *common = nullptr;
                    State *stateCommon = nullptr;
                    State *baseState = nullptr;

                    if (cls->name() != "globals" && part->id() == 0 && state->id() == 0) {
                        // globals -> Common Properties
                        int globalsIdx = q->idForClass("globals");
                        common = q->getState(globalsIdx, 0, 0);
                    } else if (part->id() == 0 && state->id() != 0) {
                        // Common Properties -> (Common/State)
                        common = q->getState(cls->id(), 0, 0);
                    } else if (part->id() != 0 && state->id() == 0) {
                        // Common Properties -> Common
                        common = q->getState(cls->id(), 0, 0);
                    } else if (part->id() != 0 && state->id() != 0) {
                        // Common -> State
                        common = q->getState(cls->id(), part->id(), 0);
                        // (Common Properties/State) -> State
                        stateCommon = q->getState(cls->id(), 0, state->id());
                    }

                    if (cls->baseClass()) {
                        baseState = q->getState(cls->baseClass()->id(), part->id(), state->id());
                    }

                    if (common) {
                        state->properties()->setSecondFallback(common->properties());
                    }
                    if (stateCommon) {
                        state->properties()->setFirstFallback(stateCommon->properties());
                    }
                    if (baseState) {
                        state->properties()->setThirdFallback(baseState->properties());
                    }
                }
            }
        }
    }

    void saveCMAP()
    {
        QByteArray newClassMap;
        QDataStream dataStream(&newClassMap, QIODeviceBase::ReadWrite);
        dataStream.setByteOrder(QDataStream::LittleEndian);

        for (Class *cls : classes) {
            dataStream << cls->name();
            dataStream.skipRawData(4);
        }

        // TODO: inheritance
    }

    void saveProperties()
    {
        QByteArray newPropertyMap;
        QDataStream dataStream(&newPropertyMap, QIODeviceBase::ReadWrite);
        dataStream.setByteOrder(QDataStream::LittleEndian);

        for (Class *cls : classes) {
            for (Part *part : cls->parts()) {
                for (State *state : part->states()) {
                    for (Property *property : state->properties()->internalList()) {
                        dataStream << (quint32)property->name();
                        dataStream << (quint32)property->type();
                        dataStream << (quint32)cls->id();
                        dataStream << (quint32)part->id();
                        dataStream << (quint32)state->id();
                        dataStream << (quint32)property->resourceId();

                        // reserved
                        dataStream << (quint32)0x0;

                        int dataSize = 0;
                        switch (property->type())
                        {
                            case PID_INTLIST: {
                                QList<int> list = property->variant().value<QList<int>>();
                                int count = list.size();

                                dataSize = count * sizeof(quint32);
                                dataStream << (quint32)dataSize;
                                for (int i = 0; i < count; i++) {
                                    dataStream << (quint32)list[i];
                                }

                                break;
                            }

                            case PID_COLORLIST: {
                                QList<QColor> list = property->variant().value<QList<QColor>>();
                                int count = list.size();

                                dataSize = count * sizeof(quint8);
                                dataStream << (quint32)dataSize;
                                for (int i = 0; i < count; i++) {
                                    QColor color = list[i];
                                    dataStream << (quint8)color.red();
                                    dataStream << (quint8)color.green();
                                    dataStream << (quint8)color.blue();
                                }

                                break;
                            }

                            case PID_STRING: {
                                QString string = property->variant().value<QString>();

                                dataSize = string.size() * sizeof(quint8);
                                dataStream << (quint32)dataSize;
                                dataStream << string;

                                break;
                            }

                            case PID_INT:
                            case PID_SIZE:
                            case PID_ENUM:
                            case PID_HIGHCONTRASTCOLORTYPE: {
                                dataSize = sizeof(quint32);
                                dataStream << (quint32)dataSize;
                                dataStream << (quint32)property->variant().value<int>();
                                break;
                            }

                            case PID_BOOLTYPE: {
                                dataSize = sizeof(quint32);
                                dataStream << (quint32)dataSize;
                                dataStream << (quint32)property->variant().value<bool>();
                                break;
                            }

                            case PID_COLOR: {
                                dataSize = sizeof(quint8) * 3;
                                dataStream << (quint32)dataSize;

                                QColor color = property->variant().value<QColor>();
                                dataStream << (quint8)color.red();
                                dataStream << (quint8)color.green();
                                dataStream << (quint8)color.blue();

                                break;
                            }

                            case PID_POSITION: {
                                dataSize = sizeof(quint32) * 2;
                                dataStream << (quint32)dataSize;

                                QPoint point = property->variant().value<QPoint>();
                                dataStream << (quint32)point.x();
                                dataStream << (quint32)point.y();

                                break;
                            }

                            case PID_RECTTYPE: {
                                dataSize = sizeof(quint32) * 4;
                                dataStream << (quint32)dataSize;

                                QRect rect = property->variant().value<QRect>();
                                dataStream << (quint32)rect.x();
                                dataStream << (quint32)rect.y();
                                dataStream << (quint32)rect.width();
                                dataStream << (quint32)rect.height();

                                break;
                            }

                            case PID_MARGINS: {
                                dataSize = sizeof(quint32) * 4;
                                dataStream << (quint32)dataSize;

                                QMargins margins = property->variant().value<QMargins>();
                                dataStream << (quint32)margins.left();
                                dataStream << (quint32)margins.right();
                                dataStream << (quint32)margins.top();
                                dataStream << (quint32)margins.bottom();

                                break;
                            }

                            default: {
                                dataStream << (quint32)dataSize;
                                break;
                            }
                        }

                        int propertySize = s_propheaderSize + dataSize;
                        int padding = qMin(4, qCeil((qreal)propertySize / 8.0) * 8 - propertySize);
                        dataStream.skipRawData(newPropertyMap.size() + propertySize + padding);
                    }
                }
            }
        }
    }

    void loadVersion()
    {
        bool fDWMTouch = false;
        bool fDWMPen = false;
        bool fSmallTravelFwd = false;
        bool fShowDesktop8 = false;
        bool fW8Taskband = false;
        bool fQueryBuilder = false;
        bool fTaskBand2Light_Taskband2 = false;
        bool fWizard05 = false;
        bool fAeroWizard = false;
        bool fAnimation = false;
        bool fCredDialog = false;
        bool fTaskDialog = false;

        for (Class *cls : classes) {
            if (cls->name() == "DWMTouch") {
                fDWMTouch = true;
            } else if (cls->name() == "DWMPen") {
                fDWMPen = true;
            } else if (cls->name() == "SmallTravelFwd::AnimationButton") {
                fSmallTravelFwd = true;
            } else if (cls->name() == "ShowDesktop8::ShowDesktop") {
                fShowDesktop8 = true;
            } else if (cls->name() == "W8::TaskbandExtendedUI") {
                fW8Taskband = true;
            } else if (cls->name() == "QueryBuilder") {
                fQueryBuilder = true;
            } else if (cls->name() == "DarkMode::TaskManager") {
                fTaskBand2Light_Taskband2 = true;
            } else if (cls->name().contains("Wizard05")) {
                fWizard05 = true;
            } else if (cls->name() == "Animation") {
                fAnimation = true;
            } else if (cls->name() == "AeroWizard") {
                fAeroWizard = true;
            } else if (cls->name() == "CredDialog") {
                fCredDialog = true;
            } else if (cls->name() == "TaskDialog") {
                fTaskDialog = true;
            }
        }

        if (fTaskBand2Light_Taskband2) {
            standard = SS_WIN11;
        } else if (fShowDesktop8) {
            standard = SS_WIN8DP;
        } else if (fW8Taskband) {
            standard = SS_WIN8;
        } else if (fDWMTouch || fDWMPen) {
            standard = SS_WIN10;
        } else if (fCredDialog) {
            standard = SS_WINVISTAB2;
        } else if (fQueryBuilder) {
            standard = SS_WINVISTA;
        } else if (fWizard05) {
            if (fAeroWizard) {
                standard = SS_WINVISTAB1;
            } else if (fTaskDialog) {
                standard = SS_WINLONGHORN_O13;
            } else if (fAnimation) {
                standard = SS_WINLONGHORN_4074;
            } else if (fSmallTravelFwd) {
                standard = SS_WINLONGHORN_4039;
            } else {
                standard = SS_WINLONGHORN_4008;
            }
        } else {
            standard = SS_WIN7;
        }

        return;
    }

    bool invalid;

    QString name = "";
    QString path = "";
    StyleStandard standard = SS_UNKNOWN;

    bool readonly;
    QList<Class *> classes;
    int globalsIdx;
    QList<QString> variants;
    QHash<int, QString> stringtable;

    wres::WinLibrary resourceTree;

    QHash<PropertyHashId, Property *> cachedProperties;
    QHash<QString, int> cachedIds;

    Style *q;
};

Style::Style(const QString &name, const QString &path, const bool readonly, QObject *parent)
    : QObject(parent)
    , d(std::make_unique<StylePrivate>(this, name, path, readonly))
{
    if (!(d->resourceTree.isLoaded() && d->resourceTree.isValid() && d->resourceTree.isPEBinary())) {
        qCCritical(QMSSTYLES_VISUALSTYLE_STYLE) << "Failed to load PE binary structure";
        d->invalid = true;
        Q_EMIT invalidChanged();
        return;
    }
}

Style::~Style()
{
    d.reset();
}

bool Style::invalid()
{
    return d->invalid;
}

QString Style::name() const
{
    return d->name;
}

QString Style::path() const
{
    return d->path;
}

bool Style::isReadonly() const
{
    return d->readonly;
}

StyleStandard Style::standard() const
{
    return d->standard;
}

const QList<Class *> &Style::classes() const
{
    return d->classes;
}

const QList<QString> &Style::variantNames() const
{
    return d->variants;
}

const QHash<int, QString> &Style::stringTable() const
{
    return d->stringtable;
}

int Style::idForClass(QString name)
{
    int id = -1;
    if (d->readonly && d->cachedIds.contains(name)) {
        id = d->cachedIds.find(name).value();
    } else {
        auto it = std::find_if(d->classes.begin(), d->classes.end(), [&](Class *cls) {
            return cls->name().compare(name, Qt::CaseInsensitive) == 0;
        });

        if (it != d->classes.end()) {
            id = (*it)->id();
        }

        if (d->readonly) {
            d->cachedIds.insert(name, id);
        }
    }

    return id;
}

PropertyId Style::idForProperty(QString property)
{
    QString name("PID_" + property);
    return (PropertyId)QMetaEnum::fromType<PropertyId>().keyToValue(name.toUtf8().constData());
}

Class *Style::getClass(int classID)
{
    if (classID >= d->classes.length()) {
        return nullptr;
    }
    return d->classes.at(classID);
}

Part *Style::getPart(int classID, int partID)
{
    Class *cls = getClass(classID);
    if (!cls) {
        return nullptr;
    }
    return cls->getPart(partID, !d->readonly);
}

State *Style::getState(int classID, int partID, int stateID)
{
    Part *part = getPart(classID, partID);
    if (!part) {
        return nullptr;
    }
    return part->getState(stateID, !d->readonly);
}

Property *Style::getProperty(int classID, int partID, int stateID, PropertyId nameID)
{
    Property *property = nullptr;

    if (!d->readonly) {
        State *state = getState(classID, partID, stateID);
        if (!state) {
            return nullptr;
        }

        property = state->properties()->get(nameID, true);
    } else {
        PropertyHashId id{classID, partID, stateID, nameID};
        if (d->cachedProperties.contains(id)) {
            property = d->cachedProperties.find(id).value();
        } else {
            Class *originalCls = getClass(classID);
            if (!originalCls) {
                return nullptr;
            }

            const Class *cls = originalCls;
            int targetPartID = partID;
            int targetStateID = stateID;

            bool stop = false;
            do {
                Part *part = nullptr;
                {
                    if (cls->hasPart(targetPartID)) {
                        part = cls->getPart(targetPartID, false);
                    } else if (targetPartID != 0) {
                        // look for common properties part and restart the loop
                        targetPartID = 0;
                        continue;
                    } else if (cls->baseClass()) {
                        cls = cls->baseClass();
                        targetPartID = partID;
                        continue;
                    }

                    if (!part) {
                        stop = true;
                        continue;
                    }
                }

                State *state = nullptr;
                {
                    if (part->hasState(targetStateID)) {
                        state = part->getState(targetStateID, false);
                    } else if (targetStateID != 0) {
                        // look for common state and restart the loop
                        targetStateID = 0;
                        continue;
                    } else if (targetPartID != 0) {
                        targetPartID = 0;
                        targetStateID = stateID;
                        continue;
                    } else if (cls->baseClass()) {
                        cls = cls->baseClass();
                        targetPartID = partID;
                        targetStateID = stateID;
                        continue;
                    }

                    if (!state) {
                        stop = true;
                        continue;
                    }
                }

                property = state->properties()->get(nameID, true);
                if (!property) {
                    if (targetStateID != 0 && targetPartID != 0) {
                        targetStateID = 0;
                        continue;
                    } else if (targetStateID == 0 && targetPartID != 0) {
                        targetPartID = 0;
                        targetStateID = stateID;
                        continue;
                    } else if (targetPartID == 0 && targetStateID != 0) {
                        targetStateID = 0;
                        continue;
                    } else if (cls->baseClass()) {
                        cls = cls->baseClass();
                        targetPartID = partID;
                        targetStateID = stateID;
                        continue;
                    }
                }

                stop = true;
            } while (!stop);

            d->cachedProperties.insert(id, property);
        }
    }

    return property;
}

bool Style::load()
{    
    if (d->invalid) {
        qCWarning(QMSSTYLES_VISUALSTYLE_STYLE) << "Trying to load an invalid msstyles";
        return false;
    }

    d->loadStringTables();

    d->loadCMAP();

    d->loadVersion();

    d->loadBCMAP();
    d->loadVMAP();
    d->readPropertyHeaders();
    // if we're faking the structure then handle inheritance normally
    if (!d->readonly) {
        d->handlePropertiesInheritance();
    }

    Q_EMIT loaded();
    return true;
}

// TODO
bool Style::save()
{
    if (d->invalid) {
        qCWarning(QMSSTYLES_VISUALSTYLE_STYLE) << "Attempting to save an invalid msstyles";
        return false;
    }

    if (d->readonly) {
        qCWarning(QMSSTYLES_VISUALSTYLE_STYLE) << "Attempted to save a read-only msstyles";
        return false;
    }

    d->saveCMAP();
    d->saveProperties();

    Q_EMIT saved();
    return true;
}

}
