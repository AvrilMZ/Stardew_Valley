#include "sprite_sheet.h"
#include <QString>
#include <map>
#include <tuple>
#include <QPixmap>
#include <vector>
#include <algorithm>
#include <iterator>

SpriteSheet::SpriteSheet(AssetsManager &assetsManager)
	: assetsManager(assetsManager)
{
}

void SpriteSheet::createTile(const QString &name, MapType mapType,
			     TileCategory category, const QString &asset,
			     GroundType groundType, TileLayer layer, int x,
			     int y, int width, int height)
{
	const QPixmap &tileset = assetsManager.getPixMap(asset);
	Tile tile;
	tile.assetPath = asset;
	tile.ground = groundType;
	tile.layer = layer;
	tile.spriteX = x;
	tile.spriteY = y;
	tile.spriteWidth = width;
	tile.spriteHeight = height;
	QPixmap sprite = tileset.copy(x, y, width, height);
	SpriteKey key{ tile.assetPath, tile.spriteX, tile.spriteY };
	sprites.emplace(key, sprite);
	tiles.push_back(TileOption{ name, mapType, tile, category });
}

void SpriteSheet::preloadFarm()
{
	MapType farm = MapType::Farm;
	QString asset_water = AssetPaths::Farm::Environment::Enviroment;
	QString asset_ground = AssetPaths::Farm::Environment::Ground;

	createTile("Hierba", farm, TileCategory::Ground, asset_ground,
		   GroundType::Grass, TileLayer::Ground, 32, 32, TILE_SIZE,
		   TILE_SIZE);
	createTile("Tierra", farm, TileCategory::Ground, asset_ground,
		   GroundType::Dirt, TileLayer::Ground, 32, 16, TILE_SIZE,
		   TILE_SIZE);
	createTile("Camino horizontal", farm, TileCategory::Ground,
		   asset_ground, GroundType::Road, TileLayer::Ground, 16, 176,
		   TILE_SIZE, TILE_SIZE);
	createTile("Camino vertical", farm, TileCategory::Ground, asset_ground,
		   GroundType::Road, TileLayer::Ground, 64, 192, TILE_SIZE,
		   TILE_SIZE);
	createTile("Agua", farm, TileCategory::Ground, asset_water,
		   GroundType::Water, TileLayer::Ground, 0, 160, TILE_SIZE,
		   TILE_SIZE);
	createTile("Punta superior izquierda", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 128, 0,
		   TILE_SIZE, TILE_SIZE);
	createTile("Punta superior derecha", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 144, 0,
		   TILE_SIZE, TILE_SIZE);
	createTile("Punta inferior izquierda", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 128, 16,
		   TILE_SIZE, TILE_SIZE);
	createTile("Punta inferior derecha", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 144, 16,
		   TILE_SIZE, TILE_SIZE);
	createTile("Borde horizontal superior", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 144, 32,
		   TILE_SIZE, TILE_SIZE);
	createTile("Borde horizontal inferior", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 144, 64,
		   TILE_SIZE, TILE_SIZE);
	createTile("Borde vertical izquierdo", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 128, 48,
		   TILE_SIZE, TILE_SIZE);
	createTile("Borde vertical derecho", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 160, 48,
		   TILE_SIZE, TILE_SIZE);
	createTile("Esquina superior izquierda", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 128, 32,
		   TILE_SIZE, TILE_SIZE);
	createTile("Esquina superior derecha", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 160, 32,
		   TILE_SIZE, TILE_SIZE);
	createTile("Esquina inferior izquierda", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 128, 64,
		   TILE_SIZE, TILE_SIZE);
	createTile("Esquina inferior derecha", farm, TileCategory::Ground,
		   asset_ground, GroundType::Dirt, TileLayer::Overlay, 160, 64,
		   TILE_SIZE, TILE_SIZE);

	QString asset_fence = AssetPaths::Farm::Environment::Fence;
	createTile("Cerca esquina superior izquierda", farm,
		   TileCategory::Object, asset_fence, GroundType::Dirt,
		   TileLayer::Overlay, 0, 0, TILE_SIZE, TILE_SIZE);
	createTile("Cerca esquina superior derecha", farm, TileCategory::Object,
		   asset_fence, GroundType::Dirt, TileLayer::Overlay, 32, 0,
		   TILE_SIZE, TILE_SIZE);
	createTile("Cerca conectada horizontal", farm, TileCategory::Object,
		   asset_fence, GroundType::Dirt, TileLayer::Overlay, 16, 32,
		   TILE_SIZE, TILE_SIZE);
	createTile("Cerca conectada vertical", farm, TileCategory::Object,
		   asset_fence, GroundType::Dirt, TileLayer::Overlay, 0, 16,
		   TILE_SIZE, TILE_SIZE);
	createTile("Cerca esquina inferior izquierda", farm,
		   TileCategory::Object, asset_fence, GroundType::Dirt,
		   TileLayer::Overlay, 0, 32, TILE_SIZE, TILE_SIZE);
	createTile("Cerca esquina inferior derecha", farm, TileCategory::Object,
		   asset_fence, GroundType::Dirt, TileLayer::Overlay, 32, 32,
		   TILE_SIZE, TILE_SIZE);
	createTile("Cerca desconectada", farm, TileCategory::Object,
		   asset_fence, GroundType::Dirt, TileLayer::Overlay, 16, 64,
		   TILE_SIZE, TILE_SIZE);

	QString asset_trees = AssetPaths::Farm::Environment::Trees;
	createTile("Árbol", farm, TileCategory::Structure, asset_trees,
		   GroundType::Dirt, TileLayer::Entity, 0, 0, 48, 96);

	QString asset_cabins = AssetPaths::Farm::Environment::TilesetsCabins;
	int num_cabin = 1;
	for (int y = 0; y < 784; y += CABIN_HEIGHT) {
		for (int x = 0; x < 240; x += CABIN_WIDTH) {
			createTile(QString("Cabaña %1").arg(num_cabin), farm,
				   TileCategory::Structure, asset_cabins,
				   GroundType::Dirt, TileLayer::Entity, x, y,
				   CABIN_WIDTH, CABIN_HEIGHT);
			num_cabin++;
		}
	}
}

void SpriteSheet::preloadHomeInterior()
{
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
