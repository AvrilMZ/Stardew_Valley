#include "sprite_sheet.h"
#include <QString>
#include <map>
#include <tuple>
#include <QPixmap>
#include <vector>
#include <algorithm>
#include <utility>

SpriteSheet::SpriteSheet(AssetsManager &assetsManager)
	: assetsManager(assetsManager)
{
}

namespace Cells
{
bool calculateIsSolid(const Collision &collision, const bool intersects)
{
	bool solid = false;
	switch (collision.collType) {
	case CollisionType::NONE:
		solid = false;
		break;
	case CollisionType::CELL:
	case CollisionType::FULL:
		solid = true;
		break;
	case CollisionType::BASE:
	case CollisionType::TOP:
		solid = intersects;
		break;
	}
	return solid;
}

std::vector<TileCell> generateCells(const TileMetadata &metadata,
				    const SpriteRegion &region,
				    const Collision &collision)
{
	std::vector<TileCell> cells;
	const int columns = (region.width + TILE_SIZE - 1) / TILE_SIZE;
	const int rows = (region.height + TILE_SIZE - 1) / TILE_SIZE;
	for (int row = 0; row < rows; ++row) {
		for (int col = 0; col < columns; ++col) {
			TileCell cell;
			cell.offsetX = col * TILE_SIZE;
			cell.offsetY = row * TILE_SIZE;
			cell.width = std::min(TILE_SIZE,
					      region.width - cell.offsetX);
			cell.height = std::min(TILE_SIZE,
					       region.height - cell.offsetY);
			cell.properties = metadata.properties;
			int collisionLeft = collision.offsetX * TILE_SIZE;
			int collisionTop = collision.offsetY * TILE_SIZE;
			int collisionRight =
				(collision.offsetX + collision.footprintW) *
				TILE_SIZE;
			int collisionBottom =
				(collision.offsetY + collision.footprintH) *
				TILE_SIZE;
			int cellRight = cell.offsetX + cell.width;
			int cellBottom = cell.offsetY + cell.height;
			const bool intersects = cell.offsetX < collisionRight &&
						cellRight > collisionLeft &&
						cell.offsetY <
							collisionBottom &&
						cellBottom > collisionTop;
			bool solid = false;
			if (collision.isSolid) {
				solid = calculateIsSolid(collision, intersects);
			}
			cell.properties.walkable =
				metadata.properties.walkable && !solid;
			cells.push_back(cell);
		}
	}
	return cells;
}
} // namespace Cells

void SpriteSheet::createTile(const TileMetadata &metadata, const QString &asset,
			     TileLayer layer, const SpriteRegion &region,
			     const Collision &collision, EntityType entityType,
			     NPCName npc, PortalType portalType)
{
	const QPixmap &tileset = assetsManager.getPixMap(asset);
	Tile tile;
	tile.assetPath = asset;
	tile.layer = layer;
	tile.spriteX = region.x;
	tile.spriteY = region.y;
	tile.spriteWidth = region.width;
	tile.spriteHeight = region.height;
	tile.properties = metadata.properties;
	tile.collision = collision;
	QPixmap sprite =
		tileset.copy(region.x, region.y, region.width, region.height);
	SpriteKey key{ tile.assetPath, tile.spriteX, tile.spriteY };
	sprites.emplace(key, sprite);
	TileOption option;
	option.name = metadata.name;
	option.mapType = metadata.mapType;
	option.tile = tile;
	option.category = metadata.category;
	option.entityType = entityType;
	option.npc = npc;
	option.portalType = portalType;
	option.cells = Cells::generateCells(metadata, region, collision);
	tiles.push_back(std::move(option));
}

void SpriteSheet::preloadTerrain(MapType type)
{
	QString asset_water = AssetPaths::Farm::Environment::Enviroment;
	QString asset_floorAndWalls =
		AssetPaths::Farm::Environment::TilesetsFloorAndWalls;

	createTile({ "Hierba", type, TileCategory::Ground,
		     TileProperties{ true, true, true, false } },
		   asset_water, TileLayer::Ground,
		   { 0, 304, TILE_SIZE, TILE_SIZE });

	createTile({ "Tierra", type, TileCategory::Ground,
		     TileProperties{ true, true, true, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 128, 496, DOUBLE_SIZE, DOUBLE_SIZE });

	createTile({ "Camino de piedra", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 160, 784, DOUBLE_SIZE, DOUBLE_SIZE });

	createTile({ "Arena", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 0, 528, DOUBLE_SIZE, DOUBLE_SIZE });

	createTile({ "Agua", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 0, 160, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	QString asset_grass = AssetPaths::Farm::Environment::Grass;
	createTile({ "Pasto 1", type, TileCategory::Object,
		     TileProperties{ true, true, false, false } },
		   asset_grass, TileLayer::Overlay,
		   { 0, 0, TILE_SIZE, TILE_SIZE });
	createTile({ "Pasto 2", type, TileCategory::Object,
		     TileProperties{ true, true, false, false } },
		   asset_grass, TileLayer::Overlay,
		   { 15, 0, TILE_SIZE, TILE_SIZE });
	createTile({ "Pasto 3", type, TileCategory::Object,
		     TileProperties{ true, true, false, false } },
		   asset_grass, TileLayer::Overlay,
		   { 30, 0, TILE_SIZE, TILE_SIZE });

	QString asset_trees = AssetPaths::Farm::Environment::Trees;
	createTile({ "Árbol", type, TileCategory::Structure,
		     TileProperties{ true, false, false, false } },
		   asset_trees, TileLayer::Entity, { 0, 0, 48, 96 },
		   { CollisionType::BASE, true, 1, 1, 1, 5 });
	createTile({ "Raíz del árbol",
		     type,
		     TileCategory::Structure,
		     { true, false, false, false } },
		   asset_trees, TileLayer::Entity,
		   { 32, 110, TILE_SIZE + 2, TILE_SIZE + 2 },
		   { CollisionType::BASE, true, 1, 1 });
}

void SpriteSheet::preloadNPCs()
{
	MapType town = MapType::Town;
	createTile({ "Marnie", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   AssetPaths::Market::NPCs::Marnie, TileLayer::NPC,
		   { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Marnie);
	createTile({ "Clint", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   AssetPaths::Market::NPCs::Clint, TileLayer::NPC,
		   { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Clint);
	createTile({ "Pierre", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   AssetPaths::Market::NPCs::Pierre, TileLayer::NPC,
		   { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Pierre);
	createTile({ "Robin", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   AssetPaths::Market::NPCs::Robin, TileLayer::NPC,
		   { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Robin);
}

void SpriteSheet::preloadFarm()
{
	MapType farm = MapType::Farm;
	preloadTerrain(farm);
	QString asset_fence = AssetPaths::Farm::Environment::Fence;
	createTile({ "Cerca esquina superior izquierda", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 0, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Cerca esquina superior derecha", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 32, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Cerca conectada horizontal", farm, TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 16, 32, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Cerca conectada vertical", farm, TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 0, 16, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Cerca esquina inferior izquierda", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 0, 32, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Cerca esquina inferior derecha", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 32, 32, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Cerca desconectada", farm, TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 16, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	QString asset_farm_buildings =
		AssetPaths::Farm::Environment::TilesetsFarmBuildings;

	createTile({ "Establo 1", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false, true } },
		   asset_farm_buildings, TileLayer::Entity, { 0, 0, 96, 107 },
		   { CollisionType::BASE, true, 6, 3, 0, 3 },
		   EntityType::Cowshed);
	createTile({ "Establo 2", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false, true } },
		   asset_farm_buildings, TileLayer::Entity,
		   { 128, 0, 112, 104 },
		   { CollisionType::BASE, true, 7, 4, 0, 3 },
		   EntityType::Cowshed);
	createTile({ "Establo 3", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false, true } },
		   asset_farm_buildings, TileLayer::Entity, { 256, 0, 96, 107 },
		   { CollisionType::BASE, true, 7, 4, 0, 3 },
		   EntityType::Cowshed);

	createTile({ "Gallinero 1", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false, true } },
		   asset_farm_buildings, TileLayer::Entity, { 0, 124, 96, 112 },
		   { CollisionType::BASE, true, 6, 4, 0, 3 },
		   EntityType::Henhouse);
	createTile({ "Gallinero 2", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false, true } },
		   asset_farm_buildings, TileLayer::Entity,
		   { 128, 124, 96, 112 },
		   { CollisionType::BASE, true, 6, 4, 0, 3 },
		   EntityType::Henhouse);

	QString asset_cabins = AssetPaths::Farm::Environment::TilesetsCabins;
	int num_cabin = 1;
	for (int y = 0; y < 784; y += CABIN_HEIGHT) {
		for (int x = 0; x < 240; x += CABIN_WIDTH) {
			createTile(
				{ QString("Cabaña %1").arg(num_cabin), farm,
				  TileCategory::Structure,
				  TileProperties{ true, false, false, false } },
				asset_cabins, TileLayer::Entity,
				{ x, y, CABIN_WIDTH, CABIN_HEIGHT },
				{ CollisionType::BASE, true, 5, 2, 0, 5 },
				EntityType::Cabin);
			num_cabin++;
		}
	}
}

void SpriteSheet::preloadHomeInterior()
{
	MapType interior = MapType::HomeInterior;
	QString asset_floorAndWalls =
		AssetPaths::Farm::Environment::TilesetsFloorAndWalls;
	createTile({ "Piso de madera", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 64, 496, DOUBLE_SIZE, DOUBLE_SIZE });

	createTile({ "Piso con azulejos", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 192, 432, DOUBLE_SIZE, DOUBLE_SIZE });

	createTile({ "Piso blanco y negro", interior,
		     TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 192, 496, DOUBLE_SIZE, DOUBLE_SIZE });

	createTile({ "Piso de ladrillos", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 160, 528, DOUBLE_SIZE, DOUBLE_SIZE });
	QString asset_farmHouse =
		AssetPaths::Farm::Environment::TilesetsFarmhouse;

	createTile({ "Borde vertical izquierdo", interior,
		     TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset_farmHouse, TileLayer::Ground,
		   { 0, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	createTile({ "Borde vertical derecho", interior,
		     TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset_farmHouse, TileLayer::Ground,
		   { 176, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	createTile({ "Borde superior", interior, TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset_farmHouse, TileLayer::Ground, { 64, 0, 14, 14 },
		   { CollisionType::CELL, true });

	createTile({ "Borde inferior", interior, TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset_farmHouse, TileLayer::Overlay,
		   { 144, 168, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	createTile({ "Entrada derecha", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_farmHouse, TileLayer::Overlay,
		   { 96, 172, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	createTile({ "Entrada izquierda", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_farmHouse, TileLayer::Overlay,
		   { 112, 172, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);

	createTile({ "Fondo negro", interior, TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset_farmHouse, TileLayer::Ground,
		   { 0, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	int num_wall = 1;
	for (int y = 0; y < 432 && num_wall < WALLS_LIMIT; y += WALL_HEIGHT) {
		for (int x = 0; x < 256 && num_wall < WALLS_LIMIT;
		     x += WALL_WIDTH) {
			createTile({ QString("Pared %1").arg(num_wall),
				     interior, TileCategory::FloorAndWall },
				   asset_floorAndWalls, TileLayer::Wall,
				   { x, y, WALL_WIDTH, WALL_HEIGHT },
				   { CollisionType::FULL, true, 1, 3 });
			num_wall++;
		}
	}

	QString asset_furniture =
		AssetPaths::Farm::Environment::TilesetsFurniture;

	createTile({ "Ventana", interior, TileCategory::Object },
		   asset_furniture, TileLayer::Entity,
		   { 514, 504, TILE_SIZE, DOUBLE_SIZE });

	createTile({ "Cama", interior, TileCategory::Object,
		     TileProperties{ false, false, false, true } },
		   asset_furniture, TileLayer::Entity,
		   { 0, 1032, DOUBLE_SIZE, BED_HEIGHT },
		   { CollisionType::TOP, true, 2, 2 }, EntityType::Bed);
}

void SpriteSheet::preloadTown()
{
	MapType town = MapType::Town;
	preloadTerrain(town);
	preloadNPCs();
	QString asset_town_structures =
		AssetPaths::Market::World::StardewValley::PelicanTownBuildings;
	createTile({ "Tienda de Pierre", town, TileCategory::Structure },
		   asset_town_structures, TileLayer::Entity,
		   { 80, 192, 160, 128 }, { CollisionType::FULL, true, 10, 8 });
	createTile({ "Tienda de Clint", town, TileCategory::Structure },
		   asset_town_structures, TileLayer::Entity,
		   { 400, 0, 78, 128 }, { CollisionType::FULL, true, 5, 8 });
	createTile({ "Centro de la ciudad",
		     town,
		     TileCategory::Structure,
		     { true, false, false, false } },
		   asset_town_structures, TileLayer::Entity,
		   { 192, 640, 192, 160 },
		   { CollisionType::BASE, true, 12, 8, 0, 2 },
		   EntityType::CommunityCenter);
}

void SpriteSheet::preloadCavernLevel()
{
	MapType cavern = MapType::Cavern;
	QString asset_cavern = AssetPaths::Cavern::Environment::DungeonTileset;
	createTile({ "Pared vertical izquierda 1", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 0, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared vertical izquierda 2", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 0, 16, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared horizontal superior 1", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 16, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared horizontal superior 2", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 32, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared horizontal superior 3", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 48, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared horizontal inferior 1", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 16, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared horizontal inferior 2", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 32, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared vertical derecha 1", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 80, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Pared vertical derecha 2", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 80, 16, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Esquina inferior izquierda", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 64, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Esquina inferior derecha", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 80, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Punta inferior izquierda", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 0, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	createTile({ "Punta inferior derecha", cavern,
		     TileCategory::FloorAndWall },
		   asset_cavern, TileLayer::Wall,
		   { 80, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });

	createTile({ "Piso 1", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Ground,
		   { 112, 0, TILE_SIZE, TILE_SIZE });
	createTile({ "Piso 2", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Ground,
		   { 128, 0, TILE_SIZE, TILE_SIZE });
	createTile({ "Piso 3", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Ground,
		   { 144, 0, TILE_SIZE, TILE_SIZE });
	createTile({ "Piso 4", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Ground,
		   { 128, 16, TILE_SIZE, TILE_SIZE });

	createTile({ "Escotilla", cavern, TileCategory::EntranceAndExit,
		     TileProperties{ true, false, false, true } },
		   asset_cavern, TileLayer::Entity,
		   { 128, 48, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::NEXT_LEVEL);

	createTile({ "Escalera", cavern, TileCategory::EntranceAndExit,
		     TileProperties{ true, false, false, true } },
		   asset_cavern, TileLayer::Entity,
		   { 144, 48, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::PREVIOUS_LEVEL);

	createTile({ "Puerta izquierda frente", cavern,
		     TileCategory::EntranceAndExit },
		   asset_cavern, TileLayer::Overlay,
		   { 96, 96, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	createTile({ "Puerta derecha frente", cavern,
		     TileCategory::EntranceAndExit },
		   asset_cavern, TileLayer::Overlay,
		   { 112, 96, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	createTile({ "Puerta izquierda desde arriba 1", cavern,
		     TileCategory::EntranceAndExit },
		   asset_cavern, TileLayer::Overlay,
		   { 112, 64, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	createTile({ "Puerta izquierda desde arriba 2", cavern,
		     TileCategory::EntranceAndExit },
		   asset_cavern, TileLayer::Overlay,
		   { 112, 80, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	createTile({ "Puerta derecha desde arriba 1", cavern,
		     TileCategory::EntranceAndExit },
		   asset_cavern, TileLayer::Overlay,
		   { 128, 64, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	createTile({ "Puerta derecha desde arriba 2", cavern,
		     TileCategory::EntranceAndExit },
		   asset_cavern, TileLayer::Overlay,
		   { 128, 80, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);

	createTile({ "Cofre", cavern, TileCategory::Object,
		     TileProperties{ false, false, false, true } },
		   asset_cavern, TileLayer::Entity,
		   { 64, 128, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true }, EntityType::DungeonChest);
	createTile({ "Rocas 1", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Entity,
		   { 144, 64, TILE_SIZE, TILE_SIZE });
	createTile({ "Rocas 2", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Entity,
		   { 144, 80, TILE_SIZE, TILE_SIZE });

	createTile({ "Antorcha", cavern, TileCategory::Object }, asset_cavern,
		   TileLayer::Entity, { 0, 144, TILE_SIZE, TILE_SIZE });
	createTile({ "Antorcha de costado", cavern, TileCategory::Object },
		   asset_cavern, TileLayer::Entity,
		   { 16, 144, TILE_SIZE, TILE_SIZE });

	createTile({ "Telaraña", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Overlay,
		   { 64, 96, TILE_SIZE, TILE_SIZE });

	createTile({ "Calabera decorativa", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Overlay,
		   { 112, 112, TILE_SIZE, TILE_SIZE });
	createTile({ "Huesos", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset_cavern, TileLayer::Overlay,
		   { 128, 96, TILE_SIZE, TILE_SIZE });
}

void SpriteSheet::preloadSprites()
{
	if (!tiles.empty()) {
		return;
	}
	preloadFarm();
	preloadHomeInterior();
	preloadTown();
	preloadCavernLevel();
}

const QPixmap *SpriteSheet::getSprite(const Tile &tile) const
{
	SpriteKey key{ tile.assetPath, tile.spriteX, tile.spriteY };
	auto it = sprites.find(key);
	if (it == sprites.end()) {
		return nullptr;
	}
	return &it->second;
}

std::vector<TileOption> SpriteSheet::getOptions(MapType mapType,
						TileCategory category) const
{
	std::vector<TileOption> result;
	std::copy_if(tiles.begin(), tiles.end(), std::back_inserter(result),
		     [mapType, category](const auto &option) {
			     return option.mapType == mapType &&
				    option.category == category;
		     });
	return result;
}

const TileOption *SpriteSheet::findTile(const Tile &tile) const
{
	for (const TileOption &option : tiles) {
		const Tile &definition = option.tile;

		if (definition.assetPath == tile.assetPath &&
		    definition.spriteX == tile.spriteX &&
		    definition.spriteY == tile.spriteY &&
		    definition.spriteWidth == tile.spriteWidth &&
		    definition.spriteHeight == tile.spriteHeight &&
		    definition.layer == tile.layer) {
			return &option;
		}
	}
	return nullptr;
}
