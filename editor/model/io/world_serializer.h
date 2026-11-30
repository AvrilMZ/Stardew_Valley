#ifndef EDITOR_WORLD_SERIALIZER_H_
#define EDITOR_WORLD_SERIALIZER_H_

#include <string>
#include <utility>
#include <toml++/toml.hpp>
#include "sprite_sheet.h"
#include "world.h"

class WorldSerializer {
    private:
	/*
	 * Lee y valida el archivo TOML indicado.
	 */
	static toml::table parse_root(const std::string &path);

	/*
	 * Devuelve el nombre del mundo y la cantidad máxima de jugadores.
	 */
	static std::pair<std::string, int> read_header(const toml::table &root);

	/*
	 * Verifica que estén todos los mapas obligatorios.
	 */
	static void check_maps(const toml::table &root);

	/*
	 * Busca la tabla del interior base, incluida la compatibilidad con versiones viejas.
	 */
	static const toml::table *home_table(const toml::table &root);

	/*
	 * Carga la granja, el pueblo y el interior base.
	 */
	static void load_base_maps(const toml::table &root, World &world,
				   const SpriteSheet &sheet);

	/*
	 * Carga los interiores de las cabañas.
	 */
	static void load_interiors(const toml::table &root, World &world,
				   const SpriteSheet &sheet);

	/*
	 * Carga los diez niveles de caverna.
	 */
	static void load_caverns(const toml::table &root, World &world,
				 const SpriteSheet &sheet);

    public:
	/*
	 * Guardamos un World en un archivo .toml
	 */
	static void save(World &world, const SpriteSheet &sheet,
			 const std::string &path);

	/*
	 * Cargamos un archivo .toml en un World
	 */
	static World load(const std::string &path, const SpriteSheet &sheet);
};

#endif // EDITOR_WORLD_SERIALIZER_H_
