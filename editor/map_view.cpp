#include "map_view.h"
#include "asset_path.h"
#include <QWidget>
#include <vector>
#include <QPainter>
#include <QPaintEvent>
#include <QMouseEvent>
#include <stdexcept>

MapView::MapView(Map *map, SpriteSheet &sheet)
	: map(map)
	, sheet(sheet)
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
	if (selectedTile.layer == TileLayer::Entity) {
		try {
			map->addEntity(tileX, tileY, selectedTile);
		} catch (const std::out_of_range &) {
			return;
		}
	} else {
		map->setTile(tileX, tileY, selectedTile);
	}
	refresh();
}

void MapView::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	for (int y = 0; y < map->getHeight(); y++) {
		for (int x = 0; x < map->getWidth(); x++) {
			Tile tile = map->getTile(x, y);
			int pixelX = x * TILE_SIZE;
			int pixelY = y * TILE_SIZE;
			const QPixmap *sprite = sheet.getSprite(tile);
			if (sprite == nullptr) {
				painter.fillRect(pixelX, pixelY, TILE_SIZE,
						 TILE_SIZE, Qt::green);
				continue;
			}
			painter.drawPixmap(pixelX, pixelY, TILE_SIZE, TILE_SIZE,
					   *sprite);
			if (map->hasOverlayAt(x, y)) {
				Tile overlay = map->getOverlay(x, y);
				const QPixmap *overlaySprite =
					sheet.getSprite(overlay);
				if (overlaySprite != nullptr) {
					painter.drawPixmap(pixelX, pixelY,
							   TILE_SIZE, TILE_SIZE,
							   *overlaySprite);
				}
			}
		}
	}
	for (const MapEntity &entity : map->getEntities()) {
		const QPixmap *sprite = sheet.getSprite(entity.tile);
		if (sprite == nullptr) {
			continue;
		}
		painter.drawPixmap(entity.x * TILE_SIZE, entity.y * TILE_SIZE,
				   entity.tile.spriteWidth,
				   entity.tile.spriteHeight, *sprite);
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
