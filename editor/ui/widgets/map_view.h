#ifndef EDITOR_MAP_VIEW_H_
#define EDITOR_MAP_VIEW_H_

#include <QMouseEvent>
#include <QPixmap>
#include <QString>
#include <QTimer>
#include <QWidget>
#include "brush.h"
#include "map.h"
#include "map_history.h"
#include "map_painter.h"
#include "sprite_sheet.h"

class QPainter;

/*
 * Widget que muestra el mapa y traduce el mouse en acciones de edición.
 */
class MapView : public QWidget {
	Q_OBJECT

    private:
	Map *map;
	SpriteSheet &sheet;
	Brush brush;
	MapPainter painter;
	MapHistory history;
	double zoom = 1.0;
	bool erase_mode = false;
	int hover_x = -1;
	int hover_y = -1;
	int last_edited_x = -1;
	int last_edited_y = -1;
	QTimer *edit_highlight_timer = nullptr;

	/*
	 * Ajusta el tamaño del widget al mapa y al zoom actuales.
	 */
	void update_map_size();

	/*
	 * Resalta temporalmente la celda editada.
	 */
	void mark_edited_tile(int x, int y);

	/*
	 * Dibuja el pincel fantasma y el resaltado de la última edición.
	 */
	void draw_preview(QPainter &painter);

	/*
	 * Dibuja el suelo y las capas superiores del mapa.
	 */
	void draw_ground(QPainter &painter);

	/*
	 * Dibuja paredes, entidades y NPCs del mapa.
	 */
	void draw_scene_objects(QPainter &painter);

	/*
	 * Dibuja un objeto del mapa en su celda.
	 */
	void draw_object(QPainter &painter, const Tile &tile, int x, int y);

	/*
	 * Quita el resaltado de la última celda editada.
	 */
	void clear_edit_highlight();

    protected:
	/*
	 * Dibuja el mapa, sus objetos y la vista previa.
	 */
	void paintEvent(QPaintEvent *event) override;

	/*
	 * Inicia un trazo con el pincel o el borrador.
	 */
	void mousePressEvent(QMouseEvent *event) override;

	/*
	 * Actualiza la vista previa y continúa el trazo al arrastrar.
	 */
	void mouseMoveEvent(QMouseEvent *event) override;

	/*
	 * Termina el trazo al soltar el botón.
	 */
	void mouseReleaseEvent(QMouseEvent *event) override;

	/*
	 * Oculta la vista previa al salir del mapa.
	 */
	void leaveEvent(QEvent *event) override;

    public:
	/*
	 * Crea la vista para un mapa y un catálogo de sprites.
	 */
	explicit MapView(Map *map, SpriteSheet &sheet);

	/*
	 * Muestra otro mapa y reinicia el estado del trazo.
	 */
	void set_map(Map &new_map);

	/*
	 * Elige un tile como pincel.
	 */
	void set_selected_tile(const Tile &tile, EntityType type,
			     PortalType portal_type);

	/*
	 * Elige un NPC como pincel.
	 */
	void set_selected_npc(const Tile &tile, NPCName name);

	/*
	 * Pide un redibujado del mapa.
	 */
	void refresh();

	/*
	 * Activa o desactiva el modo borrar.
	 */
	void set_erase_mode(bool enabled);

	/*
	 * Aplica el factor de zoom al dibujo.
	 */
	void set_zoom(double value);

	/*
	 * Deshace la última edición del mapa actual.
	 */
	void undo();

	/*
	 * Guarda el estado actual como punto de deshacer.
	 */
	void save_undo_point();

	/*
	 * Borra el historial de todos los mapas.
	 */
	void clear_history();

	/*
	 * Vacía el mapa actual y registra el cambio para poder deshacerlo.
	 */
	void clear_map();

    signals:
	/*
	 * Notifica si hay ediciones que se puedan deshacer.
	 */
	void undo_availability_changed(bool can_undo);

	/*
	 * Notifica las dimensiones del mapa que se está mostrando.
	 */
	void map_size_changed(int width, int height);
};

#endif // EDITOR_MAP_VIEW_H_
