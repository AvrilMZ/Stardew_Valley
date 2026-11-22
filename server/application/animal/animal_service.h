//
// Casos de uso de los animales de granja.
//

#ifndef STARDEW_VALLEY_ANIMAL_SERVICE_H
#define STARDEW_VALLEY_ANIMAL_SERVICE_H

#include <chrono>
#include <cstdint>
#include <random>
#include <unordered_map>
#include <vector>

#include "server/application/animal/animal_registry.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/animal/animal.h"
#include "server/domain/config/game_config.h"
#include "server/domain/world/world.h"

namespace application::animal
{
/**
 * @brief Resultado de intentar agregar animales a una granja.
 */
struct AnimalGrantResult {
	std::uint16_t granted{ 0 };
	std::uint16_t rejected{ 0 };
};

/**
 * @brief Aviso diario de producción de una especie para un jugador.
 */
struct AnimalDayNotice {
	core::PlayerId player_id{};
	core::AnimalId animal_id{};
	core::ItemId product_id{};
	bool requires_interaction{ false };

	/**
	 * @brief Animales de interacción que quedaron listos para ordeñar.
	 */
	std::uint32_t ready_count{ 0 };

	/**
	 * @brief Productos automáticos entregados al inventario.
	 */
	std::uint32_t produced_count{ 0 };

	/**
	 * @brief Productos automáticos que no entraron al inventario.
	 */
	std::uint32_t pending_count{ 0 };
};

/**
 * @brief Resultado de ordeñar los animales listos de un jugador.
 */
struct MilkResult {
	core::ItemId product_id{};
	std::uint16_t collected{ 0 };

	/**
	 * @brief Animales listos que no pudieron ordeñarse por falta de espacio.
	 */
	std::uint16_t pending_ready{ 0 };
};

/**
 * @brief Administra los animales que viven en la granja de cada jugador.
 *
 * Cada jugador tiene su propia colección de animales. La compra en el mercado
 * y las recompensas del centro comunitario crean instancias acá en vez de
 * guardar items en el inventario. El servicio también avanza la producción al
 * comenzar un día y entrega los huevos automáticamente.
 */
class AnimalService final {
    public:
	AnimalService(player::PlayerManager &players,
		      domain::world::World &world,
		      const item::ItemRegistry &items,
		      const AnimalRegistry &registry,
		      const domain::config::GameConfig *config = nullptr);

	/**
	 * @brief Agrega animales a la granja respetando el tope configurado.
	 *
	 * @return Cantidad agregada y cantidad rechazada por alcanzar el tope.
	 */
	[[nodiscard]] AnimalGrantResult add(core::PlayerId player_id,
					    const core::AnimalId &animal_id,
					    std::uint16_t quantity = 1);

	/**
	 * @brief Retira animales de la granja de un jugador.
	 *
	 * @return Cantidad realmente retirada.
	 */
	[[nodiscard]] std::uint16_t remove(core::PlayerId player_id,
					   const core::AnimalId &animal_id,
					   std::uint16_t quantity = 1);

	/**
	 * @brief Cuenta los animales de una especie que posee un jugador.
	 */
	[[nodiscard]] std::uint16_t
	count(core::PlayerId player_id,
	      const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Tope de animales de una especie por granja.
	 *
	 * @return El tope configurado, o 0 si la especie no existe.
	 */
	[[nodiscard]] std::uint16_t
	capacity(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Indica si la especie está declarada en el registro.
	 */
	[[nodiscard]] bool
	defines(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Avanza un día la producción de todos los animales.
	 *
	 * Los productos automáticos se intentan entregar al inventario de su
	 * dueño. Si no hay espacio, quedan pendientes para el día siguiente.
	 *
	 * @return Avisos de producción agrupados por jugador y especie.
	 */
	[[nodiscard]] std::vector<AnimalDayNotice> advance_day();

	/**
	 * @brief Ordeña todos los animales listos de un jugador.
	 *
	 * @return Cantidad recolectada y animales que quedaron pendientes por
	 * falta de espacio en el inventario.
	 */
	[[nodiscard]] MilkResult milk_ready(core::PlayerId player_id);

	/**
	 * @brief Indica si el jugador tiene animales listos para ordeñar.
	 */
	[[nodiscard]] bool
	has_ready_animals(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Actualiza el movimiento (divague) de los animales.
	 *
	 * Sólo tiene efecto si el servicio fue construido con un mundo.
	 */
	void update(std::chrono::duration<double> dt);

	/**
	 * @brief Actualiza el movimiento (divague) usando el mundo indicado.
	 */
	void update(domain::world::World &world,
		    std::chrono::duration<double> dt);

	/**
	 * @brief Ordeña/cuida a todos los animales listos de todos los jugadores.
	 */
	void care_all();

	/**
	 * @brief Acceso de sólo lectura a los animales de un jugador.
	 */
	[[nodiscard]] const std::vector<domain::animal::Animal> &
	animals(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Obtiene los animales ubicados en un mapa, de todos los dueños.
	 *
	 * Incluye los animales de jugadores desconectados (siguen en la granja).
	 *
	 * @param map_id Identificador del mapa.
	 * @return Vector de punteros constantes a los animales del mapa.
	 */
	[[nodiscard]] std::vector<const domain::animal::Animal *>
	in_map(core::MapId map_id) const;

	AnimalService(const AnimalService &) = delete;
	AnimalService &operator=(const AnimalService &) = delete;

    private:
	struct FarmSpawnCandidate {
		const domain::world::Map *map{};
		math::Coordinate coord;
	};

	player::PlayerManager &players_;
	domain::world::World *world_{ nullptr };
	const item::ItemRegistry &items_;
	const AnimalRegistry &registry_;
	const domain::config::GameConfig *config_{ nullptr };
	std::mt19937 rng_;
	std::unordered_map<core::PlayerId, std::vector<domain::animal::Animal> >
		animals_;

	bool can_grant(core::PlayerId player_id, std::uint16_t quantity) const;

	std::uint16_t available_capacity(core::PlayerId player_id,
					 const core::AnimalId &animal_id) const;

	std::vector<FarmSpawnCandidate> collect_farm_spawn_candidates() const;

	void assign_random_position(
		domain::animal::Animal &animal,
		const std::vector<FarmSpawnCandidate> &candidates);

	std::vector<AnimalDayNotice>
	build_day_notices(core::PlayerId player_id,
			  domain::player::Player &player,
			  std::vector<domain::animal::Animal> &owned) const;

	std::uint32_t
	deposit_pending_products(domain::player::Player &player,
				 domain::animal::Animal &animal) const;

	domain::world::Map *find_farm_map(domain::world::World &world) const;

	void advance_animal(domain::animal::Animal &animal,
			    domain::world::Map &farm, double seconds);

	bool consume_pause(domain::animal::Animal &animal, double seconds);

	bool try_pause_at_tile_start(domain::animal::Animal &animal);

	bool try_move_one_unit(domain::animal::Animal &animal,
			       domain::world::Map &farm);

	bool is_at_tile_start(const domain::animal::Animal &animal) const;
};
} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_SERVICE_H
