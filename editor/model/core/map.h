#ifndef EDITOR_MAP_H_
#define EDITOR_MAP_H_

#include <vector>
#include "utils.h"

class Map {
    private:
	int width;
	int height;
	MapType type;
	std::vector<std::vector<Tile> > tiles;
	std::vector<std::vector<Tile> > overlays;
	std::vector<std::vector<bool> > has_overlay;
	std::vector<MapEntity> walls;
	std::vector<MapEntity> entities;
	std::vector<NPC> npcs;
	std::vector<MapPortal> portals;
	std::vector<SpawnZone> spawn_zones;

	/*
	 * Validamos la posición (x, y) dentro del mapa
	 */
	void valid_pos(int x, int y) const;

	/*
	 * Muevo el contenido en base al nuevo desplazamiento
	 */
	void shift_content(int dx, int dy);

	/*
	 * Elimina las entidades que quedaron fuera del mapa.
	 */
	void drop_outside_objects(std::vector<MapEntity> &objects);

	/*
	 * Elimina los NPCs que quedaron fuera del mapa.
	 */
	void drop_outside_npcs();

	/*
	 * Elimina los portales que quedaron fuera del mapa.
	 */
	void drop_outside_portals();

	/*
	 * Ajusta las zonas de spawn a los límites del mapa.
	 */
	void clamp_spawn_zones();

	/*
	 * Elimina las zonas de spawn que quedaron vacías.
	 */
	void drop_empty_spawn_zones();

	/*
	 * Descarta los elementos que quedaron fuera del mapa al redimensionarlo.
	 */
	void drop_out_of_bounds();

    public:
	/*
	 * Creamos el mapa con las dimensiones dadas
	 */
	Map(int width, int height, MapType type);

	/*
	 * Obtiene el ancho del mapa
	 */
	int get_width() const;

	/*
	 * Obtiene el tipo de mapa
	 */
	MapType get_type() const;

	/*
	 * Obtiene el alto del mapa
	 */
	int get_height() const;

	/*
	 * Agrega una fila vacía arriba (at_top = true) o abajo (at_top = false)
	 */
	void insert_row(bool at_top);

	/*
	 * Agrega una columna vacía a la izquierda (at_left = true) o a la derecha (at_left = false)
	 */
	void insert_column(bool at_left);

	/*
	 * Elimina la fila de arriba (at_top = true) o la de abajo (at_top = false)
	 * Se pierde lo que estaba en esa fila o quedó cortado por el borde
	 */
	void remove_row(bool at_top);

	/*
	 * Elimina la columna de la izquierda (at_left = true) o la de la derecha (at_left = false)
	 */
	void remove_column(bool at_left);

	/*
	 * Cambia las dimensiones
	 */
	void resize(int new_width, int new_height);

	/*
	 * Devuelve el tile de la posición (x,y)
	 */
	Tile get_tile(int x, int y) const;

	/*
	 * Seteamos el nuevo valor del tile en la posición (x, y)
	 */
	void set_tile(int x, int y, const Tile &tile);

	/*
	 * Se elimina el piso del mapa
	 */
	void remove_tile(int x, int y);

	/*
	 * Setamos la nueva capa superior del tile dado
	 */
	void set_overlay(int x, int y, Tile tile);

	/*
	 * Devuelve true o false si un tile tiene una capa superior
	 */
	bool has_overlay_at(int x, int y) const;

	/*
	 * Eliminamos el overlay de una posición.
	 */
	void remove_overlay(int x, int y);

	/*
	 * Obtiene la capa superior del tile
	 */
	Tile get_overlay(int x, int y) const;

	/*
	 * Obtiene a los tiles del mapa
	 */
	const std::vector<std::vector<Tile> > &get_tiles() const;

	/*
	 * Agregamos una pared al mapa
	 */
	void add_wall(int x, int y, const Tile& tile);

	/*
	 * Agregamos una entidad al mapa
	 */
	void add_entity(int x, int y, Tile tile,
		       EntityType type = EntityType::Generic);

	/*
	 * Agregamos un NPC al mapa
	 */
	void add_npc(int x, int y, const Tile& tile, NPCName name);

	/*
	 * Verifica si un NPC está en el mapa
	 */
	bool is_npc_in_map(NPCName name) const;

	/*
	 * Agregamos un portal al mapa
	 */
	void add_portal(const MapPortal &portal);

	/*
	 * Agregamos una zona de spawn al mapa
	 */
	void add_spawn_zone(const SpawnZone &zone);

	/*
	 * Recalcula las flags spawn_zone / mineral_zone de los tiles
	 * a partir de las zonas, usando solo tiles válidos
	 */
	void apply_spawn_zones();

	/*
	 * Cantidad de tiles válidos dentro de las zonas de ese tipo
	 */
	int count_spawnable_tiles(SpawnType type) const;

	/*
	 * Indica si un tile es válido para spawnear si tiene piso,
	 * es caminable y no está tapado por una pared, entidad,
	 * portal u overlay bloqueante
	 */
	bool is_spawnable(int x, int y, bool ignore_portals = false) const;

	/*
	 * Eliminamos el portal de una posición
	 */
	bool remove_portal(int x, int y);

	/*
	 * Vemos si hay un portal en esa posición
	 */
	bool has_portal_at(int x, int y) const;

	/*
	 * Eliminamos la entidad que ocupa la posición
	 */
	bool remove_entity(int x, int y);

	/*
	 * Eliminamos el NPC si está en el mapa
	 */
	bool remove_npc(int x, int y);

	/*
	 * Eliminamos la pared si está en el mapa
	 */
	bool remove_wall(int x, int y);

	/*
	 * Obtenemos las paredes del mapa
	 */
	const std::vector<MapEntity> &get_walls() const;

	/*
	 * Obtenemos las entidades del mapa
	 */
	const std::vector<MapEntity> &get_entities() const;

	/*
	 * Cuenta las entidades de un tipo determinado.
	 */
	int count_entities(EntityType type) const;

	/*
	 * Indica si dos rectángulos de celdas se superponen.
	 */
	static bool rectangles_overlap(int ax, int ay, int aw, int ah, int bx,
				       int by, int bw, int bh);

	/*
	 * Indica si el rectángulo de celdas ya está ocupado por otro objeto.
	 */
	bool is_area_occupied(int x, int y, int width, int height,
			      bool include_walls) const;

	/*
	 * Indica si ya existe una entidad de ese tipo en el mapa.
	 */
	bool has_entity_type(EntityType type) const;

	/*
	 * Indica si ese tipo de entidad solo puede colocarse una vez.
	 */
	bool is_unique_structure(EntityType type) const;

	/*
	 * Obtenemos todos los NPCs del mapa
	 */
	const std::vector<NPC> &get_npcs() const;

	/*
	 * Obtenemos todos los portales
	 */
	const std::vector<MapPortal> &get_portals() const;

	/*
	 * Obtenemos un portal basado en una posición
	 */
	const MapPortal *get_portal_at(int x, int y) const;

	/*
	 * Limpiamos los portales del mapa
	 */
	void clear_portals();

	/*
	 * Obtenemos las zonas de spawn del mapa
	 */
	const std::vector<SpawnZone> &get_spawn_zones() const;

	/*
	 * Limpiamos las zonas de spawn
	 */
	void clear_spawn_zones();

	/*
	 * Limpiamos las entidades del mapa
	 */
	void clear_entities();

	/*
	 * Limpiamos las capas superiores del mapa
	 */
	void clear_overlays();

	/*
	 * Limpiamos las paredes del mapa
	 */
	void clear_walls();

	/*
	 * Elimina todo el contenido del mapa, dejando las celdas vacías.
	 */
	void clear();

	/*
	 * Obtenemos la cantidad de cabañas dentro del mapa
	 */
	int get_cabin_count() const;
};

#endif // EDITOR_MAP_H_
