/*
 * SPDX-FileCopyrightText: 2026 catpswin56 <catpswin5@proton.me>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#include "transitiondurations.h"

#include <QHash>

namespace Qmsstyles
{

struct Group
{
	int enterDuration;
	int leaveDuration;

	friend size_t qHash(const Group &obj, size_t seed = 0) noexcept
	{
		return qHashMulti(seed, obj.enterDuration, obj.leaveDuration);
	}
};

class TransitionDurationsPrivate
{
public:
	TransitionDurationsPrivate(TransitionDurations *q, QList<int> list = {})
		: q(q)
		, list(list)
	{
		refresh();
	}

	void refresh()
	{
		if (list.size() >= 1) {
			durationCount = list.at(0);
		} else {
			return;
		}

		if (list.size() >= 2) {
			durationsPerGroup = list.at(1);
		} else {
			return;
		}

		if (list.size() <= 4) {
			return;
		}

		int groupCount = qRound(qreal(durationCount - 1) / (qreal)durationsPerGroup);
		int stateID = 2;
		for (int i = 3; i - 3 < groupCount; i++) {
			int endIdx = i + (durationsPerGroup - 1);
			if (endIdx >= list.size()) {
				break;
			}

			Group group{list.at(i), list.at(endIdx)};
			durations[stateID++] = group;
		}
	}

	TransitionDurations *q;

	QList<int> list;
	int durationCount;
	int durationsPerGroup;
	QHash<int, Group> durations;
};

TransitionDurations::TransitionDurations()
	: d(std::make_unique<TransitionDurationsPrivate>(this))
{
}

TransitionDurations::TransitionDurations(QList<int> list)
	: d(std::make_unique<TransitionDurationsPrivate>(this, list))
{
}

TransitionDurations::~TransitionDurations()
{
	d.reset();
}

int TransitionDurations::durationCount() const
{
	return d->durationCount;
}

int TransitionDurations::durationsPerGroup() const
{
	return d->durationsPerGroup;
}

int TransitionDurations::enterDurationFor(int stateID) const
{
	int duration = 0;

	auto it = d->durations.find(stateID);
	if (it != d->durations.end()) {
		duration = it.value().enterDuration;
	}

	return duration;
}

int TransitionDurations::leaveDurationFor(int stateID) const
{
	int duration = 0;

	auto it = d->durations.find(stateID);
	if (it != d->durations.end()) {
		duration = it.value().leaveDuration;
	}

	return duration;
}

QList<int> TransitionDurations::list() const
{
	return d->list;
}

void TransitionDurations::setList(QList<int> list)
{
	d->list = list;
	d->refresh();
}

TransitionDurations &TransitionDurations::operator=(const TransitionDurations &obj)
{
	d->list = obj.d->list;
	d->durationCount = obj.d->durationCount;
	d->durationsPerGroup = obj.d->durationsPerGroup;
	d->durations = obj.d->durations;
	return *this;
}

}
