#include "sprite_sheet.h"
#include <QString>
#include <map>
#include <tuple>
#include <QPixmap>
#include <vector>

SpriteSheet::SpriteSheet(AssetsManager &assetsManager)
	: assetsManager(assetsManager)
{
}

void SpriteSheet::createTile(const QString &name, MapType mapType,
			     TileCategory category, const QString &asset,
			     TileLayer layer, int x, int y, int width,
			     int height, EntityType entityType)
{
	const QPixmap &tileset = assetsManager.getPixMap(asset);
	Tile tile;
	tile.assetPath = asset;
	tile.layer = layer;
	tile.spriteX = x;
	tile.spriteY = y;
	tile.spriteWidth = width;
	tile.spriteHeight = height;
	QPixmap sprite = tileset.copy(x, y, width, height);
	SpriteKey key{ tile.assetPath, tile.spriteX, tile.spriteY };
	sprites.emplace(key, sprite);
	tiles.push_back(
		TileOption{ name, mapType, tile, category, entityType });
}

void SpriteSheet::preloadFarm()
{
	MapType farm = MapType::Farm;
	QString asset_water = AssetPaths::Farm::Environment::Enviroment;
	QString asset_ground = AssetPaths::Farm::Environment::Ground;
	QString asset_floorAndWalls =
		AssetPaths::Farm::Environment::TilesetsFloorAndWalls;

	// Grounds

	createTile("Hierba", farm, TileCategory::Ground, asset_water,
		   TileLayer::Ground, 0, 304, TILE_SIZE, TILE_SIZE);
	createTile("Tierra", farm, TileCategory::Ground, asset_floorAndWalls,
		   TileLayer::Ground, 128, 496, TILE_SIZE * 2, TILE_SIZE * 2);
	createTile("Camino horizontal", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Ground, 16, 176, TILE_SIZE,
		   TILE_SIZE);
	createTile("Camino vertical", farm, TileCategory::Ground, asset_ground,
		   TileLayer::Ground, 64, 192, TILE_SIZE, TILE_SIZE);
	createTile("Camino de piedra", farm, TileCategory::Ground,
		   asset_floorAndWalls, TileLayer::Ground, 160, 784,
		   DOUBLE_SIZE, DOUBLE_SIZE);
	createTile("Arena", farm, TileCategory::Ground, asset_floorAndWalls,
		   TileLayer::Ground, 0, 528, DOUBLE_SIZE, DOUBLE_SIZE);
	createTile("Agua", farm, TileCategory::Ground, asset_water,
		   TileLayer::Ground, 0, 160, TILE_SIZE, TILE_SIZE);
	createTile("Punta superior izquierda", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 128, 0, TILE_SIZE,
		   TILE_SIZE);
	createTile("Punta superior derecha", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 144, 0, TILE_SIZE,
		   TILE_SIZE);
	createTile("Punta inferior izquierda", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 128, 16, TILE_SIZE,
		   TILE_SIZE);
	createTile("Punta inferior derecha", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 144, 16, TILE_SIZE,
		   TILE_SIZE);
	createTile("Borde horizontal superior", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 144, 32, TILE_SIZE,
		   TILE_SIZE);
	createTile("Borde horizontal inferior", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 144, 64, TILE_SIZE,
		   TILE_SIZE);
	createTile("Borde vertical izquierdo", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 128, 48, TILE_SIZE,
		   TILE_SIZE);
	createTile("Borde vertical derecho", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 160, 48, TILE_SIZE,
		   TILE_SIZE);
	createTile("Esquina superior izquierda", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 128, 32, TILE_SIZE,
		   TILE_SIZE);
	createTile("Esquina superior derecha", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 160, 32, TILE_SIZE,
		   TILE_SIZE);
	createTile("Esquina inferior izquierda", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 128, 64, TILE_SIZE,
		   TILE_SIZE);
	createTile("Esquina inferior derecha", farm, TileCategory::Ground,
		   asset_ground, TileLayer::Overlay, 160, 64, TILE_SIZE,
		   TILE_SIZE);

	// Objets

	QString asset_fence = AssetPaths::Farm::Environment::Fence;
	createTile("Cerca esquina superior izquierda", farm,
		   TileCategory::Object, asset_fence, TileLayer::Overlay, 0, 0,
		   TILE_SIZE, TILE_SIZE);
	createTile("Cerca esquina superior derecha", farm, TileCategory::Object,
		   asset_fence, TileLayer::Overlay, 32, 0, TILE_SIZE,
		   TILE_SIZE);
	createTile("Cerca conectada horizontal", farm, TileCategory::Object,
		   asset_fence, TileLayer::Overlay, 16, 32, TILE_SIZE,
		   TILE_SIZE);
	createTile("Cerca conectada vertical", farm, TileCategory::Object,
		   asset_fence, TileLayer::Overlay, 0, 16, TILE_SIZE,
		   TILE_SIZE);
	createTile("Cerca esquina inferior izquierda", farm,
		   TileCategory::Object, asset_fence, TileLayer::Overlay, 0, 32,
		   TILE_SIZE, TILE_SIZE);
	createTile("Cerca esquina inferior derecha", farm, TileCategory::Object,
		   asset_fence, TileLayer::Overlay, 32, 32, TILE_SIZE,
		   TILE_SIZE);
	createTile("Cerca desconectada", farm, TileCategory::Object,
		   asset_fence, TileLayer::Overlay, 16, 64, TILE_SIZE,
		   TILE_SIZE);

	// Structs
	QString asset_trees = AssetPaths::Farm::Environment::Trees;
	createTile("Árbol", farm, TileCategory::Structure, asset_trees,
		   TileLayer::Entity, 0, 0, 48, 96, EntityType::Generic);

	QString asset_cabins = AssetPaths::Farm::Environment::TilesetsCabins;
	int num_cabin = 1;
	for (int y = 0; y < 784; y += CABIN_HEIGHT) {
		for (int x = 0; x < 240; x += CABIN_WIDTH) {
			createTile(QString("Cabaña %1").arg(num_cabin), farm,
				   TileCategory::Structure, asset_cabins,
				   TileLayer::Entity, x, y, CABIN_WIDTH,
				   CABIN_HEIGHT, EntityType::Cabin);
			num_cabin++;
		}
	}
}

void SpriteSheet::preloadHomeInterior()
{
	MapType interior = MapType::HomeInterior;
	QString asset_floorAndWalls =
		AssetPaths::Farm::Environment::TilesetsFloorAndWalls;

	// Floors
	createTile("Piso de madera", interior, TileCategory::FloorAndWall,
		   asset_floorAndWalls, TileLayer::Ground, 64, 496,
		   TILE_SIZE * 2, TILE_SIZE * 2);
	createTile("Piso con azulejos", interior, TileCategory::FloorAndWall,
		   asset_floorAndWalls, TileLayer::Ground, 192, 432,
		   TILE_SIZE * 2, TILE_SIZE * 2);

	createTile("Piso blanco y negro", interior, TileCategory::FloorAndWall,
		   asset_floorAndWalls, TileLayer::Ground, 192, 496,
		   DOUBLE_SIZE, DOUBLE_SIZE);

	createTile("Piso de ladrillos", interior, TileCategory::FloorAndWall,
		   asset_floorAndWalls, TileLayer::Ground, 160, 528,
		   DOUBLE_SIZE, DOUBLE_SIZE);

	// Walls
	int num_wall = 1;
	for (int y = 0; y < 432 && num_wall < WALLS_LIMIT; y += WALL_HEIGHT) {
		for (int x = 0; x < 256 && num_wall < WALLS_LIMIT;
		     x += WALL_WIDTH) {
			if (num_wall >= 139) {
				break;
			}
			createTile(QString("Pared %1").arg(num_wall), interior,
				   TileCategory::FloorAndWall,
				   asset_floorAndWalls, TileLayer::Wall, x, y,
				   WALL_WIDTH, WALL_HEIGHT);
			num_wall++;
		}
	}

	QString asset_furniture =
		AssetPaths::Farm::Environment::TilesetsFurniture;
	// Objetos
	createTile("Silla de madera de roble", interior, TileCategory::Object,
		   asset_furniture, TileLayer::Entity, 0, 0, TILE_SIZE,
		   DOUBLE_SIZE, EntityType::Generic);
	createTile("Sillón marrón", interior, TileCategory::Object,
		   asset_furniture, TileLayer::Entity, 0, 256, TRIPLE_SIZE,
		   DOUBLE_SIZE, EntityType::Generic);
	createTile("Mesa de madera", interior, TileCategory::Object,
		   asset_furniture, TileLayer::Entity, 0, 568, DOUBLE_SIZE, 40,
		   EntityType::Generic);
	createTile("Cama", interior, TileCategory::Object, asset_furniture,
		   TileLayer::Entity, 0, 1032, DOUBLE_SIZE, 56,
		   EntityType::Bed);

	// Decoración
	createTile("Vidriero", interior, TileCategory::Decoration,
		   asset_furniture, TileLayer::Entity, 0, 640, TRIPLE_SIZE,
		   TRIPLE_SIZE, EntityType::Generic);

	createTile("Biblioteca", interior, TileCategory::Decoration,
		   asset_furniture, TileLayer::Entity, 80, 640, DOUBLE_SIZE,
		   TRIPLE_SIZE, EntityType::Generic);

	createTile("Lámpara", interior, TileCategory::Decoration,
		   asset_furniture, TileLayer::Entity, 64, 728, TILE_SIZE, 40,
		   EntityType::Generic);

	int num_plant = 1;
	int y_plant = 688;
	for (int x = 0; x < 240; x += TILE_SIZE) {
		createTile(QString("Planta %1").arg(num_plant), interior,
			   TileCategory::Decoration, asset_furniture,
			   TileLayer::Entity, x, y_plant, TILE_SIZE,
			   DOUBLE_SIZE);
		num_plant++;
	}
}

void SpriteSheet::preloadTown()
{
}

void SpriteSheet::preloadCavernLevel(int level)
{
	(void)level;
}

void SpriteSheet::preloadCaverns()
{
}

void SpriteSheet::preloadSprites()
{
	if (!tiles.empty()) {
		return;
	}
	preloadFarm();
	preloadHomeInterior();
	preloadTown();
	preloadCaverns();
	preloadCavernLevel(1);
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
