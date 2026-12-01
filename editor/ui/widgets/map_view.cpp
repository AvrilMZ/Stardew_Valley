#include "map_view.h"
#include <QColor>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <vector>

MapView::MapView(Map *map, SpriteSheet &sheet)
	: map(map)
	, sheet(sheet)
	, history(this)
{
	setMouseTracking(true);
	connect(&history, &MapHistory::undo_availability_changed, this,
		&MapView::undo_availability_changed);
	edit_highlight_timer = new QTimer(this);
	edit_highlight_timer->setSingleShot(true);
	edit_highlight_timer->setInterval(600);
	connect(edit_highlight_timer, &QTimer::timeout, this,
		&MapView::clear_edit_highlight);
	update_map_size();
}

void MapView::clear_edit_highlight()
{
	last_edited_x = -1;
	last_edited_y = -1;
	update();
}

void MapView::update_map_size()
{
	setFixedSize(map->get_width() * TILE_SIZE * zoom,
		     map->get_height() * TILE_SIZE * zoom);
}

void MapView::mark_edited_tile(int x, int y)
{
	last_edited_x = x;
	last_edited_y = y;
	edit_highlight_timer->start();
}

void MapView::undo()
{
	if (!history.can_undo(*map)) {
		return;
	}
	history.undo(*map);
	hover_x = -1;
	hover_y = -1;
	last_edited_x = -1;
	last_edited_y = -1;
	edit_highlight_timer->stop();
	update_map_size();
	updateGeometry();
	refresh();
	emit map_size_changed(map->get_width(), map->get_height());
}

void MapView::save_undo_point()
{
	history.push(*map);
}

void MapView::clear_history()
{
	history.clear();
}

void MapView::clear_map()
{
	history.push(*map);
	painter.end();
	map->clear();
	hover_x = -1;
	hover_y = -1;
	last_edited_x = -1;
	last_edited_y = -1;
	edit_highlight_timer->stop();
	refresh();
}

void MapView::mousePressEvent(QMouseEvent *event)
{
	if (event->button() != Qt::LeftButton) {
		QWidget::mousePressEvent(event);
		return;
	}
	const QPoint position = event->position().toPoint();
	int tile_x = position.x() / (TILE_SIZE * zoom);
	int tile_y = position.y() / (TILE_SIZE * zoom);
	if (tile_x < 0 || tile_x >= map->get_width() || tile_y < 0 ||
	    tile_y >= map->get_height()) {
		return;
	}
	history.push(*map);
	painter.begin(*map, brush, erase_mode, tile_x, tile_y);
	mark_edited_tile(tile_x, tile_y);
	refresh();
}

void MapView::mouseMoveEvent(QMouseEvent *event)
{
	const QPoint position = event->position().toPoint();
	int tile_x = position.x() / (TILE_SIZE * zoom);
	int tile_y = position.y() / (TILE_SIZE * zoom);
	bool inside = tile_x >= 0 && tile_x < map->get_width() && tile_y >= 0 &&
		      tile_y < map->get_height();
	if (!inside) {
		tile_x = -1;
		tile_y = -1;
	}
	if (tile_x != hover_x || tile_y != hover_y) {
		hover_x = tile_x;
		hover_y = tile_y;
		update();
	}
	// El pincel sigue al cursor mientras el botón siga presionado.
	if (inside && (event->buttons() & Qt::LeftButton)) {
		painter.extend(*map, brush, erase_mode, tile_x, tile_y);
		mark_edited_tile(tile_x, tile_y);
		refresh();
	}
}

void MapView::mouseReleaseEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		painter.end();
	}
	QWidget::mouseReleaseEvent(event);
}

void MapView::leaveEvent(QEvent *event)
{
	QWidget::leaveEvent(event);
	if (hover_x != -1 || hover_y != -1) {
		hover_x = -1;
		hover_y = -1;
		update();
	}
}

void MapView::draw_preview(QPainter &painter)
{
	painter.save();
	if (last_edited_x >= 0 && last_edited_y >= 0) {
		painter.setPen(QPen(QColor(255, 209, 102), 0, Qt::SolidLine));
		painter.setBrush(Qt::NoBrush);
		painter.drawRect(last_edited_x * TILE_SIZE,
				 last_edited_y * TILE_SIZE, TILE_SIZE, TILE_SIZE);
	}
	if (hover_x >= 0 && hover_y >= 0 && !erase_mode) {
		const QPixmap *sprite = sheet.get_sprite(brush.get_tile());
		if (sprite != nullptr) {
			const QSize size = brush.preview_size(TILE_SIZE);
			const QPoint offset = brush.anchor_offset(TILE_SIZE);
			painter.setOpacity(0.5);
			painter.drawPixmap((hover_x + offset.x()) * TILE_SIZE,
					   (hover_y + offset.y()) * TILE_SIZE,
					   size.width(), size.height(), *sprite);
			painter.setOpacity(1.0);
		}
		painter.setPen(QPen(QColor(183, 215, 155), 0, Qt::DashLine));
		painter.setBrush(Qt::NoBrush);
		painter.drawRect(hover_x * TILE_SIZE, hover_y * TILE_SIZE,
				 TILE_SIZE, TILE_SIZE);
	}
	painter.restore();
}

void MapView::draw_object(QPainter &painter, const Tile &tile, int x, int y)
{
	const QPixmap *sprite = sheet.get_sprite(tile);
	if (sprite != nullptr) {
		painter.drawPixmap(x * TILE_SIZE, y * TILE_SIZE, tile.sprite_width,
				   tile.sprite_height, *sprite);
	}
}

void MapView::draw_ground(QPainter &painter)
{
	for (int y = 0; y < map->get_height(); y++) {
		for (int x = 0; x < map->get_width(); x++) {
			Tile tile = map->get_tile(x, y);
			int pixel_x = x * TILE_SIZE;
			int pixel_y = y * TILE_SIZE;
			const QPixmap *sprite = sheet.get_sprite(tile);
			if (sprite == nullptr) {
				painter.fillRect(pixel_x, pixel_y, TILE_SIZE,
						 TILE_SIZE, Qt::black);
				continue;
			}
			painter.drawPixmap(pixel_x, pixel_y, TILE_SIZE, TILE_SIZE,
					   *sprite);
			if (map->has_overlay_at(x, y)) {
				Tile overlay = map->get_overlay(x, y);
				const QPixmap *overlay_sprite =
					sheet.get_sprite(overlay);
				if (overlay_sprite != nullptr) {
					painter.drawPixmap(pixel_x, pixel_y,
							   TILE_SIZE, TILE_SIZE,
							   *overlay_sprite);
				}
			}
		}
	}
}

void MapView::draw_scene_objects(QPainter &painter)
{
	for (const MapEntity &wall : map->get_walls()) {
		draw_object(painter, wall.tile, wall.x, wall.y);
	}
	for (const MapEntity &entity : map->get_entities()) {
		draw_object(painter, entity.tile, entity.x, entity.y);
	}
	for (const NPC &npc : map->get_npcs()) {
		draw_object(painter, npc.tile, npc.x, npc.y);
	}
}

void MapView::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
	painter.scale(zoom, zoom);
	draw_ground(painter);
	draw_scene_objects(painter);
	draw_preview(painter);
}

void MapView::set_selected_tile(const Tile &tile, EntityType type,
			      PortalType portal_type)
{
	brush.select_tile(tile, type, portal_type);
	refresh();
}

void MapView::set_selected_npc(const Tile &tile, NPCName name)
{
	brush.select_npc(tile, name);
	refresh();
}

void MapView::set_map(Map &new_map)
{
	map = &new_map;
	hover_x = -1;
	hover_y = -1;
	last_edited_x = -1;
	last_edited_y = -1;
	edit_highlight_timer->stop();
	update_map_size();
	updateGeometry();
	refresh();
	emit undo_availability_changed(history.can_undo(*map));
	emit map_size_changed(map->get_width(), map->get_height());
}

void MapView::refresh()
{
	update();
}

void MapView::set_erase_mode(bool enabled)
{
	erase_mode = enabled;
	hover_x = -1;
	hover_y = -1;
	if (enabled) {
		setCursor(Qt::CrossCursor);
	} else {
		setCursor(Qt::ArrowCursor);
	}
	refresh();
}

void MapView::set_zoom(double value)
{
	if (value < 0.5) {
		value = 0.5;
	}
	if (value > 3.0) {
		value = 3.0;
	}
	zoom = value;
	update_map_size();
	updateGeometry();
	refresh();
}
