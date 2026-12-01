#ifndef STARDEW_VALLEY_DUNGEON_TRAP_SERVICE_H
#define STARDEW_VALLEY_DUNGEON_TRAP_SERVICE_H

#include <chrono>
#include <cstddef>
#include <optional>
#include <random>
#include <vector>

#include "common/trap_type.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/world.h"

namespace application::dungeon
{
using ::TrapType;

struct TrapDamageEvent {
	core::TrapId trap_id{};
	core::PlayerId player_id{};
	std::int32_t damage{ 0 };
};

struct Trap {
	core::TrapId id{};
	TrapType type{ TrapType::FloorSpikes };
	domain::world::MapPosition position{};
	core::Direction direction{ core::Direction::South };
	std::int32_t damage{ 0 };
	double activation_seconds{ 0.0 };
	double cooldown_seconds{ 0.0 };
	double timer{ 0.0 };
	bool active{ false };
};

class TrapService final {
    public:
	TrapService(player::PlayerManager &players, domain::world::World &world,
		    const domain::config::GameConfig &config);

	/**
	 * @brief Genera trampas en las zonas de aparición de las cavernas.
	 */
	void spawn_traps();

	/**
	 * @brief Avanza los temporizadores de las trampas activas.
	 *
	 * @param elapsed Tiempo transcurrido desde la actualización anterior.
	 * @return Daños producidos por las trampas que se activaron.
	 */
	std::vector<TrapDamageEvent>
	update(std::chrono::duration<double> elapsed);

	/**
	 * @brief Obtiene todas las trampas registradas.
	 */
	[[nodiscard]] const std::vector<Trap> &get_traps() const noexcept;

	/**
	 * @brief Obtiene la cantidad de trampas registradas.
	 */
	[[nodiscard]] std::size_t count() const noexcept;

	/**
	 * @brief Busca una trampa por su identificador.
	 *
	 * @param id Identificador de la trampa.
	 * @return Trampa encontrada o nullptr.
	 */
	[[nodiscard]] const Trap *find(core::TrapId id) const noexcept;

	/**
	 * @brief Busca la trampa situada en una coordenada.
	 *
	 * @param map_id Identificador del mapa.
	 * @param coordinate Coordenada a inspeccionar.
	 * @return Trampa encontrada o nullptr.
	 */
	[[nodiscard]] const Trap *
	find_at(core::MapId map_id,
		const math::Coordinate &coordinate) const noexcept;

	TrapService(const TrapService &) = delete;
	TrapService &operator=(const TrapService &) = delete;

    private:
	player::PlayerManager &players_;
	domain::world::World &world_;
	const domain::config::GameConfig &config_;
	std::mt19937 rng_;
	std::vector<Trap> traps_;
	core::TrapId next_id_{ 1 };

	/**
	 * @brief Avanza el temporizador de una trampa y dispara sus eventos.
	 *
	 * @param trap Trampa que se actualiza.
	 * @param remaining Tiempo restante del paso.
	 * @param events Lista donde se acumulan los daños.
	 */
	void advance_trap_timeline(Trap &trap, double remaining,
				   std::vector<TrapDamageEvent> &events);

	/**
	 * @brief Registra el evento de activación de una trampa.
	 *
	 * @param trap Trampa que se activó.
	 * @param events Lista donde se acumulan los daños.
	 */
	void on_trap_activated(const Trap &trap,
			       std::vector<TrapDamageEvent> &events);

	/**
	 * @brief Aplica el daño de una trampa al jugador.
	 *
	 * @param trap Trampa activada.
	 * @param player Jugador afectado.
	 * @param events Lista donde se acumulan los daños.
	 */
	void apply_trap_damage(const Trap &trap, domain::player::Player &player,
			       std::vector<TrapDamageEvent> &events) const;

	/**
	 * @brief Genera trampas en un mapa de caverna.
	 *
	 * @param map Mapa donde se generan.
	 */
	void spawn_in_map(const domain::world::Map &map);

	/**
	 * @brief Busca hacia dónde saldría la llama de un lanzallamas.
	 *
	 * La llama sale hacia el primer vecino caminable de la pared.
	 *
	 * @param map Mapa de la pared.
	 * @param wall Coordenada de la pared.
	 * @return Dirección del vecino caminable, o std::nullopt si la pared no
	 * da a ningún piso.
	 */
	[[nodiscard]] std::optional<core::Direction>
	flame_direction(const domain::world::Map &map,
			const math::Coordinate &wall) const;

	/**
	 * @brief Añade una trampa en una coordenada concreta.
	 *
	 * @param map Mapa donde se coloca.
	 * @param coordinate Coordenada de la trampa.
	 * @param type Tipo de trampa.
	 * @param direction Hacia dónde sale la llama (sólo lanzallamas).
	 */
	void add_trap(const domain::world::Map &map,
		      const math::Coordinate &coordinate, TrapType type,
		      core::Direction direction = core::Direction::South);

	static const char *trap_name(TrapType type) noexcept;
	static const domain::config::GameConfig::TrapStats &
	trap_stats(const domain::config::GameConfig &config, TrapType type);
	static bool affects_player(const Trap &trap,
				   const math::Coordinate &coordinate) noexcept;
};
} // namespace application::dungeon

#endif // STARDEW_VALLEY_DUNGEON_TRAP_SERVICE_H
