#include "map_view.h"
#include "asset_path.h"
#include <QWidget>
#include <vector>
#include <QPainter>
#include <QPaintEvent>
#include <QMouseEvent>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <QMessageBox>

MapView::MapView(Map *map, SpriteSheet &sheet)
	: map(map)
	, sheet(sheet)
{
	updateMapSize();
}

void MapView::updateMapSize()
{
	setFixedSize(map->getWidth() * TILE_SIZE * zoom,
		     map->getHeight() * TILE_SIZE * zoom);
}

void MapView::configureSelectedPortal(int x, int y)
{
	if (selectedPortalType == PortalType::NONE) {
		return;
	}
	MapPortal portal = { x, y, MapType::Cavern,   -1, -1,
			     x, y, selectedPortalType };
	portal.destinationY = y;
	if (selectedPortalType == PortalType::FARM) {
		portal.destinationMap = MapType::Farm;
		portal.destinationX = 1;
		portal.destinationY = map->getHeight() / 2;
	}
	map->addPortal(portal);
}

void MapView::eraseAt(int tileX, int tileY)
{
	map->removePortal(tileX, tileY);
	if (map->removeEntity(tileX, tileY) || map->removeNPC(tileX, tileY) ||
	    map->removeWall(tileX, tileY)) {
		return;
	}
	if (map->hasOverlayAt(tileX, tileY)) {
		map->removeOverlay(tileX, tileY);
		return;
	}
	map->removeTile(tileX, tileY);
}

void MapView::paintAt(int tileX, int tileY)
{
	switch (selectedTile.layer) {
	case TileLayer::Ground:
		map->setTile(tileX, tileY, selectedTile);
		break;
	case TileLayer::Overlay:
		map->setOverlay(tileX, tileY, selectedTile);
		break;
	case TileLayer::Wall:
		map->addWall(tileX, tileY, selectedTile);
		break;
	case TileLayer::Entity:
		if (!map->canPlaceEntity(tileX, tileY, selectedTile)) {
			throw std::runtime_error(
				"Hay demasiados objetos apilados en esa zona");
		}
		map->addEntity(tileX, tileY, selectedTile, selectedEntityType);
		break;
	case TileLayer::NPC:
		map->addNPC(tileX, tileY, selectedTile, selectedNPC);
		break;
	}
	configureSelectedPortal(tileX, tileY);
}

void MapView::mousePressEvent(QMouseEvent *event)
{
	if (event->button() != Qt::LeftButton) {
		QWidget::mousePressEvent(event);
		return;
	}
	const QPoint position = event->position().toPoint();
	int tileX = position.x() / (TILE_SIZE * zoom);
	int tileY = position.y() / (TILE_SIZE * zoom);
	if (tileX < 0 || tileX >= map->getWidth() || tileY < 0 ||
	    tileY >= map->getHeight()) {
		return;
	}
	try {
		if (eraseMode) {
			eraseAt(tileX, tileY);
		} else {
			paintAt(tileX, tileY);
		}
	} catch (const std::exception &error) {
		QMessageBox::warning(this, "No se pudo realizar la acción",
				     QString::fromUtf8(error.what()));
	}
	refresh();
}

void MapView::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
	painter.scale(zoom, zoom);
	for (int y = 0; y < map->getHeight(); y++) {
		for (int x = 0; x < map->getWidth(); x++) {
			Tile tile = map->getTile(x, y);
			int pixelX = x * TILE_SIZE;
			int pixelY = y * TILE_SIZE;
			const QPixmap *sprite = sheet.getSprite(tile);
			if (sprite == nullptr) {
				painter.fillRect(pixelX, pixelY, TILE_SIZE,
						 TILE_SIZE, Qt::black);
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
	for (const MapEntity &wall : map->getWalls()) {
		const QPixmap *sprite = sheet.getSprite(wall.tile);
		if (sprite == nullptr) {
			continue;
		}
		painter.drawPixmap(wall.x * TILE_SIZE, wall.y * TILE_SIZE,
				   wall.tile.spriteWidth,
				   wall.tile.spriteHeight, *sprite);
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
	for (const NPC &npc : map->getNPCs()) {
		const QPixmap *sprite = sheet.getSprite(npc.tile);
		if (sprite == nullptr) {
			continue;
		}
		painter.drawPixmap(npc.x * TILE_SIZE, npc.y * TILE_SIZE,
				   npc.tile.spriteWidth, npc.tile.spriteHeight,
				   *sprite);
	}
}

void MapView::setSelectedTile(const Tile &tile, EntityType type,
			      PortalType portalType)
{
	selectedTile = tile;
	selectedEntityType = type;
	selectedPortalType = portalType;
}

void MapView::setSelectedNPC(const Tile &tile, NPCName name)
{
	selectedTile = tile;
	selectedNPC = name;
	selectedEntityType = EntityType::Generic;
	selectedPortalType = PortalType::NONE;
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

void MapView::setEraseMode(bool enabled)
{
	eraseMode = enabled;
	if (enabled) {
		setCursor(Qt::CrossCursor);
	} else {
		setCursor(Qt::ArrowCursor);
	}
}

void MapView::setZoom(double value)
{
	zoom = std::clamp(value, 0.5, 3.0);
	updateMapSize();
	updateGeometry();
	refresh();
}

void MapView::zoomIn()
{
	setZoom(zoom + 0.25);
}

void MapView::zoomOut()
{
	setZoom(zoom - 0.25);
}

double MapView::getZoom() const
{
	return zoom;
}
