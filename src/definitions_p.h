/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESDEFINITIONS_H
#define QMSSTYLESDEFINITIONS_H

#include "symbols.h"

#include <QString>

namespace Qmsstyles
{

class Definitions
{
public:
	static Definitions *self();

	QString nameForPart(StyleStandard standard, QString className, int partID, QString baseClassName = {}) const;
	QString nameForState(StyleStandard standard, QString className, int partID, int stateID, QString baseClassName = {}) const;

private:
	Definitions();
};

}

#endif
