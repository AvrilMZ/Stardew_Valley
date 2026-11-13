#ifndef EDITOR_MAP_H_
#define EDITOR_MAP_H_

#include <vector>
#include <QString>

enum class MapType { Farm, HomeInterior, Town, Cavern };

enum class EntityType { Generic, Cabin, Bed };

enum class NPCName { NONE, Marnie, Clint, Pierre, Robin };

enum class TileLayer { Ground, Overlay, Wall, Entity, NPC };

enum class CollisionType {
    NONE,
    CELL,
    BASE,
	TOP, 
    FULL
};

/*
* Representa a la colisión de cada celda, donde se tienen los atributos:
* - collType: es el tipo de colisión
* - isSolid: indica si hay colisión o no
* - footprintW: es el ancho de la colisión
* - footprintH: es la altura de la colisión
* - (offsetX, offsetY) son las coordenadas donde empieza la colisión
*/
struct Collision {
	CollisionType collType = CollisionType::NONE;
	bool isSolid = false;
    int footprintW = 1;
    int footprintH = 1;
	int offsetX = 0;
    int offsetY = 0;
};

/*
* Representa a una celda dentro del mapa con hasta cinco capas:
* 1) El piso
* 2) La capa superior del piso
* 3) Las paredes
* 4) Las entidades
* 5) Los NPCs
*/
struct Tile {
	TileLayer layer = TileLayer::Ground;
	QString assetPath;
	int spriteX = 0;
	int spriteY = 0;
	int spriteWidth = 16;
	int spriteHeight = 16;
	Collision collision;
};

/*
* Almacenamos las estructuras u objetos grandes
*/
struct MapEntity {
	Tile tile;
	int x;
	int y;
	EntityType type = EntityType::Generic;
};

/*
* Almacenamos los NPCs
*/
struct NPC {
	Tile tile;
	int x;
	int y;
	NPCName name;
};

/*
* Define un portal que va de un mapa a otro
*/
struct MapPortal {
	int x;
	int y;
	MapType destinationMap;
	int destinationLevel = -1;
	int destinationCabin = -1;
	int destinationX;
	int destinationY;
};

class Map {
    private:
	int width;
	int height;
	MapType type;
	std::vector<std::vector<Tile> > tiles;
	std::vector<std::vector<Tile> > overlays;
	std::vector<std::vector<bool> > hasOverlay;
	std::vector<MapEntity> walls;
	std::vector<MapEntity> entities;
	std::vector<NPC> npcs;
	std::vector<MapPortal> portals;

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
	* Eliminamos el overlay de una posición.
	*/
	void removeOverlay(int x, int y);

	/*
	* Obtiene la capa superior del tile
	*/
	Tile getOverlay(int x, int y) const;

	/*
	* Obtiene a los tiles del mapa
	*/
	const std::vector<std::vector<Tile> > &getTiles() const;

	/*
	* Agregamos una pared al mapa
	*/
	void addWall(int x, int y, Tile tile);

	/*
	* Agregamos una entidad al mapa
	*/
	void addEntity(int x, int y, Tile tile,
		       EntityType type = EntityType::Generic);

	/*
	* Agregamos un NPC al mapa
	*/
	void addNPC(int x, int y, Tile tile, NPCName name);

	/*
	* Verifica si un NPC está en el mapa
	*/
	bool isNPCInMap(NPCName name) const;

	/*
	* Agregamos un portal al mapa
	*/
	void addPortal(MapPortal portal);

	/*
	* Eliminamos el portal de una posición
	*/
	bool removePortal(int x, int y);

	/*
	* Vemos si hay un portal en esa posición
	*/
	bool hasPortalAt(int x, int y) const;

	/*
	* Eliminamos la entidad que ocupa la posición.
	* Devuelve true si encontró y eliminó una entidad.
	*/
	bool removeEntity(int x, int y);

	/*
	* Eliminamos el NPC si está en el mapa
	*/
	bool removeNPC(int x, int y);

	/*
	* Obtenemos las paredes del mapa
	*/
	const std::vector<MapEntity> &getWalls() const;

	/*
	* Obtenemos las entidades del mapa
	*/
	const std::vector<MapEntity> &getEntities() const;

	/*
	* Obtenemos todos los NPCs del mapa
	*/
	const std::vector<NPC> &getNPCs() const;

	/*
	* Obtenemos todos los portales
	*/
	const std::vector<MapPortal> &getPortals() const;

	/*
	* Obtenemos un portal basado en una posición
	*/
	const MapPortal *getPortalAt(int x, int y) const;

	/*
	* Limpiamos los portales del mapa
	*/
	void clearPortals();

	/*
	* Obtenemos la cantidad de cabañas dentro del mapa
	*/
	int getCabinCount() const;
};

#endif // EDITOR_MAP_H_
