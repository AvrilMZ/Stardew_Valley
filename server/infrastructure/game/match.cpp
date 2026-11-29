#include "match.h"

#include <algorithm>
#include <memory>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/infrastructure/config/world_loader.h"
#include "server/infrastructure/game/game_loop.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/domain/world/world.h"
#include "server/domain/config/game_config.h"
#include "server/domain/config/game_data.h"

namespace infrastructure::game
{

Match::Match(const MatchInfo &info,
	     const infrastructure::config::WorldEntry &world_entry,
	     std::uint32_t initial_day,
	     const domain::config::GameConfig &config,
	     const domain::config::GameData &game_data,
	     const application::item::ItemRegistry &items,
	     const application::farming::CropRegistry &crops,
	     const application::animal::AnimalRegistry &animals)
	: info(info)
	, members()
	, clients_monitor()
	, world(config.player.move_speed_tiles_per_second)
	, initializer(items, game_data.starting_items,
		      config.player.initial_gold_min,
		      config.player.initial_gold_max,
		      domain::player::Vitals{
			      .health = config.player.initial_health,
			      .max_health = config.player.max_health,
			      .energy = config.player.initial_energy,
			      .max_energy = config.player.max_energy })
	, players(world, initializer)
	, loop(config.game.saves_dir, info.id, info.name, info.world.name,
	       clients_monitor, world, initial_day, players, items, crops,
	       animals, game_data.community_sets, game_data.vendors,
	       config.time.game_minutes_per_real_second(),
	       config.game.tick_rate, config.player.action_energy_cost, config)
{
	setup_world(world_entry);
}

void Match::setup_world(const config::WorldEntry &world_entry)
{
	config::TomlWorldLoader loader;
	// Leo el TOML cuando se crea la partida elegida.
	loader.load(world, world_entry.path);
	loop.spawn_initial_dungeon();
}

const MatchInfo &Match::get_info() const
{
	return info;
}

Queue<application::ClientRequest> &Match::get_requests_queue()
{
	return loop.get_requests_queue();
}

net::ClientsMonitor &Match::get_clients_monitor()
{
	return clients_monitor;
}

void Match::restore_player(const persistence::SavedPlayer &player)
{
	members[player.username] = MatchMember{ player.id, player.character };
	loop.restore_player(player);
}

void Match::restore(const persistence::SavedMatch &saved)
{
	// Primero se restaura el mundo por si se necesita recalcular
	// la posicion del jugador.
	loop.restore_world(saved);

	// Se restauran en orden de id (el orden en que entraron), porque cada
	// jugador nuevo recibe la primera cabaña libre: así cada uno vuelve a
	// la suya.
	std::vector<persistence::SavedPlayer> players = saved.players;
	std::sort(players.begin(), players.end(),
		  [](const persistence::SavedPlayer &a,
		     const persistence::SavedPlayer &b) {
			  return a.id.value() < b.id.value();
		  });
	for (const persistence::SavedPlayer &player : players) {
		restore_player(player);
	}
}

// Functions called with mutex

void Match::set_multiplayer_mode()
{
	info.mode = MatchMode::MULTIPLAYER;
}

size_t Match::members_count() const
{
	return members.size();
}

bool Match::is_member(const std::string &username) const
{
	auto it = members.find(username);
	return it != members.end();
}

bool Match::is_name_taken(const std::string &player_name) const
{
	for (const auto &member : members) {
		// cppcheck-suppress useStlAlgorithm
		if (member.second.character.name == player_name) {
			return true;
		}
	}
	return false;
}

core::PlayerId Match::add_member(const std::string &username,
				 const Customization::Character &character)
{
	MatchMember member{ core::PlayerId{
				    static_cast<uint16_t>(members.size()) },
			    character };
	members.emplace(username, member);
	return member.id;
}

core::PlayerId Match::member_id(const std::string &username) const
{
	return members.at(username).id;
}

Customization::Character
Match::member_character(const std::string &username) const
{
	return members.at(username).character;
}

void Match::start()
{
	loop.start();
	started = true;
}

Match::~Match()
{
	if (started) {
		loop.stop();
		loop.join();
	}
}

} // namespace infrastructure::game
