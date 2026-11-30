#ifndef EDITOR_WORLD_H
#define EDITOR_WORLD_H
#pragma once
#include "map.h"
#include "utils.h"
#include <string>
#include <vector>
#include <utility>
#include <optional>

class World {
    private:
	std::string name;
	Map farm;
	Map town;
	Map home_interior;
	std::vector<Map> home_interiors;
	std::vector<Map> cavern_levels;

	/*
	 * Verifica que el pueblo tenga todos los NPCs obligatorios
	 */
	bool has_all_npcs() const;

	/*
	 * Configuramos las conexiones entre la granja y el pueblo
	 */
	void configure_farm_town_portals();

	/*
	 * Configuramos las conexiones entre los mapas interiores y la granja
	 */
	void configure_cabin_portals();

	/*
	 * Configuramos las conexiones entre la granja y el inicio de las cavernas
	 */
	void configure_farm_cavern_portals();

	/*
	 * Configuramos los niveles de las cavernas
	 */
	void configure_caverns_levels_portals();

	/*
	 * Configuramos las zonas de los spawn de la caverna dada
	 */
	void configure_cavern_spawn_zones(int level);

	/*
	 * Recalcula las flags de spawn de todos los niveles de caverna
	 */
	void configure_spawn_flags();

	/*
	 * Obtenemos los portales de escotilla y escaleras de ese nivel
	 */
	std::pair<std::optional<MapPortal>, std::optional<MapPortal> >
	get_cavern_portals(int level) const;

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
	 * Setea el nombre del mundo
	 */
	void set_name(const std::string &new_name);

	/*
	 * Devuelve el nombre del mundo
	 */
	const std::string &get_name() const;

	/*
	 * Devuelve el mapa de la granja
	 */
	Map &get_farm();

	/*
	 * Devuelve el mapa del interior de la cabaña del jugador
	 */
	Map &get_home_interior_template();

	/*
	 * Devuelve la cantidad de interiores
	 */
	int get_home_interior_count() const;

	/*
	 * Devuelve el interior correspondiente a una cabaña
	 */
	Map &get_home_interior(int cabin_index);

	/*
	 * Devuelve el mapa del pueblo
	 */
	Map &get_town();

	/*
	 * Devuelve el mapa de la caverna del nivel indicado
	 */
	Map &get_cavern_level(int level);

	/*
	 * Obtiene la cantidad de niveles
	 */
	int get_count_cavern_levels() const;

	/*
	 * Obtiene la cantidad máxima de jugadores que pueden entrar al mundo
	 */
	int get_max_players() const;

	/*
	 * Configura las conexiones entre los mapas del mundo.
	 */
	void configure_portals();

	/*
	 * Genera los interiores según las cabañas existentes
	 */
	void generate_home_interiors();

	/*
	 * Genera los niveles de las cavernas
	 */
	void generate_cavern_levels();

	/*
	 * Valida el mundo creado
	 */
	bool validate(std::string &error) const;

    private:
	/*
	 * Verifica que el pueblo tenga todos los NPCs obligatorios.
	 */
	bool validate_town(std::string &error) const;

	/*
	 * Verifica la cantidad y ubicación de las cabañas.
	 */
	bool validate_farm(std::string &error) const;

	/*
	 * Verifica que el interior de la cabaña tenga salida.
	 */
	bool validate_home(std::string &error) const;

	/*
	 * Verifica la configuración de todos los niveles de caverna.
	 */
	bool validate_caverns(std::string &error) const;

	/*
	 * Verifica un nivel de caverna individual.
	 */
	bool validate_cavern_level(int index, const Map &level, int count,
				   std::string &error) const;
};

#endif // EDITOR_WORLD_H
