#include "map_view.h"
#include "asset_path.h"
#include <QWidget>
#include <vector>
#include <QPainter>

MapView::MapView(Map &map)
	: map(map)
{
	setFixedSize(map.getWidth() * TILE_SIZE, map.getHeight() * TILE_SIZE);
}

void MapView::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	for (int y = 0; y < map.getHeight(); y++) {
		for (int x = 0; x < map.getWidth(); x++) {
			//Tile tile = map.getTile(x, y);
			// hacer funcion que determine la imagen de tile
			int pixelX = x * TILE_SIZE;
			int pixelY = y * TILE_SIZE;
			painter.fillRect(pixelX, pixelY, TILE_SIZE, TILE_SIZE,
					 Qt::green);
			painter.setPen(Qt::black);
			painter.drawRect(x, y, map.getWidth(), map.getWidth());
		}
	}
}

void MapView::refresh()
{
	update();
}
