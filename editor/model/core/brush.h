#ifndef EDITOR_BRUSH_H_
#define EDITOR_BRUSH_H_

#include <QPoint>
#include <QSize>
#include "utils.h"

/*
 * Representa el asset que se está usando como pincel sobre el mapa.
 */
class Brush {
    private:
	Tile tile;
	EntityType entity_type = EntityType::Generic;
	NPCName npc = NPCName::NONE;
	PortalType portal_type = PortalType::NONE;

    public:
	/*
	 * Selecciona un tile normal y sus datos de entidad/portal.
	 */
	void select_tile(const Tile &new_tile, EntityType type,
			PortalType portal);

	/*
	 * Selecciona un NPC como pincel.
	 */
	void select_npc(const Tile &new_tile, NPCName name);

	/*
	 * Devuelve el tile del pincel.
	 */
	const Tile &get_tile() const;

	/*
	 * Devuelve el tipo de entidad del pincel.
	 */
	EntityType get_entity_type() const;

	/*
	 * Devuelve el NPC del pincel.
	 */
	NPCName get_npc() const;

	/*
	 * Devuelve el tipo de portal del pincel.
	 */
	PortalType get_portal_type() const;

	/*
	 * Devuelve el tamaño con el que se muestra el asset en el mapa.
	 * El suelo y los overlays ocupan una celda aunque su sprite sea mayor.
	 */
	QSize preview_size(int cell_size) const;

	/*
	 * Devuelve el desplazamiento en celdas desde el cursor hasta la
	 * esquina superior izquierda del sprite (anclaje inferior central).
	 */
	QPoint anchor_offset(int cell_size) const;
};

#endif // EDITOR_BRUSH_H_
