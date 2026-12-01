#ifndef STARDEW_VALLEY_WORLD_SPAWN_SERVICE_H
#define STARDEW_VALLEY_WORLD_SPAWN_SERVICE_H

#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "server/core/types.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map_position.h"

namespace domain::world
{
/**
 * @brief Coordina cabañas, camas y posiciones de aparición del mundo.
 */
class WorldSpawnService final {
    public:
	WorldSpawnService(const std::unordered_map<core::MapId,
						   std::unique_ptr<Map> > &maps,
			  const std::vector<core::MapId> &map_order);

	/**
	 * @brief Registra o reemplaza el índice derivado de un mapa cargado.
	 *
	 * @param map Mapa que se agregó o reemplazó.
	 */
	void map_added(const Map &map);

	/**
	 * @brief Elimina las asignaciones derivadas de un mapa reemplazado.
	 *
	 * @param map_id Identificador del mapa eliminado o reemplazado.
	 */
	void map_removed(core::MapId map_id);

	/**
	 * @brief Reinicia cabañas, interiores y asignaciones.
	 */
	void clear();

	/**
	 * @brief Asigna una cabaña libre al jugador.
	 *
	 * @param player_id Identificador del jugador.
	 */
	void assign_available_cabin(core::PlayerId player_id);

	/**
	 * @brief Asigna una cama disponible al jugador.
	 *
	 * @param player_id Identificador del jugador.
	 */
	void assign_available_bed(core::PlayerId player_id);

	/**
	 * @brief Busca la cama asignada a un jugador.
	 *
	 * @param player_id Identificador del jugador.
	 * @return Puntero modificable a la cama o nullptr.
	 */
	[[nodiscard]] decoration::Bed *
	find_bed(core::PlayerId player_id) noexcept;

	/**
	 * @brief Calcula la posición de aparición preferida del jugador.
	 *
	 * @param player_id Identificador del jugador.
	 * @return Posición de aparición disponible o std::nullopt.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_spawn(core::PlayerId player_id) const noexcept;

    private:
	struct CabinId {
		core::MapId map_id;
		std::size_t ordinal{};

		friend bool operator==(const CabinId &,
				       const CabinId &) = default;
	};

	struct Cabin {
		CabinId id;
		std::optional<core::MapId> interior_map_id;
	};

	const std::unordered_map<core::MapId, std::unique_ptr<Map> > &maps_;
	const std::vector<core::MapId> &map_order_;
	std::vector<core::MapId> home_map_ids_;
	std::vector<Cabin> cabins_;
	std::unordered_map<core::PlayerId, CabinId> cabin_by_player_;

	/**
	 * @brief Reconstruye cabañas e interiores según el orden de mapas.
	 */
	void refresh_cabins();

	/**
	 * @brief Busca una posición de aparición siguiendo las preferencias.
	 *
	 * @param player_id Identificador del jugador.
	 * @return Posición disponible o std::nullopt.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_spawn_for(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Busca la cabaña asignada a un jugador.
	 *
	 * @return Cabaña asignada o nullptr.
	 */
	[[nodiscard]] const Cabin *
	find_assigned_cabin(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Busca una posición libre junto a la cama del jugador.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_bed_spawn(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Busca una posición libre en el interior de su cabaña.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_cabin_spawn(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Posición libre por defecto en un mapa.
	 */
	[[nodiscard]] std::optional<MapPosition>
	default_spawn(core::MapId map_id) const noexcept;

	/**
	 * @brief Primera posición libre por defecto entre los mapas indicados.
	 */
	[[nodiscard]] std::optional<MapPosition>
	first_default_spawn(const std::vector<core::MapId> &map_ids) const noexcept;

	/**
	 * @brief Reconstruye las cabañas a partir de los mapas cargados.
	 */
	[[nodiscard]] std::vector<Cabin> build_cabins() const;

	/**
	 * @brief Descarta asignaciones cuyas cabañas ya no existen.
	 */
	void remove_missing_assignments() noexcept;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_WORLD_SPAWN_SERVICE_H
