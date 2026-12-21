/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "definitions_p.h"

#include <QStandardPaths>
#include <QHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaEnum>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QtLogging>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(QMSSTYLESDEFINITIONS, "qmsstyles.private.definitions")

namespace Qmsstyles
{

struct SClassPartState
{
	StyleStandard targetStandard;
	bool standardOrLater;
	QString className;
	int partID;
	int stateID = -1;

	friend bool operator==(const SClassPartState &l, const SClassPartState &r) noexcept
	{
		return l.targetStandard == r.targetStandard && l.standardOrLater == r.standardOrLater &&
			   l.className.contains(r.className, Qt::CaseInsensitive) && l.partID == r.partID && l.stateID == r.stateID;
	}

	friend size_t qHash(const SClassPartState &obj, size_t seed = 0) noexcept
	{
		return qHashMulti(seed, obj.targetStandard, obj.standardOrLater, obj.className, obj.partID, obj.stateID);
	}
};

static QHash<SClassPartState, QString> s_partNamesHash;
static QHash<SClassPartState, QString> s_stateNamesHash;

Definitions *Definitions::self()
{
	static Definitions *s_instance = new Definitions();
	return s_instance;
}

QString Definitions::nameForPart(StyleStandard standard, QString className, int partID, QString baseClassName) const
{
	if (partID == 0) {
		return "Default";
	}

	auto attemptSearch = [&](StyleStandard st, bool later, QString cls) -> QString {
		auto it = s_partNamesHash.find({st, later, cls, partID, -1});
		if (it != s_partNamesHash.end()) {
			return it.value();
		}
		return "";
	};

	QString name;
	// attempt with base class instead if available
	if (!baseClassName.isEmpty()) {
		// really specific
		name = attemptSearch(standard, false, baseClassName);
		if (!name.isEmpty()) {
			return name;
		}

		// just matches
		name = attemptSearch(standard, true, baseClassName);
		if (!name.isEmpty()) {
			return name;
		}

		// generic
		name = attemptSearch(SS_UNKNOWN, true, baseClassName);
		return name;
	} else {
		// really specific
		name = attemptSearch(standard, false, className);
		if (!name.isEmpty()) {
			return name;
		}

		// just matches
		name = attemptSearch(standard, true, className);
		if (!name.isEmpty()) {
			return name;
		}

		// generic
		name = attemptSearch(SS_UNKNOWN, true, className);
		return name;
	}
}

QString Definitions::nameForState(StyleStandard standard, QString className, int partID, int stateID, QString baseClassName) const
{
	if (stateID == 0) {
		return "Common";
	}

	auto attemptSearch = [&](StyleStandard st, bool later, QString cls) -> QString {
		auto it = s_stateNamesHash.find({st, later, cls, partID, stateID});
		if (it != s_stateNamesHash.end()) {
			return it.value();
		}
		return "";
	};

	QString name;
	// attempt with base class instead if available
	if (!baseClassName.isEmpty()) {
		// really specific
		name = attemptSearch(standard, false, baseClassName);
		if (!name.isEmpty()) {
			return name;
		}

		// just matches
		name = attemptSearch(standard, true, baseClassName);
		if (!name.isEmpty()) {
			return name;
		}

		// generic
		name = attemptSearch(SS_UNKNOWN, false, baseClassName);
		return name;
	} else {
		// really specific
		name = attemptSearch(standard, false, className);
		if (!name.isEmpty()) {
			return name;
		}

		// just matches
		name = attemptSearch(standard, true, className);
		if (!name.isEmpty()) {
			return name;
		}

		// generic
		name = attemptSearch(SS_UNKNOWN, false, className);
		return name;
	}
}

Definitions::Definitions()
{
	QStringList availableLocations = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
	QStringList definitionPaths;

	for (const QString &path : availableLocations) {
		QDir definitionsDir(path + "/qmsstyles/definitions/");
		if (definitionsDir.exists()) {
			QFileInfoList files = definitionsDir.entryInfoList({"*.json"}, QDir::Files | QDir::Readable);

			for (const QFileInfo &info : files) {
				qDebug() << info;
				if (!definitionPaths.contains(info.absoluteFilePath())) {
					definitionPaths.append(info.absoluteFilePath());
				}
			}
		}
	}

	// half of the code is error handling lol
	for (const QString &path : definitionPaths) {
		QFile file(path);
		if (!file.open(QFile::ReadOnly)) {
			qCWarning(QMSSTYLESDEFINITIONS) << "could not read" << path;
			continue;
		}

		QByteArray jsonData = file.readAll();

		QJsonParseError jsonError;
		QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonData, &jsonError);
		if (jsonError.error != QJsonParseError::NoError) {
			qCWarning(QMSSTYLESDEFINITIONS) << "error while parsing" << path;
			qCWarning(QMSSTYLESDEFINITIONS) << jsonError.errorString();
			file.close();
			continue;
		}

		if (!jsonDoc.isObject()) {
			qCWarning(QMSSTYLESDEFINITIONS) << "could not parse" << path;
			qCWarning(QMSSTYLESDEFINITIONS) << "JSON document is not an object";
			file.close();
			continue;
		}

		QJsonObject jsonObj = jsonDoc.object();

		SClassPartState defId;
		// we don't use enums here because we want to let the author make their own definitions
		// in the case they add custom classes, like AeroShell (soon:tm:)
		if (QJsonValue v = jsonObj["TargetStandard"]; v.isString()) {
			QString standardString = "SS_" + v.toString().toUpper();

			// string to enum
			int enumId = QMetaEnum::fromType<StyleStandard>().keyToValue(standardString.replace("+", "").toUtf8().constData());
			if (enumId == -1) {
				defId.targetStandard = SS_UNKNOWN;
				defId.standardOrLater = false;
			} else {
				defId.targetStandard = (StyleStandard)enumId;
				defId.standardOrLater = standardString.back() == '+';
			}
		} else {
			qCWarning(QMSSTYLESDEFINITIONS) << "could not parse" << path;
			if (v.type() != QJsonValue::Null) {
				qCWarning(QMSSTYLESDEFINITIONS) << "TargetStandard key value must be of string type";
			} else {
				qCWarning(QMSSTYLESDEFINITIONS) << "Undefined TargetStandard key";
			}
			file.close();
			continue;
		}

		QJsonObject definitionsObj;
		if (QJsonValue v = jsonObj["Definitions"]; v.isObject()) {
			definitionsObj = v.toObject();
		} else {
			qCWarning(QMSSTYLESDEFINITIONS) << "could not parse" << path;
			if (v.type() != QJsonValue::Null) {
				qCWarning(QMSSTYLESDEFINITIONS) << "Invalid Definitions object";
			} else {
				qCWarning(QMSSTYLESDEFINITIONS) << "Undefined Definitions object";
			}
			file.close();
			continue;
		}

		// parts processing
		for (auto [className, partsVal] : definitionsObj.asKeyValueRange()) {
			defId.className = className.toString();
			defId.partID = -1;
			defId.stateID = -1;

			QJsonArray partsArray;
			if (partsVal.isArray()) {
				partsArray = partsVal.toArray();
			} else {
				qCWarning(QMSSTYLESDEFINITIONS) << "could not parse" << className << "in" << path;
				qCWarning(QMSSTYLESDEFINITIONS) << "Parts is not an array";
				continue;
			}

			int i = 0;
			for (const QJsonValue &partVal : partsArray) {
				if (!partVal.isObject()) {
					qCWarning(QMSSTYLESDEFINITIONS) << "could not parse part index" << i
												    << "of" << className << "in" << path;
					qCWarning(QMSSTYLESDEFINITIONS) << "Part is not an object";
					i++;
					continue;
				}
				QJsonObject partObj = partVal.toObject();

				int id;
				if (QJsonValue v = partObj["Id"]; v.isString()) {
					id = v.toString().toInt();
				} else {
					qCWarning(QMSSTYLESDEFINITIONS) << "could not parse part index" << i
													 << "of" << className << "in" << path;
					if (v.type() != QJsonValue::Null) {
						qCWarning(QMSSTYLESDEFINITIONS) << "Invalid part ID";
					} else {
						qCWarning(QMSSTYLESDEFINITIONS) << "Undefined ID";
					}
					i++;
					continue;
				}
				defId.partID = id;

				QString name;
				if (QJsonValue v = partObj["Name"]; v.isString()) {
					name = v.toString();
				} else {
					qCWarning(QMSSTYLESDEFINITIONS) << "could not parse part index" << i
												     << "of" << className << "in" << path;
					if (v.type() != QJsonValue::Null) {
						qCWarning(QMSSTYLESDEFINITIONS) << "Invalid part ID";
					} else {
						qCWarning(QMSSTYLESDEFINITIONS) << "Undefined ID";
					}
					continue;
				}
				defId.stateID = -1;

				s_partNamesHash[defId] = name;

				// states processing
				QJsonObject statesObj;
				if (QJsonValue v = partObj["States"]; v.isObject()) {
					statesObj = v.toObject();
				} else if (v.type() != QJsonValue::Null) {
					qCWarning(QMSSTYLESDEFINITIONS) << "could not parse states of part index" << i
													 << "," << className << "in" << path;
					qCWarning(QMSSTYLESDEFINITIONS) << "Invalid states object";
					continue;
				}

				for (auto [stateId, stateVal] : statesObj.asKeyValueRange()) {
					defId.stateID = stateId.toString().toInt();

					if (stateVal.isString()) {
						s_stateNamesHash[defId] = stateVal.toString();
					} else {
						qCWarning(QMSSTYLESDEFINITIONS) << "could not parse state" << defId.stateID
														 << "of part" << name << ","
														 << className << "in" << path;
						qCWarning(QMSSTYLESDEFINITIONS) << "Name is not of string type";
						continue;
					}
				}

				i++;
			}
		}
	}
}

}
