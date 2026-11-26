#ifndef STARDEW_VALLEY_ANIMAL_SERVICE_H
#define STARDEW_VALLEY_ANIMAL_SERVICE_H

#include <chrono>
#include <cstdint>
#include <random>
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
 * @brief Aviso diario de producción de una especie en la granja compartida.
 */
struct AnimalDayNotice {
	core::AnimalId animal_id{};
	core::ItemId product_id{};

	/**
	 * @brief Animales que quedaron listos para recolectar.
	 */
	std::uint32_t ready_count{ 0 };

	/**
	 * @brief Productos esperando recolección.
	 */
	std::uint32_t pending_count{ 0 };
};

/**
 * @brief Resultado de ordeñar los animales listos de la granja.
 */
struct MilkResult {
	core::ItemId product_id{};
	std::uint16_t collected{ 0 };

	/**
	 * @brief Animales que no pudieron recolectarse por completo.
	 */
	std::uint16_t pending_ready{ 0 };
};

/**
 * @brief Administra los animales de la granja compartida de la partida.
 *
 * La compra en el mercado y las recompensas del centro comunitario crean
 * instancias acá en vez de guardar items en el inventario. Todos los jugadores
 * son dueños de la misma granja: cualquiera puede recolectar los productos.
 * El servicio también avanza la producción al comenzar un día.
 */
class AnimalService final {
    public:
	AnimalService(player::PlayerManager &players,
		      domain::world::World &world,
		      const item::ItemRegistry &items,
		      const AnimalRegistry &registry);

	/**
	 * @brief Agrega a la granja un animal guardado, con sus días desde que
	 * produjo y sus productos sin juntar.
	 *
	 * Se ubica en un tile libre de la granja, igual que al comprarlo. Si la
	 * especie no existe o no hay lugar, no se agrega.
	 */
	void restore(const core::AnimalId &species,
		     const domain::animal::AnimalState &state);

	/**
	 * @brief Agrega animales a la granja respetando el tope configurado.
	 *
	 * @param animal_id Especie que se agregará.
	 * @param quantity Cantidad solicitada.
	 * @return Cantidad agregada y cantidad rechazada por alcanzar el tope.
	 */
	[[nodiscard]] AnimalGrantResult add(const core::AnimalId &animal_id,
					    std::uint16_t quantity = 1);

	/**
	 * @brief Retira animales de la granja compartida.
	 *
	 * @param animal_id Especie que se retirará.
	 * @param quantity Cantidad máxima a retirar.
	 * @return Cantidad realmente retirada.
	 */
	[[nodiscard]] std::uint16_t remove(const core::AnimalId &animal_id,
					   std::uint16_t quantity = 1);

	/**
	 * @brief Cuenta los animales de una especie en la granja.
	 *
	 * @param animal_id Especie que se contará.
	 * @return Cantidad de animales de esa especie.
	 */
	[[nodiscard]] std::uint16_t
	count(const core::AnimalId &animal_id) const noexcept;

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
	 * @return Avisos de producción agrupados por especie.
	 */
	[[nodiscard]] std::vector<AnimalDayNotice> advance_day();

	/**
	 * @brief Ordeña todos los animales listos de la granja.
	 *
	 * @param player Jugador que recibe los productos en su inventario.
	 * @return Cantidad recolectada y animales pendientes por falta de espacio
	 * o por productos no registrados.
	 */
	[[nodiscard]] MilkResult milk_ready(domain::player::Player &player);

	/**
	 * @brief Recolecta el producto del animal ubicado en un tile concreto.
	 *
	 * @param map_id Mapa donde se hizo el clic.
	 * @param coordinate Tile del animal clickeado.
	 * @param player Jugador que recibe el producto en su inventario.
	 * @return Producto recolectado, vacío si no había un animal listo allí.
	 */
	[[nodiscard]] MilkResult milk_at(core::MapId map_id,
					 const math::Coordinate &coordinate,
					 domain::player::Player &player);

	/**
	 * @brief Indica si hay animales listos para ordeñar en la granja.
	 *
	 * @return true si al menos un animal está listo.
	 */
	[[nodiscard]] bool has_ready_animals() const noexcept;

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
	 * @brief Ordeña/cuida a todos los animales listos de la granja.
	 */
	void care_all();

	/** @brief Acceso de sólo lectura a los animales de la granja. */
	[[nodiscard]] const std::vector<domain::animal::Animal> &
	animals() const noexcept;

	/**
	 * @brief Obtiene los animales ubicados en un mapa.
	 *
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
	std::mt19937 rng_;
	AnimalMovementService movement_;
	std::vector<domain::animal::Animal> animals_;

	/**
	 * @brief Limita una cantidad al rango representable por uint16_t.
	 *
	 * @pre quantity es una cantidad no negativa.
	 * @param quantity Cantidad que se limitará.
	 * @return Cantidad limitada al máximo representable.
	 */
	std::uint16_t clamp_quantity(std::uint32_t quantity) const noexcept;

	/**
	 * @brief Ordeña un animal y acumula el resultado de la recolección.
	 *
	 * @param player Jugador que recibe el producto.
	 * @param animal Animal listo para ordeñar.
	 * @param result Resultado que se va completando.
	 */
	void milk_animal(domain::player::Player &player,
			 domain::animal::Animal &animal,
			 MilkResult &result) const;

	/**
	 * @brief Comprueba si una solicitud puede iniciar una concesión.
	 *
	 * @param quantity Cantidad solicitada.
	 * @return true si la cantidad es positiva.
	 */
	bool can_grant(std::uint16_t quantity) const noexcept;

	/**
	 * @brief Calcula el espacio restante para una especie en la granja.
	 *
	 * @param animal_id Especie cuyo espacio se calcula.
	 * @return Capacidad restante de la especie.
	 */
	std::uint16_t available_capacity(const core::AnimalId &animal_id) const;

	/**
	 * @brief Reúne casillas transitables y libres del primer mapa de granja.
	 *
	 * Se descartan portales y casillas ocupadas por jugadores, animales ya
	 * creados o cualquier entidad registrada en la colisión dinámica.
	 *
	 * @return Candidatos de aparición; vacío si no hay mapa o casillas libres.
	 */
	std::vector<FarmSpawnCandidate> collect_farm_spawn_candidates() const;

	/**
	 * @brief Comprueba si una posición ya está ocupada por otra entidad.
	 *
	 * @param position Posición a comprobar.
	 * @return true si hay un jugador, animal o entidad dinámica en esa casilla.
	 */
	[[nodiscard]] bool
	is_position_occupied(const domain::world::MapPosition &position) const;

	/**
	 * @brief Asigna una posición aleatoria de aparición al animal.
	 *
	 * La casilla elegida se quita de la lista para que otro animal de la
	 * misma tanda no aparezca superpuesto.
	 *
	 * @param animal Animal al que se asignará posición.
	 * @param candidates Posiciones válidas de aparición (se modifica).
	 */
	void
	assign_random_position(domain::animal::Animal &animal,
			       std::vector<FarmSpawnCandidate> &candidates);

	/**
	 * @brief Construye avisos diarios agrupados por especie.
	 *
	 * @param owned Animales de la granja, actualizados al día actual.
	 * @return Avisos de producción que requieren atención.
	 */
	std::vector<AnimalDayNotice> build_day_notices(
		const std::vector<domain::animal::Animal> &owned) const;
};
} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_SERVICE_H
