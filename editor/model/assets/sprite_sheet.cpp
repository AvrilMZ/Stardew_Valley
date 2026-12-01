#include "sprite_sheet.h"
#include "cell_factory.h"
#include "common/asset_paths.h"

#include <QString>
#include <map>
#include <tuple>
#include <QPixmap>
#include <vector>
#include <utility>

SpriteSheet::SpriteSheet(AssetsManager &assets_manager)
	: assets_manager(assets_manager)
{
}

void SpriteSheet::create_tile(const TileMetadata &metadata, const QString &asset,
			     TileLayer layer, const SpriteRegion &region,
			     const Collision &collision, EntityType entity_type,
			     NPCName npc, PortalType portal_type)
{
	const QPixmap &tileset = assets_manager.get_pix_map(asset);
	Tile tile;
	tile.asset_path = asset;
	tile.layer = layer;
	tile.sprite_x = region.x;
	tile.sprite_y = region.y;
	tile.sprite_width = region.width;
	tile.sprite_height = region.height;
	tile.properties = metadata.properties;
	tile.collision = collision;
	QPixmap sprite =
		tileset.copy(region.x, region.y, region.width, region.height);
	SpriteKey key{ tile.asset_path, tile.sprite_x, tile.sprite_y };
	sprites.emplace(key, sprite);
	TileOption option;
	option.name = metadata.name;
	option.map_type = metadata.map_type;
	option.tile = tile;
	option.category = metadata.category;
	option.entity_type = entity_type;
	option.npc = npc;
	option.portal_type = portal_type;
	option.cells = CellFactory::generate(metadata, region, collision);
	tiles.push_back(std::move(option));
}

void SpriteSheet::preload_terrain(MapType type)
{
	const QString asset_water = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/environment-stardew-valley-tilesets.png"));
	const QString asset_floor_and_walls =
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/tilesets-wallsandfloors.png"));
	preload_floors(type, asset_floor_and_walls);
	preload_water(type, asset_water);
	preload_grass(type);
}

void SpriteSheet::preload_floors(MapType type, const QString &asset)
{
	create_tile({ "Tierra", type, TileCategory::Ground,
		     TileProperties{ true, true, true, false } },
		   asset, TileLayer::Ground,
		   { 128, 496, DOUBLE_SIZE, DOUBLE_SIZE });

	create_tile({ "Camino de piedra", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 160, 784, DOUBLE_SIZE, DOUBLE_SIZE });

	create_tile({ "Arena", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 0, 528, DOUBLE_SIZE, DOUBLE_SIZE });
	create_tile({ "Madera", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 64, 496, DOUBLE_SIZE, DOUBLE_SIZE });
	create_tile({ "Tablones", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 496, DOUBLE_SIZE, DOUBLE_SIZE });
	create_tile({ "Piedra clara", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 160, 496, DOUBLE_SIZE, DOUBLE_SIZE });
	create_tile({ "Suelo amarillo", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 0, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo azul", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 32, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo verde", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo verde 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Ladrillo rojo", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 160, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Piedra gris", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 192, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo azul claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 224, 528, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo rojo", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 0, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo naranja", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 32, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Tablones 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 64, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Ladrillo claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo azul oscuro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo negro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 192, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo estrellado", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 224, 576, TILE_SIZE, TILE_SIZE });
	create_tile({ "Cesped", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 608, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo turquesa", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 608, TILE_SIZE, TILE_SIZE });
	create_tile({ "Guijarros", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 624, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo diagonal", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 624, TILE_SIZE, TILE_SIZE });
	create_tile({ "Cesped claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 32, 624, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo rosa", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 224, 624, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo lila", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 736, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo menta", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 736, TILE_SIZE, TILE_SIZE });
	create_tile({ "Ladrillo claro 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 160, 736, TILE_SIZE, TILE_SIZE });
	create_tile({ "Suelo rosa claro", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 224, 736, TILE_SIZE, TILE_SIZE });
}

void SpriteSheet::preload_water(MapType type, const QString &asset)
{
	create_tile({ "Hierba", type, TileCategory::Ground,
		     TileProperties{ true, true, true, false } },
		   asset, TileLayer::Ground,
		   { 0, 304, TILE_SIZE, TILE_SIZE });


	create_tile({ "Agua", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 0, 160, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 1", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 16, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 2", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 32, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 3", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 48, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 4", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 64, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 5", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 80, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 6", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 96, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 7", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 80, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 8", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 96, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 9", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 80, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 10", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 96, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Agua 11", type, TileCategory::Ground }, asset,
		   TileLayer::Ground, { 112, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Arena 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 16, 16, TILE_SIZE, TILE_SIZE });
	create_tile({ "Arena 3", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 32, 16, TILE_SIZE, TILE_SIZE });
	create_tile({ "Tierra 2", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 48, 16, TILE_SIZE, TILE_SIZE });
	create_tile({ "Tierra 3", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 64, 16, TILE_SIZE, TILE_SIZE });
	create_tile({ "Arena 4", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 80, 16, TILE_SIZE, TILE_SIZE });
	create_tile({ "Arena 5", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 96, 16, TILE_SIZE, TILE_SIZE });
	create_tile({ "Tierra 4", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 16, 32, TILE_SIZE, TILE_SIZE });
	create_tile({ "Tierra 5", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 32, 32, TILE_SIZE, TILE_SIZE });
	create_tile({ "Arena 6", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 48, 32, TILE_SIZE, TILE_SIZE });
	create_tile({ "Arena 7", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 112, 32, TILE_SIZE, TILE_SIZE });
	create_tile({ "Guijarros", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 64, 32, TILE_SIZE, TILE_SIZE });
	create_tile({ "Piedras", type, TileCategory::Ground,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 80, 48, TILE_SIZE, TILE_SIZE });
}

void SpriteSheet::preload_grass(MapType type)
{
	QString asset_grass = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/environment-grass.png"));
	int num_grass = 1;
	const std::vector<SpriteRegion> grass_regions = {
		{ 0, 0, 16, 20 },   { 16, 2, 16, 18 },	 { 32, 3, 12, 17 },
		{ 0, 20, 16, 20 },  { 16, 22, 16, 18 },	 { 32, 23, 12, 17 },
		{ 0, 42, 16, 18 },  { 16, 42, 16, 18 },	 { 32, 43, 12, 17 },
		{ 0, 62, 16, 18 },  { 16, 62, 16, 18 },	 { 32, 63, 12, 17 },
		{ 0, 82, 16, 18 },  { 16, 82, 16, 18 },	 { 32, 83, 12, 17 },
		{ 0, 102, 16, 18 }, { 16, 102, 16, 18 }, { 32, 103, 12, 17 },
		{ 0, 122, 16, 18 }, { 16, 122, 16, 18 }, { 32, 123, 12, 17 },
		{ 0, 162, 16, 18 }, { 16, 162, 16, 18 }, { 32, 163, 11, 17 },
		{ 0, 182, 16, 18 }, { 16, 182, 16, 18 }, { 32, 183, 11, 17 },
		{ 1, 202, 13, 18 }, { 16, 202, 16, 18 }, { 32, 203, 11, 17 },
		{ 0, 222, 16, 18 }, { 16, 222, 16, 18 }, { 32, 223, 11, 17 },
	};
	for (const SpriteRegion &region : grass_regions) {
		create_tile({ QString("Pasto %1").arg(num_grass), type,
			     TileCategory::Object,
			     TileProperties{ true, true, false, false } },
			   asset_grass, TileLayer::Overlay, region);
		num_grass++;
	}
	create_tile({ "Pasto cortado 1", type, TileCategory::Object,
		     TileProperties{ true, true, false, false } },
		   asset_grass, TileLayer::Overlay,
		   { 0, 0, TILE_SIZE, TILE_SIZE });
	create_tile({ "Pasto cortado 2", type, TileCategory::Object,
		     TileProperties{ true, true, false, false } },
		   asset_grass, TileLayer::Overlay,
		   { 15, 0, TILE_SIZE, TILE_SIZE });
	create_tile({ "Pasto cortado 3", type, TileCategory::Object,
		     TileProperties{ true, true, false, false } },
		   asset_grass, TileLayer::Overlay,
		   { 30, 0, TILE_SIZE, TILE_SIZE });
}

void SpriteSheet::preload_npcs()
{
	MapType town = MapType::Town;
	create_tile({ "Marnie", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_marnie.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Marnie);
	create_tile({ "Clint", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_clint.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Clint);
	create_tile({ "Pierre", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_pierre.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Pierre);
	create_tile({ "Robin", town, TileCategory::NPC,
		     TileProperties{ false, false, false, true } },
		   QString::fromStdString(AssetPaths::getAssetsPath(
			   "market/npcs/npc_robin.png")),
		   TileLayer::NPC, { 0, 0, NPC_WIDTH, NPC_HEIGHT },
		   Collision{ CollisionType::BASE, true }, EntityType::Generic,
		   NPCName::Robin);
}

void SpriteSheet::preload_farm()
{
	const MapType farm = MapType::Farm;
	preload_terrain(farm);
	preload_fences(farm);
	preload_trees(farm);
	QString asset_farm_buildings = QString::fromStdString(AssetPaths::getAssetsPath("farm/environment/Tilesets-Farm-Buildings.png"));

	create_tile({ "Establo 1", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false } },
		   asset_farm_buildings, TileLayer::Entity, { 0, 0, 96, 107 },
		   { CollisionType::BASE, true, 6, 3, 0, 3 },
		   EntityType::Cowshed);
	create_tile({ "Establo 2", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false } },
		   asset_farm_buildings, TileLayer::Entity,
		   { 128, 0, 116, 104 },
		   { CollisionType::BASE, true, 7, 4, 0, 3 },
		   EntityType::Cowshed);
	create_tile({ "Establo 3", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false } },
		   asset_farm_buildings, TileLayer::Entity,
		   { 256, 0, 118, 112 },
		   { CollisionType::BASE, true, 7, 4, 0, 3 },
		   EntityType::Cowshed);

	create_tile({ "Gallinero 1", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false } },
		   asset_farm_buildings, TileLayer::Entity, { 0, 124, 96, 112 },
		   { CollisionType::BASE, true, 6, 4, 0, 3 },
		   EntityType::Henhouse);
	create_tile({ "Gallinero 2", farm, TileCategory::Structure,
		     TileProperties{ true, false, false, false } },
		   asset_farm_buildings, TileLayer::Entity,
		   { 128, 124, 112, 112 },
		   { CollisionType::BASE, true, 6, 4, 0, 3 },
		   EntityType::Henhouse);

	preload_cabins(farm);
}

void SpriteSheet::preload_fences(MapType farm)
{
	const QString asset_fence = QString::fromStdString(
		AssetPaths::getAssetsPath("farm/environment/fence.png"));
	create_tile({ "Cerca esquina superior izquierda", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 0, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Cerca esquina superior derecha", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 32, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Cerca conectada horizontal", farm, TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 16, 32, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Cerca conectada vertical", farm, TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 0, 16, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Cerca esquina inferior izquierda", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 0, 32, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Cerca esquina inferior derecha", farm,
		     TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 32, 32, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
	create_tile({ "Cerca desconectada", farm, TileCategory::Object },
		   asset_fence, TileLayer::Overlay,
		   { 16, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
}

void SpriteSheet::preload_trees(MapType type)
{
	const QString asset_trees =
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/environment-trees.png"));
	const std::vector<SpriteRegion> tree_regions = {
		{ 439, 2, 45, 81 },    { 0, 4, 48, 79 },
		{ 96, 4, 48, 79 },     { 146, 4, 48, 79 },
		{ 242, 4, 48, 79 },    { 292, 4, 48, 79 },
		{ 388, 4, 48, 79 },    { 442, 161, 41, 82 },
		{ 0, 166, 47, 75 },    { 96, 166, 47, 75 },
		{ 145, 166, 47, 75 },  { 241, 166, 47, 75 },
		{ 292, 166, 47, 75 },  { 388, 166, 47, 75 },
		{ 0, 325, 48, 81 },    { 96, 325, 48, 81 },
		{ 292, 325, 48, 81 },  { 388, 325, 48, 81 },
		{ 438, 325, 48, 81 },  { 0, 485, 48, 78 },
		{ 145, 485, 48, 78 },  { 292, 485, 48, 78 },
		{ 441, 490, 45, 73 },  { 0, 640, 48, 84 },
		{ 96, 640, 48, 83 },   { 293, 644, 46, 79 },
		{ 389, 644, 46, 79 },  { 439, 644, 46, 79 },
		{ 0, 800, 48, 84 },    { 96, 800, 48, 83 },
		{ 292, 803, 47, 80 },  { 388, 803, 47, 80 },
		{ 438, 805, 47, 78 },  { 11, 962, 31, 79 },
		{ 303, 962, 31, 79 },  { 449, 962, 31, 79 },
		{ 438, 1120, 48, 84 }, { 98, 1125, 44, 77 },
		{ 146, 1125, 44, 76 }, { 292, 1136, 48, 67 },
		{ 388, 1136, 48, 67 }, { 1, 1143, 45, 59 },
	};
	create_tile({ "Árbol 1", type, TileCategory::Structure,
		TileProperties{ true, false, false, false } },
		asset_trees, TileLayer::Entity, { 0, 0, 48, 96 },
		{ CollisionType::BASE, true, 1, 1, 1, 5 });
	int num_tree = 2;
	for (const SpriteRegion &region : tree_regions) {
		const int cols = (region.width + TILE_SIZE - 1) / TILE_SIZE;
		const int rows = (region.height + TILE_SIZE - 1) / TILE_SIZE;
		create_tile({ QString("Árbol %1").arg(num_tree), type,
			     TileCategory::Structure,
			     TileProperties{ true, false, false, false } },
			   asset_trees, TileLayer::Entity, region,
			   { CollisionType::BASE, true, 1, 1, (cols - 1) / 2,
			     rows - 1 });
		num_tree++;
	}
	create_tile({ "Raíz del árbol",
		     type,
		     TileCategory::Structure,
		     { true, false, false, false } },
		   asset_trees, TileLayer::Entity,
		   { 32, 110, TILE_SIZE + 2, TILE_SIZE + 2 },
		   { CollisionType::BASE, true, 1, 1 });
}

void SpriteSheet::preload_cabins(MapType farm)
{
	const QString asset_cabins =
		QString::fromStdString(AssetPaths::getAssetsPath(
			"farm/environment/tilesets_cabins.png"));
	int num_cabin = 1;
	for (int y = 0; y < 784; y += CABIN_HEIGHT) {
		for (int x = 0; x < 240; x += CABIN_WIDTH) {
			create_tile(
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

void SpriteSheet::preload_home_interior()
{
	const MapType interior = MapType::HomeInterior;
	const QString asset_walls = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/tilesets-wallsandfloors.png"));
	const QString asset_house = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/tilesets_farmhouse.png"));
	const QString asset_furniture = QString::fromStdString(AssetPaths::getAssetsPath(
		"farm/environment/tilesets_furniture.png"));
	preload_interior_floors(interior, asset_walls);
	preload_interior_edges(interior, asset_house);
	preload_interior_walls(interior, asset_walls);
	preload_interior_furniture(interior, asset_furniture);
}

void SpriteSheet::preload_interior_floors(MapType interior, const QString &asset)
{
	create_tile({ "Piso de madera", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 64, 496, DOUBLE_SIZE, DOUBLE_SIZE });

	create_tile({ "Piso con azulejos", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 192, 432, DOUBLE_SIZE, DOUBLE_SIZE });

	create_tile({ "Piso blanco y negro", interior,
		     TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 192, 496, DOUBLE_SIZE, DOUBLE_SIZE });

	create_tile({ "Piso de ladrillos", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 160, 528, DOUBLE_SIZE, DOUBLE_SIZE });
}

void SpriteSheet::preload_interior_edges(MapType interior, const QString &asset)
{
	create_tile({ "Borde vertical izquierdo", interior,
		     TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset, TileLayer::Ground,
		   { 0, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	create_tile({ "Borde vertical derecho", interior,
		     TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset, TileLayer::Ground,
		   { 176, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	create_tile({ "Borde superior", interior, TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset, TileLayer::Ground, { 64, 0, 14, 14 },
		   { CollisionType::CELL, true });

	create_tile({ "Borde inferior", interior, TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset, TileLayer::Overlay,
		   { 144, 168, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });

	create_tile({ "Entrada derecha", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Overlay,
		   { 96, 172, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	create_tile({ "Entrada izquierda", interior, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Overlay,
		   { 112, 172, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);

	create_tile({ "Fondo negro", interior, TileCategory::FloorAndWall,
		     TileProperties{ false, false, false, false } },
		   asset, TileLayer::Ground,
		   { 0, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true });
}

void SpriteSheet::preload_interior_walls(MapType interior, const QString &asset)
{
	int num_wall = 1;
	for (int y = 0; y < 432 && num_wall < WALLS_LIMIT; y += WALL_HEIGHT) {
		for (int x = 0; x < 256 && num_wall < WALLS_LIMIT;
		     x += WALL_WIDTH) {
			create_tile({ QString("Pared %1").arg(num_wall),
				     interior, TileCategory::FloorAndWall },
				   asset, TileLayer::Wall,
				   { x, y, WALL_WIDTH, WALL_HEIGHT },
				   { CollisionType::FULL, true, 1, 3 });
			num_wall++;
		}
	}
}

void SpriteSheet::preload_interior_furniture(MapType interior, const QString &asset)
{
	create_tile({ "Ventana", interior, TileCategory::Object },
		   asset, TileLayer::Entity,
		   { 514, 504, TILE_SIZE, DOUBLE_SIZE });

	create_tile({ "Cama", interior, TileCategory::Object,
		     TileProperties{ false, false, false, true } },
		   asset, TileLayer::Entity,
		   { 0, 1032, DOUBLE_SIZE, BED_HEIGHT },
		   { CollisionType::TOP, true, 2, 2 }, EntityType::Bed);
}

void SpriteSheet::preload_town()
{
	constexpr MapType town = MapType::Town;
	preload_terrain(town);
	preload_trees(town);
	preload_npcs();
	const QString asset_town_structures =
		QString::fromStdString(AssetPaths::getAssetsPath(
			"market/world/stardewvalley/pelicantown_buildings.png"));
	create_tile({ "Tienda de Pierre", town, TileCategory::Structure },
		   asset_town_structures, TileLayer::Entity,
		   { 80, 192, 160, 128 }, { CollisionType::FULL, true, 10, 8 },
		   EntityType::PierreShop);
	create_tile({ "Tienda de Clint", town, TileCategory::Structure },
		   asset_town_structures, TileLayer::Entity,
		   { 400, 0, 78, 128 }, { CollisionType::FULL, true, 5, 8 },
		   EntityType::ClintShop);
	create_tile({ "Centro de la ciudad",
		     town,
		     TileCategory::Structure,
		     { true, false, false, false } },
		   asset_town_structures, TileLayer::Entity,
		   { 192, 640, 192, 160 },
		   { CollisionType::BASE, true, 12, 8, 0, 2 },
		   EntityType::CommunityCenter);
}

void SpriteSheet::preload_cavern_level()
{
	const QString asset = QString::fromStdString(AssetPaths::getAssetsPath(
		"caverns/environment/dungeon_tileset.png"));
	preload_cavern_walls(asset);
	preload_cavern_floors(asset);
	preload_cavern_portals(asset);
	preload_cavern_objects(asset);
}

void SpriteSheet::preload_cavern_walls(const QString &asset)
{
	constexpr MapType cavern = MapType::Cavern;
	create_tile({ "Pared vertical izquierda 1", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 0, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared vertical izquierda 2", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 0, 16, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared horizontal superior 1", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 16, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared horizontal superior 2", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 32, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared horizontal superior 3", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 48, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared horizontal inferior 1", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 16, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared horizontal inferior 2", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 32, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared vertical derecha 1", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 80, 0, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Pared vertical derecha 2", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 80, 16, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Esquina inferior izquierda", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 64, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Esquina inferior derecha", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 80, 80, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Punta inferior izquierda", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 0, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
	create_tile({ "Punta inferior derecha", cavern,
		     TileCategory::FloorAndWall },
		   asset, TileLayer::Wall,
		   { 80, 64, TILE_SIZE, TILE_SIZE },
		   { CollisionType::FULL, true });
}

void SpriteSheet::preload_cavern_floors(const QString &asset)
{
	constexpr MapType cavern = MapType::Cavern;
	create_tile({ "Piso 1", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 112, 0, TILE_SIZE, TILE_SIZE });
	create_tile({ "Piso 2", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 0, TILE_SIZE, TILE_SIZE });
	create_tile({ "Piso 3", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 144, 0, TILE_SIZE, TILE_SIZE });
	create_tile({ "Piso 4", cavern, TileCategory::FloorAndWall,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Ground,
		   { 128, 16, TILE_SIZE, TILE_SIZE });
}

void SpriteSheet::preload_cavern_portals(const QString &asset)
{
	constexpr MapType cavern = MapType::Cavern;
	create_tile({ "Escotilla", cavern, TileCategory::EntranceAndExit,
		     TileProperties{ true, false, false, true } },
		   asset, TileLayer::Entity,
		   { 128, 48, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::NEXT_LEVEL);

	create_tile({ "Escalera", cavern, TileCategory::EntranceAndExit,
		     TileProperties{ true, false, false, true } },
		   asset, TileLayer::Entity,
		   { 144, 48, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::PREVIOUS_LEVEL);

	create_tile({ "Puerta izquierda frente", cavern,
		     TileCategory::EntranceAndExit },
		   asset, TileLayer::Overlay,
		   { 96, 96, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	create_tile({ "Puerta derecha frente", cavern,
		     TileCategory::EntranceAndExit },
		   asset, TileLayer::Overlay,
		   { 112, 96, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	create_tile({ "Puerta izquierda desde arriba 1", cavern,
		     TileCategory::EntranceAndExit },
		   asset, TileLayer::Overlay,
		   { 112, 64, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	create_tile({ "Puerta izquierda desde arriba 2", cavern,
		     TileCategory::EntranceAndExit },
		   asset, TileLayer::Overlay,
		   { 112, 80, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	create_tile({ "Puerta derecha desde arriba 1", cavern,
		     TileCategory::EntranceAndExit },
		   asset, TileLayer::Overlay,
		   { 128, 64, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
	create_tile({ "Puerta derecha desde arriba 2", cavern,
		     TileCategory::EntranceAndExit },
		   asset, TileLayer::Overlay,
		   { 128, 80, TILE_SIZE, TILE_SIZE }, {}, EntityType::Generic,
		   NPCName::NONE, PortalType::FARM);
}

void SpriteSheet::preload_cavern_objects(const QString &asset)
{
	constexpr MapType cavern = MapType::Cavern;
	create_tile({ "Cofre", cavern, TileCategory::Object,
		     TileProperties{ false, false, false, true } },
		   asset, TileLayer::Entity,
		   { 64, 128, TILE_SIZE, TILE_SIZE },
		   { CollisionType::CELL, true }, EntityType::DungeonChest);
	create_tile({ "Rocas 1", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Entity,
		   { 144, 64, TILE_SIZE, TILE_SIZE });
	create_tile({ "Rocas 2", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Entity,
		   { 144, 80, TILE_SIZE, TILE_SIZE });

	create_tile({ "Antorcha", cavern, TileCategory::Object }, asset,
		   TileLayer::Entity, { 0, 144, TILE_SIZE, TILE_SIZE });
	create_tile({ "Antorcha de costado", cavern, TileCategory::Object },
		   asset, TileLayer::Entity,
		   { 16, 144, TILE_SIZE, TILE_SIZE });

	create_tile({ "Telaraña", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Overlay,
		   { 64, 96, TILE_SIZE, TILE_SIZE });

	create_tile({ "Calabera decorativa", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Overlay,
		   { 112, 112, TILE_SIZE, TILE_SIZE });
	create_tile({ "Huesos", cavern, TileCategory::Object,
		     TileProperties{ true, false, false, false } },
		   asset, TileLayer::Overlay,
		   { 128, 96, TILE_SIZE, TILE_SIZE });
}

void SpriteSheet::preload_sprites()
{
	if (!tiles.empty()) {
		return;
	}
	preload_farm();
	preload_home_interior();
	preload_town();
	preload_cavern_level();
}

const QPixmap *SpriteSheet::get_sprite(const Tile &tile) const
{
	SpriteKey key{ tile.asset_path, tile.sprite_x, tile.sprite_y };
	auto it = sprites.find(key);
	if (it == sprites.end()) {
		return nullptr;
	}
	return &it->second;
}

std::vector<TileOption> SpriteSheet::get_options(MapType map_type,
						TileCategory category) const
{
	std::vector<TileOption> result;
	for (const TileOption &option : tiles) {
		if (option.map_type == map_type && option.category == category) {
			result.push_back(option);
		}
	}
	return result;
}

const TileOption *SpriteSheet::find_tile(const Tile &tile) const
{
	for (const TileOption &option : tiles) {
		const Tile &definition = option.tile;

		if (definition.asset_path == tile.asset_path &&
		    definition.sprite_x == tile.sprite_x &&
		    definition.sprite_y == tile.sprite_y &&
		    definition.sprite_width == tile.sprite_width &&
		    definition.sprite_height == tile.sprite_height &&
		    definition.layer == tile.layer) {
			return &option;
		}
	}
	return nullptr;
}
