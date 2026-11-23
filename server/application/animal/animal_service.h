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
#include "server/application/animal/animal_movement_service.h"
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
	 * @pre player_id identifica a un jugador existente y quantity es mayor
	 * que cero para que se agreguen instancias.
	 * @param player_id Dueño de los animales.
	 * @param animal_id Especie que se agregará.
	 * @param quantity Cantidad solicitada.
	 * @return Cantidad agregada y cantidad rechazada por alcanzar el tope o
	 * por datos inválidos.
	 */
	[[nodiscard]] AnimalGrantResult add(core::PlayerId player_id,
					    const core::AnimalId &animal_id,
					    std::uint16_t quantity = 1);

	/**
	 * @brief Retira animales de la granja de un jugador.
	 *
	 * @param player_id Dueño de los animales.
	 * @param animal_id Especie que se retirará.
	 * @param quantity Cantidad máxima a retirar.
	 * @return Cantidad realmente retirada.
	 */
	[[nodiscard]] std::uint16_t remove(core::PlayerId player_id,
					   const core::AnimalId &animal_id,
					   std::uint16_t quantity = 1);

	/**
	 * @brief Cuenta los animales de una especie que posee un jugador.
	 *
	 * @param player_id Dueño de los animales.
	 * @param animal_id Especie que se contará.
	 * @return Cantidad de animales de esa especie.
	 */
	[[nodiscard]] std::uint16_t
	count(core::PlayerId player_id,
	      const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Obtiene el tope de animales de una especie por granja.
	 *
	 * @param animal_id Especie cuyo límite se consulta.
	 * @return Tope configurado, o 0 si la especie no existe.
	 */
	[[nodiscard]] std::uint16_t
	capacity(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Indica si la especie está declarada en el registro.
	 *
	 * @param animal_id Especie que se consulta.
	 * @return true si la especie está declarada.
	 */
	[[nodiscard]] bool
	defines(const core::AnimalId &animal_id) const noexcept;

	/**
	 * @brief Avanza un día la producción de todos los animales.
	 * @pre Los jugadores y el registro de ítems permanecen válidos.
	 * @return Avisos de producción agrupados por jugador y especie.
	 */
	[[nodiscard]] std::vector<AnimalDayNotice> advance_day();

	/**
	 * @brief Ordeña todos los animales listos de un jugador.
	 *
	 * @param player_id Dueño de los animales que se ordeñarán.
	 * @return Cantidad recolectada y animales pendientes por falta de espacio
	 * o por productos no registrados.
	 */
	[[nodiscard]] MilkResult milk_ready(core::PlayerId player_id);

	/**
	 * @brief Indica si el jugador tiene animales listos para ordeñar.
	 *
	 * @param player_id Dueño de los animales.
	 * @return true si al menos un animal está listo.
	 */
	[[nodiscard]] bool
	has_ready_animals(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Actualiza el movimiento (divague) de todos los animales.
	 *
	 * @param dt Tiempo transcurrido desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

	/**
	 * @brief Actualiza el movimiento usando el mundo indicado.
	 *
	 * @param world Mundo que contiene el mapa de granja.
	 * @param dt Tiempo transcurrido desde la actualización anterior.
	 */
	void update(domain::world::World &world,
		    std::chrono::duration<double> dt);

	/**
	 * @brief Ordeña/cuida a todos los animales listos de los jugadores.
	 */
	void care_all();

	/**
	 * @brief Acceso de sólo lectura a los animales de un jugador.
	 *
	 * @param player_id Dueño de los animales.
	 * @return Colección del jugador o una colección vacía si no tiene.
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
	AnimalMovementService movement_;
	std::unordered_map<core::PlayerId, std::vector<domain::animal::Animal> >
		animals_;

	/**
	 * @brief Limita una cantidad al rango representable por uint16_t.
	 *
	 * @pre quantity es una cantidad no negativa.
	 * @param quantity Cantidad que se limitará.
	 * @return Cantidad limitada al máximo representable.
	 */
	std::uint16_t clamp_quantity(std::uint32_t quantity) const noexcept;

	/**
	 * @brief Comprueba si una solicitud puede iniciar una concesión.
	 *
	 * @param player_id Jugador que recibirá los animales.
	 * @param quantity Cantidad solicitada.
	 * @return true si la cantidad es positiva y el jugador existe.
	 */
	bool can_grant(core::PlayerId player_id, std::uint16_t quantity) const;

	/**
	 * @brief Calcula el espacio restante para una especie en la granja.
	 *
	 * @param player_id Dueño de la granja.
	 * @param animal_id Especie cuyo espacio se calcula.
	 * @return Capacidad restante de la especie.
	 */
	std::uint16_t available_capacity(core::PlayerId player_id,
					 const core::AnimalId &animal_id) const;

	/**
	 * @brief Reúne casillas transitables del primer mapa de granja disponible.
	 *
	 * @return Candidatos de aparición; vacío si no hay mapa o casillas válidas.
	 */
	std::vector<FarmSpawnCandidate> collect_farm_spawn_candidates() const;

	/**
	 * @brief Asigna una posición aleatoria de aparición al animal.
	 *
	 * @param animal Animal al que se asignará posición.
	 * @param candidates Posiciones válidas de aparición.
	 */
	void assign_random_position(
		domain::animal::Animal &animal,
		const std::vector<FarmSpawnCandidate> &candidates);

	/**
	 * @brief Construye avisos diarios agrupados por especie.
	 *
	 * @param player_id Identificador del dueño.
	 * @param player Jugador que recibe la producción.
	 * @param owned Animales del jugador, actualizados al día actual.
	 * @return Avisos de producción e interacción que requieren atención.
	 */
	std::vector<AnimalDayNotice>
	build_day_notices(core::PlayerId player_id,
			  domain::player::Player &player,
			  std::vector<domain::animal::Animal> &owned) const;

	/**
	 * @brief Deposita en el inventario los productos pendientes de un animal.
	 *
	 * @param player Dueño que recibe los productos.
	 * @param animal Animal del que se depositan productos.
	 * @return Cantidad efectivamente agregada al inventario.
	 */
	std::uint32_t
	deposit_pending_products(domain::player::Player &player,
				 domain::animal::Animal &animal) const;
};
} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_SERVICE_H
