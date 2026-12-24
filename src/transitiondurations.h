/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#ifndef QMSSTYLESTRANSITIONDURATIONS_H
#define QMSSTYLESTRANSITIONDURATIONS_H

#include <QMetaType>
#include <QList>

namespace Qmsstyles
{

class TransitionDurationsPrivate;
class TransitionDurations
{
public:
	TransitionDurations();
	TransitionDurations(QList<int> list);
	~TransitionDurations();

	int durationCount() const;
	int durationsPerGroup() const;

	int enterDurationFor(int stateID) const;
	int leaveDurationFor(int stateID) const;

	QList<int> list() const;
	void setList(QList<int> list);

	TransitionDurations &operator=(const TransitionDurations &obj);

private:
	std::unique_ptr<TransitionDurationsPrivate> d;
	friend class TransitionDurationsPrivate;
};

}

#endif
