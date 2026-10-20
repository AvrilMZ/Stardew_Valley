#include "map.h"
#include <vector>
#include <stdexcept>

Map::Map(int width, int height, MapType type)
	: width(width)
	, height(height)
	, type(type)
{
	if (width <= 0 || height <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa son inválidas.");
	}
	tiles = std::vector<std::vector<Tile> >(
		height, std::vector<Tile>(width, Tile{}));
}

void Map::validPos(int x, int y) const
{
	bool isValid = (0 <= x && x < width) && (0 <= y && y < height);
	if (!isValid) {
		throw std::out_of_range("Posición fuera del mapa.");
	}
}

int Map::getWidth() const
{
	return width;
}

int Map::getHeight() const
{
	return height;
}

MapType Map::getType() const
{
	return type;
}

Tile Map::getTile(int x, int y) const
{
	validPos(x, y);
	return tiles[y][x];
}

void Map::setTile(int x, int y, Tile tile)
{
	validPos(x, y);
	tiles[y][x] = tile;
}
