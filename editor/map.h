#ifndef EDITOR_MAP_H_
#define EDITOR_MAP_H_

#include <vector>

enum class GroundType { Ground, Grass, Road, Water };

enum class EnemyType { None, Skeleton, Orc, Vampire, Skull };

enum class ObjectType { None, Deco, Structure, Other };

/*
* Representa a una celda dentro del mapa
*/
struct Tile {
	GroundType ground = GroundType::Ground;
	EnemyType enemy = EnemyType::None;
	ObjectType obj = ObjectType::None;
};

class Map {
    private:
	int width;
	int height;
	std::vector<std::vector<Tile> > tiles;

	/*
	* Validamos la posición (x, y) dentro del mapa
	*/
	void validPos(int x, int y) const;

    public:
	/*
    * Creamos el mapa con las dimensiones dadas
    */
	Map(int width, int heigth);

	/*
    * Obtiene el ancho del mapa
    */
	int getWidth() const;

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
