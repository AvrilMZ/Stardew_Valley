#ifndef EDITOR_MAP_H_
#define EDITOR_MAP_H_

#include <vector>

enum class MapType { Farm, HomeInterior, Town, Cavern };

enum class GroundType { Ground, Grass, Road, Water };

enum class TilesetType { FarmGround, FarmEnvironment, Interior, Town, Cavern };

/*
* Representa a una celda dentro del mapa, donde visualmente es el piso
*/
struct Tile {
	GroundType ground = GroundType::Grass;
	TilesetType tileset = TilesetType::FarmGround;
	int spriteX;
	int spriteY;
};

class Map {
    private:
	int width;
	int height;
	MapType type;
	std::vector<std::vector<Tile> > tiles;

	/*
	* Validamos la posición (x, y) dentro del mapa
	*/
	void validPos(int x, int y) const;

    public:
	/*
    * Creamos el mapa con las dimensiones dadas
    */
	Map(int width, int heigth, MapType type);

	/*
    * Obtiene el ancho del mapa
    */
	int getWidth() const;

	/*
	* Obtiene el tipo de mapa
	*/
	MapType getType() const;

	/*
    * Obtiene el alto del mapa
    */
	int getHeight() const;

	/*
    * Devuelve el tile de la posición (x,y)
    */
	Tile getTile(int x, int y) const;

	/*
	* Seteamos el nuevo valor del tile en la posición (x, y)
	*/
	void setTile(int x, int y, Tile tile);
};

#endif // EDITOR_MAP_H_
