/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "version.h"

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QFile>
#include <QString>
#include <QtLogging>
#include <QDir>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonObject>
#include <QList>

#include <wres/winlibrary.h>

static QDir s_outputDir = QDir::current();

struct EnumerationValue
{
	int id = -1;
	QString name = "";

	friend QDebug operator<<(QDebug debug, const EnumerationValue &enu)
	{
		QDebugStateSaver saver(debug);
		debug.nospace() << "Enumeration Value " << enu.name << " (" << enu.id << ')';
		return debug;
	}
};

struct Enumeration
{
	QString name = "";
	QList<EnumerationValue> values;

	friend QDebug operator<<(QDebug debug, const Enumeration &enu)
	{
		QDebugStateSaver saver(debug);
		debug.nospace() << "Enumeration " << enu.name;
		for (const EnumerationValue &val : enu.values) {
			debug << '\n' << val;
		}
		return debug;
	}
};

struct PropertyType
{
	int id = -1;
	QString name = "";

	friend QDebug operator<<(QDebug debug, const PropertyType &prop)
	{
		QDebugStateSaver saver(debug);
		debug.nospace() << "Property Type " << prop.name << " (" << prop.id << ')';
		return debug;
	}
};

struct Property
{
	int id = -1;
	QString name = "";
	QString type = "";

	friend QDebug operator<<(QDebug debug, const Property &prop)
	{
		QDebugStateSaver saver(debug);
		debug.nospace() << "Property " << prop.name << " (" << prop.id << ", " << prop.type << ')';
		return debug;
	}
};

struct State
{
	int id;
	QString name;
};

struct Part
{
	int id;
	QString name;
	QList<State> states;
};

struct Class
{
	QString name;
	QList<Part> parts;
};

bool dumpEnums(QList<Enumeration> list, QString filename = "enums.txt")
{
	QFile file(s_outputDir.absolutePath() + "/" + filename);
	if (!file.open(QIODeviceBase::WriteOnly)) {
		return false;
	}

	QTextStream stream(&file);
	stream << QString::number(list.size()) << " enumerations:\n\n";

	for (const Enumeration &enumeration : list) {
		stream << enumeration.name << ":\n";
		for (const EnumerationValue &val : enumeration.values) {
			stream << val.id << " - " << val.name << '\n';
		}
		stream << '\n';
	}

	file.close();
	return true;
}

bool dumpPropTypes(QList<PropertyType> list)
{
	QFile file(s_outputDir.absolutePath() + "/propertytypes.txt");
	if (!file.open(QIODeviceBase::WriteOnly)) {
		return false;
	}

	QTextStream stream(&file);
	stream << QString::number(list.size()) << " types:\n\n";

	for (const PropertyType &type : list) {
		stream << type.id << " - " << type.name << '\n';
	}

	file.close();
	return true;
}

bool dumpProps(QList<Property> list)
{
	QFile file(s_outputDir.absolutePath() + "/properties.txt");
	if (!file.open(QIODeviceBase::WriteOnly)) {
		return false;
	}

	QTextStream stream(&file);
	stream << QString::number(list.size()) << " properties:\n\n";

	for (const Property &prop : list) {
		stream << prop.id << " - " << prop.name << " - " << prop.type << '\n';
	}

	file.close();
	return true;
}

bool dumpClass(QMap<QString, QList<Enumeration>> map)
{
	for (auto [key, value] : map.asKeyValueRange()) {
		if (!dumpEnums(value, key + ".txt")) {
			return false;
		}
	}

	return true;
}

bool saveDefinitions(QJsonObject definitions, QString filename)
{
	QFile file(s_outputDir.absolutePath() + "/" + filename);
	if (!file.open(QIODeviceBase::WriteOnly)) {
		return false;
	}

	QJsonDocument document(definitions);
	QByteArray data = document.toJson();

	QDataStream stream(&file);
	stream.setByteOrder(QDataStream::LittleEndian);
	stream.writeRawData(data.constData(), data.size());

	return true;
}

int main(int argc, char **argv)
{
	QCoreApplication app(argc, argv);
	app.setApplicationVersion(VERSION);

	QCommandLineParser parser;
	parser.addHelpOption();
	parser.addVersionOption();

	parser.setApplicationDescription("Generate a Qmsstyles Definitions file out of an msstyles.");
	parser.addPositionalArgument("file", "The msstyles file to pull the STBLs from.");

	parser.addOption({"dump", "Dumps all the parsed symbol data into text files. Useful for checking available properties/enumerations."});
	parser.addOption({"output", "Sets the folder name where all data will be outputted.", "folder"});
	parser.addOption({"name", "Sets the name in the definition file's metatada.", "string"});
	parser.addOption({"author", "Sets the author in the definition file's metatada.", "string"});
	parser.addOption({"desc", "Sets the description in the definition file's metadata.", "string"});

	parser.process(app);

	if (parser.positionalArguments().size() < 1) {
		parser.showHelp(-1);
	}

	// parser's showVersion() exits the app
	qInfo() << "stbl2qmsstyles" << VERSION;

	wres::WinLibrary resourceTree(parser.positionalArguments().first().toStdString());
	if (!(resourceTree.isLoaded() && resourceTree.isValid() && resourceTree.isPEBinary())) {
		qCritical() << "Could not load msstyles";
		return -1;
	}

	QList<QByteArray> stblArrays;

	int i = 0;
	while (true) {
		QString name = "STBL";
		if (i++ < 10) {
			name += "0";
		}
		name += QString::number(i);

		wres::WinResource *parent = resourceTree.findResource("STBL", name.toStdString() , "");
		if (parent) {
			const wres::WinResource stblRes = parent->children().at(0);
			stblArrays.append(QByteArray(stblRes.offset(), stblRes.size()));
		} else {
			break;
		}
	}

	if (stblArrays.isEmpty()) {
		qCritical() << "This msstyles does not contain any STBLs";
		return -1;
	}

	if (parser.isSet("output")) {
		QDir dir(QDir::currentPath() + "/" + parser.value("output"));
		if (!dir.exists()) {
			QDir::current().mkdir(parser.value("output"));
			dir.refresh();
		}

		s_outputDir = dir;
	}

	QList<Enumeration> enums;
	QList<PropertyType> propTypes;
	QList<Property> props;
	QMap<QString, QList<Enumeration>> classEnums;

	for (int i = 0; i < stblArrays.size(); i++) {
		qInfo() << "Parsing STBL" << i;
		QTextStream stream(stblArrays[i]);

		bool reachedPropertyDefs = false;
		bool reachedClassEnumsDefs = false;
		bool readParts = false;
		QString currentClass = "";

		QString line = stream.readLine();
		line.remove(0, 2);
		line.replace(",,", ",");

		QStringList commaSep = line.split(",");
		if (commaSep.size() != 4) {
			reachedPropertyDefs = true;
		}

		if (commaSep.size() == 1) {
			reachedClassEnumsDefs = true;
		}

		if (!reachedPropertyDefs) {
			qInfo() << "Extracting enumerations...";
		}
		while (true) {
			QString name = commaSep[0];
			if (commaSep.size() == 1) {
				if (!reachedClassEnumsDefs) {
					reachedClassEnumsDefs = true;
				}
				qInfo() << "Extracting class" << name << "parts and states...";
				currentClass = name;
				readParts = false;

				line = stream.readLine();
				line.remove(0, 2);
				line.replace(",,", ",");

				commaSep = line.split(",");
				continue;
			}

			if (reachedClassEnumsDefs) {
				if (line.contains("ENUMDEF,ENUMDEF")) {
					if (!readParts) {
						name = "PARTS";
						readParts = true;
					} else {
						name.replace("STATES", "");
					}
					classEnums[currentClass].append({name});
				} else if (line.contains("ENUMVAL", Qt::CaseInsensitive)) {
					QList<Enumeration> &classEnum = classEnums[currentClass];
					classEnum[classEnum.size() - 1].values.append({commaSep[3].toInt(), name});
				}
			} else {
				if (!reachedPropertyDefs) {
					if (line.contains("ENUMDEF,ENUMDEF") && commaSep.size() == 4) {
						enums.append({name});
					} else if (line.contains("ENUMVAL") && commaSep.size() == 5) {
						enums[enums.size() - 1].values.append({commaSep[3].toInt(), name});
					} else {
						qInfo() << "Extracting properties...";
						reachedPropertyDefs = true;
					}
				}

				if (reachedPropertyDefs) {
					QString type = commaSep[1];
					int id = commaSep[2].toInt();

					if (name == type) {
						propTypes.append({id, name});
					} else {
						props.append({id, name, type});
					}
				}
			}

			if (stream.atEnd()) {
				break;
			}

			line = stream.readLine();
			line.remove(0, 2);
			line.replace(",,", ",");

			commaSep = line.split(",");
		}
	}

	if (parser.isSet("dump")) {
		qInfo() << "Dumping enumerations...";
		if (!dumpEnums(enums)) {
			qCritical() << "Could not dump enums!";
		}

		qInfo() << "Dumping property types...";
		if (!dumpPropTypes(propTypes)) {
			qCritical() << "Could not dump property types!";
		}

		qInfo() << "Dumping properties...";
		if (!dumpProps(props)) {
			qCritical() << "Could not dump properties!";
		}

		qInfo() << "Dumping classes, parts and states...";
		if (!dumpClass(classEnums)) {
			qCritical() << "Could not dump!";
		}
	}

	auto strWeirdLower = [](const QString &string) -> QString {
		QString lower = string;
		QChar firstChar = lower[0];
		lower = lower.toLower();
		lower[0] = firstChar;
		return lower;
	};

	QList<Class> classes;
	QString targetStandard = "Unknown";
	qInfo() << "Mapping states to parts...";
	for (auto [className, enums] : classEnums.asKeyValueRange()) {
		Class cls{strWeirdLower(className)};

		if (targetStandard == "Unknown") {
			if (className.contains("Animation", Qt::CaseInsensitive)) {
				targetStandard = "WinLonghorn_4074";
			} else if (className.contains("PresentationFramework", Qt::CaseInsensitive)) {
				targetStandard = "WinLonghorn_4039";
			} else if (className.contains("CredDialog", Qt::CaseInsensitive)) {
				targetStandard = "WinVistaB2";
			} else if (className.contains("AeroWizard", Qt::CaseInsensitive)) {
				targetStandard = "WinVistaB1";
			} else if (className.contains("Wizard05", Qt::CaseInsensitive)) {
				targetStandard = "WinLonghorn_4008";
			}
		}

		QMap<QString, int> partsMap;
		for (const Enumeration &group : enums) {
			if (group.name == "PARTS") {
				for (const EnumerationValue &partEnum : group.values) {
					QString name = strWeirdLower(partEnum.name);

					cls.parts.append({partEnum.id, name});
					partsMap.insert(name, partEnum.id);
				}
			} else if (group.name == className) {
				Part part{0, "Default"};
				for (const EnumerationValue &stateEnum : group.values) {
					part.states.append({stateEnum.id, strWeirdLower(stateEnum.name)});
				}

				cls.parts.append(part);
				partsMap.insert(part.name, part.id);
			} else {
				for (auto [partName, partId] : partsMap.asKeyValueRange()) {
					if (partName.contains(group.name, Qt::CaseInsensitive)) {
						for (const EnumerationValue &stateEnum : group.values) {
							Part &part = cls.parts[partId - 1];
							part.states.append({stateEnum.id, strWeirdLower(stateEnum.name)});
						}
					}
				}
			}
		}

		classes.append(cls);
	}
	qInfo() << "Target standard is:" << targetStandard;

	qInfo() << "Generating definitions...";
	QJsonObject definitions;
	{
		// metadata
		definitions["Name"] = parser.value("name");

		if (!parser.isSet("desc")) {
			definitions["Description"] = "Generated with stbl2qmsstyles.";
		} else {
			definitions["Description"] = parser.value("desc");
		}

		definitions["TargetStandard"] = targetStandard;
		definitions["Author"] = parser.value("author");

		// actual definitions
		QJsonObject map;
		for (const Class &cls : classes) {
			QJsonArray partsArray;
			for (const Part &part : cls.parts) {
				QJsonObject jsonPart;
				jsonPart["Id"] = QString::number(part.id);
				jsonPart["Name"] = part.name;

				QJsonObject states;
				for (const State &state : part.states) {
					states[QString::number(state.id)] = state.name;
				}
				if (!states.isEmpty()) {
					jsonPart["States"] = states;
				}

				if (!jsonPart.isEmpty()) {
					if (part.id == 0) {
						partsArray.prepend(jsonPart);
					} else {
						partsArray.append(jsonPart);
					}
				}
			}

			if (!partsArray.isEmpty()) {
				map[cls.name] = partsArray;
			}
		}
		definitions["Definitions"] = map;
	}

	qInfo() << "Saving definitions...";
	saveDefinitions(definitions, "definitions.json");

	qInfo() << "Finished.";
	return 0;
}
