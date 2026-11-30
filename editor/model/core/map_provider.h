#ifndef EDITOR_MAP_PROVIDER_H_
#define EDITOR_MAP_PROVIDER_H_

#include "map.h"
#include "utils.h"
#include "world.h"

/*
 * Conoce la zona activa y entrega el mapa que se está editando.
 */
class MapProvider {
    private:
	World &world;
	MapType zone = MapType::Farm;
	int cavern_level = 1;

    public:
	/*
	 * Crea el proveedor asociado a un mundo.
	 */
	explicit MapProvider(World &world);

	/*
	 * Cambia la zona activa del editor.
	 */
	void set_zone(MapType new_zone);

	/*
	 * Cambia el nivel de caverna seleccionado.
	 */
	void set_cavern_level(int level);

	/*
	 * Devuelve la zona activa.
	 */
	MapType get_zone() const;

	/*
	 * Devuelve el mapa que corresponde a la zona y nivel actuales.
	 */
	Map &current();
};

#endif // EDITOR_MAP_PROVIDER_H_
