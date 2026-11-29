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
	QString asset_water = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/environment-stardew-valley-tilesets.png"));
	QString asset_floorAndWalls =
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/tilesets-wallsandfloors.png"));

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
	createTile({ "Madera", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 64, 496, DOUBLE_SIZE, DOUBLE_SIZE });
	createTile({ "Tablones", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 96, 496, DOUBLE_SIZE, DOUBLE_SIZE });
	createTile({ "Piedra clara", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 160, 496, DOUBLE_SIZE, DOUBLE_SIZE });
	createTile({ "Suelo amarillo", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 0, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo azul", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 32, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo verde", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 96, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo verde 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 128, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Ladrillo rojo", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 160, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Piedra gris", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 192, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo azul claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 224, 528, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo rojo", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 0, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo naranja", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 32, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Tablones 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 64, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Ladrillo claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 96, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo azul oscuro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 128, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo negro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 192, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo estrellado", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 224, 576, TILE_SIZE, TILE_SIZE });
	createTile({ "Cesped", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 96, 608, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo turquesa", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 128, 608, TILE_SIZE, TILE_SIZE });
	createTile({ "Guijarros", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 96, 624, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo diagonal", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 128, 624, TILE_SIZE, TILE_SIZE });
	createTile({ "Cesped claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 32, 624, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo rosa", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 224, 624, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo lila", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 96, 736, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo menta", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 128, 736, TILE_SIZE, TILE_SIZE });
	createTile({ "Ladrillo claro 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 160, 736, TILE_SIZE, TILE_SIZE });
	createTile({ "Suelo rosa claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_floorAndWalls, TileLayer::Ground,
		   { 224, 736, TILE_SIZE, TILE_SIZE });

	createTile({ "Agua", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 0, 160, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 1", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 16, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 2", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 32, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 3", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 48, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 4", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 64, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 5", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 80, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 6", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 96, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 7", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 80, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 8", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 96, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 9", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 80, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 10", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 96, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Agua 11", type, TileCategory::Ground }, asset_water,
		   TileLayer::Ground, { 112, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	createTile({ "Arena 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 16, 16, TILE_SIZE, TILE_SIZE });
	createTile({ "Arena 3", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 32, 16, TILE_SIZE, TILE_SIZE });
	createTile({ "Tierra 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 48, 16, TILE_SIZE, TILE_SIZE });
	createTile({ "Tierra 3", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 64, 16, TILE_SIZE, TILE_SIZE });
	createTile({ "Arena 4", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 80, 16, TILE_SIZE, TILE_SIZE });
	createTile({ "Arena 5", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 96, 16, TILE_SIZE, TILE_SIZE });
	createTile({ "Tierra 4", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 16, 32, TILE_SIZE, TILE_SIZE });
	createTile({ "Tierra 5", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 32, 32, TILE_SIZE, TILE_SIZE });
	createTile({ "Arena 6", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 48, 32, TILE_SIZE, TILE_SIZE });
	createTile({ "Arena 7", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 112, 32, TILE_SIZE, TILE_SIZE });
	createTile({ "Guijarros", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 64, 32, TILE_SIZE, TILE_SIZE });
	createTile({ "Piedras", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset_water, TileLayer::Ground,
		   { 80, 48, TILE_SIZE, TILE_SIZE });

	QString asset_grass = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/environment-grass.png"));
	int num_grass = 1;
	const std::vector<SpriteRegion> grass_regions = {
		{ 0, 0, 16, 20 },
		{ 16, 2, 16, 18 },
		{ 32, 3, 12, 17 },
		{ 0, 20, 16, 20 },
		{ 16, 22, 16, 18 },
		{ 32, 23, 12, 17 },
		{ 0, 42, 16, 18 },
		{ 16, 42, 16, 18 },
		{ 32, 43, 12, 17 },
		{ 0, 62, 16, 18 },
		{ 16, 62, 16, 18 },
		{ 32, 63, 12, 17 },
		{ 0, 82, 16, 18 },
		{ 16, 82, 16, 18 },
		{ 32, 83, 12, 17 },
		{ 0, 102, 16, 18 },
		{ 16, 102, 16, 18 },
		{ 32, 103, 12, 17 },
		{ 0, 122, 16, 18 },
		{ 16, 122, 16, 18 },
		{ 32, 123, 12, 17 },
		{ 0, 162, 16, 18 },
		{ 16, 162, 16, 18 },
		{ 32, 163, 11, 17 },
		{ 0, 182, 16, 18 },
		{ 16, 182, 16, 18 },
		{ 32, 183, 11, 17 },
		{ 1, 202, 13, 18 },
		{ 16, 202, 16, 18 },
		{ 32, 203, 11, 17 },
		{ 0, 222, 16, 18 },
		{ 16, 222, 16, 18 },
		{ 32, 223, 11, 17 },
	};
	for (const SpriteRegion &region : grass_regions) {
		createTile({ QString("Pasto %1").arg(num_grass), type,
			     TileCategory::Object,
			     TileProperties{ true, true, false, false } },
			   asset_grass, TileLayer::Overlay, region);
		num_grass++;
	}
}

void SpriteSheet::preloadNPCs()
{
	MapType town = MapType::Town;
	createTile({ "Marnie", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_marnie.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Marnie);
	createTile({ "Clint", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_clint.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Clint);
	createTile({ "Pierre", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_pierre.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Pierre);
	createTile({ "Robin", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_robin.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Robin);
}

void SpriteSheet::preloadFarm()
{
	MapType farm = MapType::Farm;
	preloadTerrain(farm);
	QString asset_fence = QString::fromStdString(
		AssetPaths::getAssetsPath("farm/environment/fence.png"));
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

	QString asset_trees = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/environment-trees.png"));
	const std::vector<SpriteRegion> tree_regions = {
		{ 439, 2, 45, 81 },
		{ 0, 4, 48, 79 },
		{ 96, 4, 48, 79 },
		{ 146, 4, 48, 79 },
		{ 242, 4, 48, 79 },
		{ 292, 4, 48, 79 },
		{ 388, 4, 48, 79 },
		{ 442, 161, 41, 82 },
		{ 0, 166, 47, 75 },
		{ 96, 166, 47, 75 },
		{ 145, 166, 47, 75 },
		{ 241, 166, 47, 75 },
		{ 292, 166, 47, 75 },
		{ 388, 166, 47, 75 },
		{ 0, 325, 48, 81 },
		{ 96, 325, 48, 81 },
		{ 292, 325, 48, 81 },
		{ 388, 325, 48, 81 },
		{ 438, 325, 48, 81 },
		{ 0, 485, 48, 78 },
		{ 145, 485, 48, 78 },
		{ 292, 485, 48, 78 },
		{ 441, 490, 45, 73 },
		{ 0, 640, 48, 84 },
		{ 96, 640, 48, 83 },
		{ 293, 644, 46, 79 },
		{ 389, 644, 46, 79 },
		{ 439, 644, 46, 79 },
		{ 0, 800, 48, 84 },
		{ 96, 800, 48, 83 },
		{ 292, 803, 47, 80 },
		{ 388, 803, 47, 80 },
		{ 438, 805, 47, 78 },
		{ 11, 962, 31, 79 },
		{ 303, 962, 31, 79 },
		{ 449, 962, 31, 79 },
		{ 438, 1120, 48, 84 },
		{ 98, 1125, 44, 77 },
		{ 146, 1125, 44, 76 },
		{ 292, 1136, 48, 67 },
		{ 388, 1136, 48, 67 },
		{ 1, 1143, 45, 59 },
	};
	int num_tree = 1;
	for (const SpriteRegion &region : tree_regions) {
		createTile({ QString("Árbol %1").arg(num_tree), farm,
			     TileCategory::Structure,
			     TileProperties{ true, false, false, false } },
			   asset_trees, TileLayer::Entity, region,
			   { CollisionType::BASE, true, 2, 1, 1, 5 });
		num_tree++;
	}
	createTile({ "Raíz del árbol",
		     farm,
		     TileCategory::Structure,
		     { true, false, false, false } },
		   asset_trees, TileLayer::Entity,
		   { 32, 110, TILE_SIZE + 2, TILE_SIZE + 2 },
		   { CollisionType::BASE, true, 1, 1 });

	QString asset_cabins = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/tilesets_cabins.png"));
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
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/tilesets-wallsandfloors.png"));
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
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/tilesets_farmhouse.png"));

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
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/tilesets_furniture.png"));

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
		QString::fromStdString(AssetPaths::getAssetsPath(
			"market/world/stardewvalley/pelicantown_buildings.png"));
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
	QString asset_cavern = QString::fromStdString(AssetPaths::getAssetsPath(
		"caverns/environment/dungeon_tileset.png"));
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
