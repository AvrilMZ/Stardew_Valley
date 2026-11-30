#include "map_resize_controller.h"

MapResizeController::MapResizeController(QObject *parent)
	: QObject(parent)
{
}

bool MapResizeController::resize(Map &map, int width, int height)
{
	if (width < MIN_MAP_SIZE) {
		width = MIN_MAP_SIZE;
	}
	if (width > MAX_MAP_SIZE) {
		width = MAX_MAP_SIZE;
	}
	if (height < MIN_MAP_SIZE) {
		height = MIN_MAP_SIZE;
	}
	if (height > MAX_MAP_SIZE) {
		height = MAX_MAP_SIZE;
	}

	bool changed = false;
	while (map.get_width() < width) {
		map.insert_column(false);
		changed = true;
	}
	while (map.get_width() > width) {
		map.remove_column(false);
		changed = true;
	}
	while (map.get_height() < height) {
		map.insert_row(false);
		changed = true;
	}
	while (map.get_height() > height) {
		map.remove_row(false);
		changed = true;
	}
	return changed;
}
