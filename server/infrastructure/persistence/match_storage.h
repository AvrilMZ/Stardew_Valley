#ifndef MATCH_STORAGE_H
#define MATCH_STORAGE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <toml++/toml.hpp>
#include <unordered_map>
#include <vector>

#include "common/math/coordinate.h"
#include "common/customization/appearance.h"
#include "common/customization/character.h"
#include "server/core/types.h"
#include "server/domain/animal/animal.h"
#include "server/domain/community/community_center.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/farming/crop.h"
#include "server/domain/inventory/inventory.h"
#include "server/domain/player/player.h"
#include "server/domain/world/world.h"

namespace infrastructure::persistence
{

struct SaveError : public std::runtime_error {
	explicit SaveError(const std::string &match_id)
		: std::runtime_error("No se pudo guardar la partida " +
				     match_id)
	{
	}
};

struct SavedSlot {
	std::size_t slot;
	domain::inventory::InventorySlot content;
};

struct SavedPlayer {
	std::string username;
	core::PlayerId id;
	Customization::Character character;
	std::int32_t gold;
	domain::player::Vitals vitals;
	std::vector<SavedSlot> inventory;
};

/**
 * @brief Cultivo guardado: su id para buscar la definición en
 * el CropRegistry y el estado que cambió durante el juego.
 */
struct SavedCrop {
	std::string id;
	domain::farming::CropState state;
};

/**
 * @brief Tile labrado guardado, con su cultivo si tiene uno.
 */
struct SavedTile {
	core::MapId map;
	math::Coordinate position;
	std::optional<SavedCrop> crop;
};

/**
 * @brief Decoración colocada guardada.
 *
 * Si la decoración no es un cofre, `inventory` queda vacío.
 */
struct SavedDecoration {
	core::MapId map;
	math::Coordinate position;
	core::ItemId type;
	std::vector<SavedSlot> inventory;
};

/**
 * @brief Animal guardado: su especie, para buscar la definición
 * en el AnimalRegistry, y sus contadores de producción.
 */
struct SavedAnimal {
	core::AnimalId species;
	domain::animal::AnimalState state;
};

/**
 * @brief Set del centro comunitario guardado: su id, para buscarlo
 * su definición en la config, y su progreso.
 */
struct SavedSet {
	std::string id;
	domain::community::SetProgress progress;
};

struct SavedMatch {
	core::MatchId id;
	std::string name;
	std::string world;
	std::uint32_t day;
	std::vector<SavedPlayer> players;
	std::vector<SavedTile> tiles;
	std::vector<SavedDecoration> decorations;
	std::vector<SavedAnimal> animals;
	std::vector<SavedSet> community_sets;
};

class MatchStorage {
    private:
	const std::string saves_dir;

	/**
	 * @brief Agrega a `root` la sección [match] con los datos generales de
	 * la partida.
	 */
	void write_match(toml::table &root, const core::MatchId &match_id,
			 const std::string &match_name,
			 const std::string &world_name,
			 std::uint32_t day) const;

	/**
	 * @brief Agrega a `root` la lista `players` con los datos vinculados a
	 * cada jugador de la partida (conectados y desconectados).
	 * 
	 * Por cada jugador se crea una tabla con su username, su id y nombre
	 * dentro de la partida, apariencia, oro, vitals e inventario.
	 * 
	 * Se utiliza table.is_inline(true) para que todos los datos de un mismo
	 * jugador se guarden en una misma línea del toml, para reducir el peso
	 * del archivo.
	 */
	void write_players(toml::table &root,
			   const std::unordered_map<core::PlayerId, std::string>
				   &usernames,
			   domain::world::World &world) const;

	/**
	 * @brief Construye la tabla con la apariencia del personaje.
	 */
	toml::table
	write_appearance(const Customization::Appearance &appearance) const;

	/**
	 * @brief Construye la tabla con la vida y energía (actuales y máximas)
	 * del jugador.
	 */
	toml::table write_vitals(const domain::player::Player &player) const;

	/**
	 * @brief Construye la lista de slots ocupados del inventario.
	 *
	 * Los slots vacíos no se guardan para reducir el peso del archivo; cada
	 * slot guardado incluye su índice para restaurarlo en la misma posición.
	 */
	toml::array
	write_inventory(const domain::inventory::Inventory &inventory) const;

	/**
	 * @brief Agrega a `root` la lista `tiles` con los tiles labrados de
	 * todos los mapas del mundo.
	 *
	 * Solo se guardan los tiles que cambiaron durante el juego (labrados);
	 * el resto del mapa se vuelve a leer del archivo del mundo. Cada tile
	 * guarda su mapa, su posición y, si tiene, su cultivo.
	 *
	 * Se utiliza table.is_inline(true) para que cada tile ocupe una línea.
	 */
	void write_tiles(toml::table &root,
			 const domain::world::World &world) const;

	/**
	 * @brief Construye la tabla con el estado de un cultivo: su id y sus
	 * contadores de crecimiento, riego y cosecha.
	 */
	toml::table write_crop(const domain::farming::Crop &crop) const;

	/**
	 * @brief Agrega a `root` la lista `decorations` con los objetos
	 * colocados en todos los mapas del mundo.
	 *
	 * Cada decoración guarda su mapa, su tipo y su posición. Si es un
	 * cofre, guarda también su inventario.
	 *
	 * Las camas no se guardan: las crea el mapa del mundo al cargarlo, y
	 * guardarlas las duplicaría.
	 *
	 * Se utiliza table.is_inline(true) para que cada decoración ocupe una
	 * línea.
	 */
	void write_decorations(toml::table &root,
			       const domain::world::World &world) const;

	/**
	 * @brief Agrega a `root` la lista `animals` con los animales de la
	 * granja.
	 *
	 * De cada animal se guarda su especie y sus contadores de producción.
	 * La posición no se guarda: al cargar, cada animal aparece en un lugar
	 * libre de la granja.
	 *
	 * Se utiliza table.is_inline(true) para que cada animal ocupe una línea.
	 */
	void
	write_animals(toml::table &root,
		      const std::vector<domain::animal::Animal> &animals) const;

	/**
	 * @brief Agrega a `root` la lista `community_sets` con el progreso de
	 * cada set del centro comunitario.
	 *
	 * De cada set se guarda su id, si está completo y si ya se cobró la
	 * recompensa; de cada requisito, su progreso y si está completo.
	 * Lo fijo (nombres, objetivos) se vuelve a leer de la config.
	 *
	 * Se utiliza table.is_inline(true) para que cada set ocupe una línea.
	 */
	void write_community(
		toml::table &root,
		const std::vector<domain::community::SetStatus> &sets) const;

	/**
	 * @brief Lee de `root` la sección [match] y completa los datos generales
	 * de la partida en `saved`.
	 */
	void read_match(const toml::table &root, SavedMatch &saved) const;

	/**
	 * @brief Lee de `root` la lista `players` y completa los datos generales
	 * de cada jugador en `saved`.
	 * 
	 * `players` es una lista de tablas. Cada tabla corresponde a un jugador.
	 * Se recorre cada elemento/tabla de la lista para leer sus datos.
	 */
	void read_players(const toml::table &root, SavedMatch &saved) const;

	/**
	 * @brief Lee los datos de `appearance`, tabla interna de `player_table`,
	 * la cual está asociada a un jugador en particular.
	 * 
	 * @return Appearance
	 */
	Customization::Appearance
	read_appearance(const toml::table &player_table) const;

	/**
	 * @brief Lee los datos de `vitals`, tabla interna de `player_table`, la
	 * cual está asociada a un jugador en particular.
	 * 
	 * @return Vitals
	 */
	domain::player::Vitals
	read_vitals(const toml::table &player_table) const;

	/**
	 * @brief Recorre cada slot/tabla de la lista `inventory` de `player_table`,
	 * la cual está asociada a un jugador en particular.
	 * 
	 * @return Vector de SavedSlot
	 */
	std::vector<SavedSlot>
	read_inventory(const toml::table &player_table) const;

	/**
	 * @brief Lee de `root` la lista `tiles` y completa los tiles labrados
	 * de la partida en `saved`.
	 *
	 * `tiles` es una lista de tablas. Cada tabla corresponde a un tile
	 * labrado; si tiene la sub-tabla `crop`, también se lee su cultivo.
	 */
	void read_tiles(const toml::table &root, SavedMatch &saved) const;

	/**
	 * @brief Lee la tabla de un cultivo: su id y su estado.
	 */
	SavedCrop read_crop(const toml::table &crop_table) const;

	/**
	 * @brief Lee de `root` la lista `decorations` y completa las
	 * decoraciones colocadas de la partida en `saved`.
	 *
	 * `decorations` es una lista de tablas. Cada tabla corresponde a una
	 * decoración; si tiene la lista `inventory` (cofres), también se lee su
	 * contenido con read_inventory.
	 */
	void read_decorations(const toml::table &root, SavedMatch &saved) const;

	/**
	 * @brief Lee de `root` la lista `animals` y completa los animales de la
	 * granja en `saved`.
	 */
	void read_animals(const toml::table &root, SavedMatch &saved) const;

	/**
	 * @brief Lee de `root` la lista `community_sets` y completa el progreso
	 * de cada set del centro comunitario en `saved`.
	 */
	void read_community(const toml::table &root, SavedMatch &saved) const;

	/**
	 * @brief Lee un archivo de guardado y construye la partida persistida
	 * a partir de sus secciones.
	 *
	 * @throws toml::parse_error si el archivo no es un TOML válido.
	 */
	SavedMatch load_file(const std::string &path) const;

    public:
	explicit MatchStorage(const std::string &saves_dir);

	/**
     * @brief Guarda en un .toml dentro de `saves_dir` la información asociada
     * a una partida.
     * 
     * Se utiliza std::filesystem::create_directories para crear el directorio
     * de ruta `saves_dir` en caso de que no exista. Si existe, no hace nada.
     * 
     * Primero crea un archivo temporal en el que se vuelca todo el contenido.
     * Luego, si la escritura concluyó correctamente se renombra el archivo sin
     * .tmp. Si falla, el archivo temporal queda en el directorio pero en el
     * próximo guardado se vacía y reusa.
     * 
     * @throws SaveError si hubo un error al escribir el archivo.
     */
	void
	save(const core::MatchId &match_id, const std::string &match_name,
	     const std::string &world_name, std::uint32_t day,
	     const std::unordered_map<core::PlayerId, std::string> &usernames,
	     domain::world::World &world,
	     const std::vector<domain::animal::Animal> &animals,
	     const std::vector<domain::community::SetStatus> &sets);
	/**
	 * @brief Carga todas las partidas persistidas en `saves_dir`.
	 *
	 * Si el directorio no existe, devuelve un vector vacío. Sólo se leen los
	 * archivos .toml, por lo que se ignoran los temporales que hayan quedado
	 * de un guardado fallido. Los archivos inválidos se ignoran con un aviso
	 * por std::cerr.
	 */
	std::vector<SavedMatch> load_all() const;
};

} // namespace infrastructure::persistence

#endif // MATCH_STORAGE_H
