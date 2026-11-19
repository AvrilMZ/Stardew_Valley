#ifndef EDITOR_WORLD_SERIALIZER_H_
#define EDITOR_WORLD_SERIALIZER_H_
#include <string>
#include "world.h"
#include "sprite_sheet.h"

class WorldSerializer {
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
