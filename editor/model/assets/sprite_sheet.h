#ifndef EDITOR_SPRITE_SHEET_H_
#define EDITOR_SPRITE_SHEET_H_

#include "assets_manager.h"
#include "utils.h"
#include <QString>
#include <map>
#include <tuple>
#include <QPixmap>
#include <vector>

#define CABIN_WIDTH 80
#define CABIN_HEIGHT 112
#define WALL_WIDTH 16
#define WALL_HEIGHT 48
#define WALLS_LIMIT 139
#define BED_HEIGHT 56
#define NPC_WIDTH 16
#define NPC_HEIGHT 32

using SpriteKey = std::tuple<QString, int, int>;

struct TileMetadata {
	QString name;
	MapType map_type;
	TileCategory category;
	TileProperties properties{};
};

class SpriteSheet {
    private:
	AssetsManager &assets_manager;
	std::map<SpriteKey, QPixmap> sprites;
	std::vector<TileOption> tiles;

	/*
	 * Creamos un tile
	 */
	void create_tile(const TileMetadata &metadata, const QString &asset,
			TileLayer layer, const SpriteRegion &region,
			const Collision &collision = {},
			EntityType entity_type = EntityType::Generic,
			NPCName npc = NPCName::NONE,
			PortalType portal_type = PortalType::NONE);

	/*
	 * Precarga los sprites de los terrenos
	 */
	void preload_terrain(MapType farm);

	/*
	 * Precarga los pisos del catálogo de terrenos.
	 */
	void preload_floors(MapType type, const QString &asset);

	/*
	 * Precarga el agua y los suelos del catálogo de terrenos.
	 */
	void preload_water(MapType type, const QString &asset);

	/*
	 * Precarga las variedades de pasto.
	 */
	void preload_grass(MapType type);

	/*
	 * Precarga al NPC
	 */
	void preload_npcs();

	/*
	 * Precarga los sprites de la granja
	 */
	void preload_farm();

	/*
	 * Precarga las cercas de la granja.
	 */
	void preload_fences(MapType farm);

	/*
	 * Precarga los árboles de la granja.
	 */
	void preload_trees(MapType farm);

	/*
	 * Precarga las cabañas de la granja.
	 */
	void preload_cabins(MapType farm);

	/*
	 * Precarga los sprites del interior de la casa
	 */
	void preload_home_interior();

	/*
	 * Precarga los pisos del interior.
	 */
	void preload_interior_floors(MapType interior, const QString &asset);

	/*
	 * Precarga los bordes y puertas del interior.
	 */
	void preload_interior_edges(MapType interior, const QString &asset);

	/*
	 * Precarga las paredes del interior.
	 */
	void preload_interior_walls(MapType interior, const QString &asset);

	/*
	 * Precarga los muebles del interior.
	 */
	void preload_interior_furniture(MapType interior, const QString &asset);

	/*
	 * Precarga los sprites del pueblo
	 */
	void preload_town();

	/*
	 * Precarga los sprites de la caverna
	 */
	void preload_cavern_level();

	/*
	 * Precarga las paredes de la caverna.
	 */
	void preload_cavern_walls(const QString &asset);

	/*
	 * Precarga los pisos de la caverna.
	 */
	void preload_cavern_floors(const QString &asset);

	/*
	 * Precarga escotillas, escaleras y puertas de la caverna.
	 */
	void preload_cavern_portals(const QString &asset);

	/*
	 * Precarga los objetos decorativos de la caverna.
	 */
	void preload_cavern_objects(const QString &asset);

    public:
	/*
	 * Representa al catálogo de sprites
	 */
	explicit SpriteSheet(AssetsManager &assets_manager);

	/*
	 * Precarga los sprites
	 */
	void preload_sprites();

	/*
	 * Devuelve el sprite del tile
	 */
	const QPixmap *get_sprite(const Tile &tile) const;

	/*
	 * Devuelve las opciones de la categoría y el mapa dado
	 */
	std::vector<TileOption> get_options(MapType map_type,
					   TileCategory category) const;

	/*
	 * Buscamos el tile option de un tile
	 */
	const TileOption *find_tile(const Tile &tile) const;
};

#endif // EDITOR_SPRITE_SHEET_H_
