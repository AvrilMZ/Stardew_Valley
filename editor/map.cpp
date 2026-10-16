#include "map.h"
#include <vector>
#include <stdexcept>

Map::Map(int width, int height)
	: width(width)
	, height(height)
{
	if (width <= 0 || height <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa son inválidas.");
	}
	tiles = std::vector<std::vector<Tile> >(
		width, std::vector<Tile>(height, Tile{}));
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
