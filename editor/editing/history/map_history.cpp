#include "map_history.h"
#include <utility>

MapHistory::MapHistory(QObject *parent)
	: QObject(parent)
{
}

void MapHistory::push(Map &map)
{
	std::vector<Map> &history = histories[&map];
	history.push_back(map);
	if (history.size() > MAX_UNDO_STEPS) {
		history.erase(history.begin());
	}
	emit undo_availability_changed(true);
}

void MapHistory::undo(Map &map)
{
	auto it = histories.find(&map);
	if (it == histories.end() || it->second.empty()) {
		return;
	}
	map = std::move(it->second.back());
	it->second.pop_back();
	emit undo_availability_changed(can_undo(map));
}

void MapHistory::clear()
{
	histories.clear();
	emit undo_availability_changed(false);
}

bool MapHistory::can_undo(Map &map) const
{
	auto it = histories.find(&map);
	return it != histories.end() && !it->second.empty();
}
