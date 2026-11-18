#ifndef EDITOR_SPRITE_SHEET_H_
#define EDITOR_SPRITE_SHEET_H_
#include "map.h"
#include "assets_manager.h"
#include "asset_path.h"
#include <QString>
#include <map>
#include <tuple>
#include <QPixmap>
#include <vector>

#define TILE_SIZE 16
#define DOUBLE_SIZE 32
#define TRIPLE_SIZE 48
#define CABIN_WIDTH 80
#define CABIN_HEIGHT 112
#define WALL_WIDTH 16
#define WALL_HEIGHT 48
#define WALLS_LIMIT 139
#define BED_HEIGHT 56
#define NPC_WIDTH 16
#define NPC_HEIGHT 32

using SpriteKey = std::tuple<QString, int, int>;

enum class TileCategory {
	Ground,
	Object,
	Decoration,
	Structure,
	NPC,
	FloorAndWall,
	EntranceAndExit
};
struct TileCell {
	int offsetX = 0;
	int offsetY = 0;
	int width = TILE_SIZE;
	int height = TILE_SIZE;
	TileProperties properties{};
};

struct TileOption {
	QString name;
	MapType mapType;
	Tile tile;
	TileCategory category;
	EntityType entityType = EntityType::Generic;
	NPCName npc = NPCName::NONE;
	std::vector<TileCell> cells;
};

struct TileMetadata {
	QString name;
	MapType mapType;
	TileCategory category;
	TileProperties properties{};
};
struct SpriteRegion {
	int x = 0;
	int y = 0;
	int width = 16;
	int height = 16;
};

class SpriteSheet {
    private:
	AssetsManager &assetsManager;
	std::map<SpriteKey, QPixmap> sprites;
	std::vector<TileOption> tiles;

	/*
    * Creamos un tile
    */
	void createTile(const TileMetadata &metadata, const QString &asset,
			TileLayer layer, const SpriteRegion &region,
			const Collision &collision = {},
			EntityType entityType = EntityType::Generic,
			NPCName npc = NPCName::NONE);

	/*
	* Precarga los sprites de los terrenos
	*/
	void preloadTerrain(MapType farm);

	/*
	* Precarga al NPC
	*/
	void preloadNPCs();

	/*
    * Precarga los sprites de la granja
    */
	void preloadFarm();

	/*
    * Precarga los sprites del interior de la casa
    */
	void preloadHomeInterior();

	/*
    * Precarga los sprites del pueblo
    */
	void preloadTown();

	/*
    * Precarga los sprites de la caverna
    */
	void preloadCavernLevel();

    public:
	/*
    * Representa al catálogo de sprites
    */
	explicit SpriteSheet(AssetsManager &assetsManager);

	/*
    * Precarga los sprites
    */
	void preloadSprites();

	/*
    * Devuelve el sprite del tile
    */
	const QPixmap *getSprite(const Tile &tile) const;

	/*
    * Devuelve las opciones de la categoría y el mapa dado
    */
	std::vector<TileOption> getOptions(MapType mapType,
					   TileCategory category) const;

	/*
	* Buscamos el tile option de un tile
	*/
	const TileOption *findTile(const Tile &tile) const;
};

#endif // EDITOR_SPRITE_SHEET_H_
