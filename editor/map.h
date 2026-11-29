#ifndef EDITOR_MAP_H_
#define EDITOR_MAP_H_

#include <vector>
#include "utils.h"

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
	std::vector<SpawnZone> spawnZones;

	/*
	* Validamos la posición (x, y) dentro del mapa
	*/
	void validPos(int x, int y) const;

	/*
	* Muevo el contenido en base al nuevo desplazamiento
	*/
	void shiftContent(int dx, int dy);

	/*
	* Elimina el contenido del mapa recortado
	*/
	void dropOutOfBounds();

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
	* Agrega una fila vacía arriba (atTop = true) o abajo (atTop = false)
	*/
	void insertRow(bool atTop);

	/*
	* Agrega una columna vacía a la izquierda (atLeft = true) o a la derecha (atLeft = false)
	*/
	void insertColumn(bool atLeft);

	/*
	* Elimina la fila de arriba (atTop = true) o la de abajo (atTop = false)
	* Se pierde lo que estaba en esa fila o quedó cortado por el borde
	*/
	void removeRow(bool atTop);

	/*
	* Elimina la columna de la izquierda (atLeft = true) o la de la derecha (atLeft = false)
	*/
	void removeColumn(bool atLeft);

	/*
	* Cambia las dimensiones
	*/
	void resize(int newWidth, int newHeight);

	/*
    * Devuelve el tile de la posición (x,y)
    */
	Tile getTile(int x, int y) const;

	/*
	* Seteamos el nuevo valor del tile en la posición (x, y)
	*/
	void setTile(int x, int y, const Tile &tile);

	/*
	* Se elimina el piso del mapa
	*/
	void removeTile(int x, int y);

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
	* Agregamos una zona de spawn al mapa
	*/
	void addSpawnZone(const SpawnZone &zone);

	/*
	* Recalcula las flags spawn_zone / mineral_zone de los tiles
	* a partir de las zonas, usando solo tiles válidos
	*/
	void applySpawnZones();

	/*
	* Cantidad de tiles válidos dentro de las zonas de ese tipo
	*/
	int countSpawnableTiles(SpawnType type) const;

	/*
	* Indica si un tile es válido para spawnear si tiene piso, 
	* es caminable y no está tapado por una pared, entidad, 
	* portal u overlay bloqueante
	*/
	bool isSpawnable(int x, int y, bool ignorePortals = false) const;

	/*
	* Eliminamos el portal de una posición
	*/
	bool removePortal(int x, int y);

	/*
	* Vemos si hay un portal en esa posición
	*/
	bool hasPortalAt(int x, int y) const;

	/*
	* Indica si se puede colocar la entidad sin superar el máximo de
	* entidades apiladas en alguna de las celdas que ocupa
	*/
	bool canPlaceEntity(int x, int y, const Tile &tile) const;

	/*
	* Eliminamos la entidad que ocupa la posición
	*/
	bool removeEntity(int x, int y);

	/*
	* Eliminamos el NPC si está en el mapa
	*/
	bool removeNPC(int x, int y);

	/*
	* Eliminamos la pared si está en el mapa
	*/
	bool removeWall(int x, int y);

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
	* Obtenemos las zonas de spawn del mapa
	*/
	const std::vector<SpawnZone> &getSpawnZones() const;

	/*
	* Limpiamos las zonas de spawn
	*/
	void clearSpawnZones();

	/*
	* Limpiamos las entidades del mapa
	*/
	void clearEntities();

	/*
	* Limpiamos las capas superiores del mapa
	*/
	void clearOverlays();

	/*
	* Limpiamos las paredes del mapa
	*/
	void clearWalls();

	/*
	* Obtenemos la cantidad de cabañas dentro del mapa
	*/
	int getCabinCount() const;
};

#endif // EDITOR_MAP_H_
