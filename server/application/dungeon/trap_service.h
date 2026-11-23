//
// Trampas de las mazmorras (pinches y lanzallamas).
//

#ifndef STARDEW_VALLEY_DUNGEON_TRAP_SERVICE_H
#define STARDEW_VALLEY_DUNGEON_TRAP_SERVICE_H

#include <chrono>
#include <cstddef>
#include <cstdint>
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
	std::int32_t damage{ 0 };
	double activation_seconds{ 0.0 };
	double cooldown_seconds{ 0.0 };
	double timer{ 0.0 };
	bool active{ false };
};

class TrapService final {
    public:
	TrapService(player::PlayerManager &players, domain::world::World &world,
		    const domain::config::GameConfig *config = nullptr);

	void spawn_traps();

	std::vector<TrapDamageEvent>
	update(std::chrono::duration<double> elapsed);

	[[nodiscard]] const std::vector<Trap> &get_traps() const noexcept;

	[[nodiscard]] std::size_t count() const noexcept;

	[[nodiscard]] const Trap *find(core::TrapId id) const noexcept;

	[[nodiscard]] const Trap *
	find_at(core::MapId map_id,
		const math::Coordinate &coordinate) const noexcept;

	TrapService(const TrapService &) = delete;
	TrapService &operator=(const TrapService &) = delete;

    private:
	player::PlayerManager &players_;
	domain::world::World &world_;
	domain::config::GameConfig config_;
	std::mt19937 rng_;
	std::vector<Trap> traps_;
	core::TrapId next_id_{ 1 };

	void advance_trap_timeline(Trap &trap, double remaining,
				   std::vector<TrapDamageEvent> &events);

	void on_trap_activated(const Trap &trap,
			       std::vector<TrapDamageEvent> &events);

	void apply_trap_damage(const Trap &trap, domain::player::Player &player,
			       std::vector<TrapDamageEvent> &events) const;

	void spawn_in_map(const domain::world::Map &map);

	void add_trap(const domain::world::Map &map,
		      const math::Coordinate &coordinate, TrapType type);
};
} // namespace application::dungeon

#endif // STARDEW_VALLEY_DUNGEON_TRAP_SERVICE_H
