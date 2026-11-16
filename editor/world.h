#ifndef EDITOR_WORLD_H_
#define EDITOR_WORLD_H_
#pragma once
#include "map.h"
#include <string>
#include <vector>
#include <utility>

#define MAP_WIDTH 35
#define MAP_HEIGHT 30
#define HOME_INTERIOR_WIDTH 25
#define HOME_INTERIOR_HEIGTH 20

class World {
    private:
	std::string name;
	Map farm;
	Map town;
	Map homeInterior;
	std::vector<Map> homeInteriors;
	Map cavernTemplate;
	std::vector<Map> cavernLevels;

	/*
	* Configuramos las conexiones entre la granja y el pueblo
	*/
	void configureFarmTownPortals();

	/*
	* Configuramos las conexiones entre los mapas interiores y la granja
	*/
	void configureCabinPortals();

	/*
	* Configuramos las conexiones entre la granja y el inicio de las cavernas
	*/
	void configureFarmCavernPortals();

	/*
	* Configuramos los niveles de las cavernas
	*/
	void configureCavernsLevelsPortals();

	/*
	* Configuramos las zonas de los spawn de la caverna dada
	*/
	void configureCavernSpawnZones(int level);

    public:
	/*
    * Creamos el mundo del juego con el nombre 'name'
    */
	explicit World(const std::string &name);

	/*
	* Intercambia la información de un mundo por otro
	*/
	void swap(World &other) noexcept;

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
	Map &getHomeInteriorTemplate();

	/*
	* Devuelve la cantidad de interiores
	*/
	int getHomeInteriorCount() const;

	/*
	* Devuelve el interior correspondiente a una cabaña
	*/
	Map &getHomeInterior(int cabinIndex);

	/*
    * Devuelve el mapa del pueblo
    */
	Map &getTown();

	/*
	* Devuelve el mapa plantilla de las cavernas
	*/
	Map &getCavernTemplate();

	/*
    * Devuelve el mapa de la caverna del nivel indicado
    */
	Map &getCavernLevel(int level);

	/*
	* Obtiene la cantidad de niveles
	*/
	int getCountCavernLevels() const;

	/*
	* Obtiene la cantidad máxima de jugadores que pueden entrar al mundo
	*/
	int getMaxPlayers() const;

	/*
    * Configura las conexiones entre los mapas del mundo.
    */
	void configurePortals();

	/*
	* Genera los interiores según las cabañas existentes
	*/
	void generateHomeInteriors();

	/*
	* Genera los niveles de las cavernas
	*/
	void generateCavernLevels();

	/*
	* Verifica que el pueblo tenga todos los NPCs obligatorios
	*/
	bool hasAllNPCs() const;
};

#endif // EDITOR_WORLD_H
