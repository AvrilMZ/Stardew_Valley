#ifndef EDITOR_MAP_H_
#define EDITOR_MAP_H_

#include <vector>

enum class MapType { Farm, HomeInterior, Town, Cavern };

enum class GroundType { Ground, Grass, Road, Water };

enum class TilesetType {
	FarmGround,
	FarmEnvironment,
	Cabins,
	Interior,
	Town,
	Cavern
};

enum class TileLayer { Ground, Overlay, Entity };

/*
* Representa a una celda dentro del mapa con tres capas:
* 1) El piso
* 2) La capa superior del piso
* 3) Las entidades que irían por encima de ambas capas
*/
struct Tile {
	GroundType ground = GroundType::Grass;
	TilesetType tileset = TilesetType::FarmGround;
	TileLayer layer = TileLayer::Ground;
	int spriteX = 0;
	int spriteY = 0;
	int spriteWidth = 16;
	int spriteHeight = 16;
};

/*
* Almacenamos las estructuras u objetos grandes
*/
struct MapEntity {
	Tile tile;
	int x;
	int y;
};

class Map {
    private:
	int width;
	int height;
	MapType type;
	std::vector<std::vector<Tile> > tiles;
	std::vector<std::vector<Tile> > overlays;
	std::vector<std::vector<bool> > hasOverlay;
	std::vector<MapEntity> entities;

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

	/*
	* Setamos la nueva capa superior del tile dado
	*/
	void setOverlay(int x, int y, Tile tile);

	/*
	* Devuelve true o false si un tile tiene una capa superior
	*/
	bool hasOverlayAt(int x, int y) const;

	/*
	* Obtiene la capa superior del tile
	*/
	Tile getOverlay(int x, int y) const;

	/*
	* Obtiene a los tiles del mapa
	*/
	const std::vector<std::vector<Tile> > &getTiles() const;

	/*
	* Agregamos una entidad al mapa
	*/
	void addEntity(int x, int y, Tile tile);

	/*
	* Obtenemos las entidades del mapa
	*/
	const std::vector<MapEntity> &getEntities() const;
};

#endif // EDITOR_MAP_H_
