#include "map_view.h"
#include "asset_path.h"
#include <QWidget>
#include <vector>
#include <QPainter>
#include <QPaintEvent>
#include <QMouseEvent>

MapView::MapView(Map *map, AssetsManager &assetsManager)
	: map(map)
	, assetsManager(assetsManager)
{
	updateMapSize();
}

void MapView::updateMapSize()
{
	setFixedSize(map->getWidth() * TILE_SIZE, map->getHeight() * TILE_SIZE);
}

void MapView::mousePressEvent(QMouseEvent *event)
{
	if (event->button() != Qt::LeftButton) {
		QWidget::mousePressEvent(event);
		return;
	}
	const QPoint position = event->position().toPoint();
	int tileX = position.x() / TILE_SIZE;
	int tileY = position.y() / TILE_SIZE;
	if (tileX < 0 || tileX >= map->getWidth() || tileY < 0 ||
	    tileY >= map->getHeight()) {
		return;
	}
	map->setTile(tileX, tileY, selectedTile);
	refresh();
}

void MapView::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	const QPixmap &ground =
		assetsManager.getPixMap(AssetPaths::Farm::Environment::Ground);
	for (int y = 0; y < map->getHeight(); y++) {
		for (int x = 0; x < map->getWidth(); x++) {
			Tile tile = map->getTile(x, y);
			int pixelX = x * TILE_SIZE;
			int pixelY = y * TILE_SIZE;
			QPixmap sprite_ground =
				ground.copy(tile.spriteX, tile.spriteY, 16, 16);
			painter.drawPixmap(pixelX, pixelY, TILE_SIZE, TILE_SIZE,
					   sprite_ground);
		}
	}
}

void MapView::setSelectedTile(const Tile &tile)
{
	selectedTile = tile;
}

void MapView::setMap(Map &newMap)
{
	map = &newMap;
	updateMapSize();
	updateGeometry();
	refresh();
}

void MapView::refresh()
{
	update();
}
