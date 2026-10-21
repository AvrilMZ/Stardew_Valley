#ifndef EDITOR_WORLD_H_
#define EDITOR_WORLD_H
#include "map.h"
#include <string>
#include <vector>

#define MAP_WIDTH 25
#define MAP_HEIGHT 20
#define HOME_INTERIOR_WIDTH 20
#define HOME_INTERIOR_HEIGTH 15

class World {
    private:
	std::string name;
	Map farm;
	Map town;
	Map homeInterior;
	std::vector<Map> cavernLevels;

    public:
	/*
    * Creamos el mundo del juego con el nombre 'name'
    */
	explicit World(const std::string &name);

	/*
    * Devuelve el nombre del mundo
    */
	const std::string &getName() const;

	/*
    * Devuelve el mapa de la granja
    */
	Map &getFarm();

	/*
    * Devuelve el mapa del interior de la cabaña del jugador
    */
	Map &getHomeInterior();

	/*
    * Devuelve el mapa del pueblo
    */
	Map &getTown();

	/*
    * Devuelve el mapa de la caverna del nivel indicado
    */
	Map &getCavernLevel(int level);

	// validar que el mundo esté completo.

	// guardar y cargar el mundo
};

#endif // EDITOR_WORLD_H
