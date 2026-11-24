#include <algorithm>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "matches_monitor.h"
#include "common/match_mode.h"
#include "server/infrastructure/config/world_list_loader.h"

namespace infrastructure::game
{

MatchesMonitor::MatchesMonitor(
	const domain::config::GameConfig &config,
	const domain::config::GameData &game_data,
	const application::item::ItemRegistry &items,
	const application::farming::CropRegistry &crops,
	const application::animal::AnimalRegistry &animals)
	: config(config)
	, game_data(game_data)
	, items(items)
	, crops(crops)
	, animals(animals)
	, worlds(config::WorldListLoader{}.load(config.game.maps_dir,
						config.game.max_players))
	, storage(config.game.saves_dir)
{
	for (const persistence::SavedMatch &saved : storage.load_all()) {
		try {
			load_match(saved);
		} catch (const WorldNotFound &) {
			std::cerr << "Partida ignorada (mundo inexistente): "
				  << saved.id.value() << std::endl;
		} catch (const toml::parse_error &) {
			std::cerr << "Partida ignorada (TOML inválido): "
				  << saved.id.value() << std::endl;
		}
	}
}

core::MatchId MatchesMonitor::generate_id()
{
	uint32_t id = match_counter;
	match_counter++;
	return core::MatchId{ std::to_string(id) };
}

void MatchesMonitor::load_match(const persistence::SavedMatch &saved)
{
	const config::WorldEntry &world = find_world(saved.world);
	const MatchMode mode = saved.players.size() > 1 ?
				       MatchMode::MULTIPLAYER :
				       MatchMode::SINGLE_PLAYER;

	MatchInfo info{ saved.id, saved.name, mode,
			WorldInfo{ world.name, world.max_players } };

	matches.try_emplace(saved.id, build_match(info, world, saved.day));

	Match &match = *matches.at(saved.id);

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
		match.restore_player(player);
	}
	match.start();
}

std::unique_ptr<Match>
MatchesMonitor::build_match(const MatchInfo &info,
			    const config::WorldEntry &world,
			    std::uint32_t initial_day)
{
	return std::make_unique<Match>(info, world, initial_day, config,
				       game_data, items, crops, animals);
}

Match &MatchesMonitor::find_match(core::MatchId match_id)
{
	auto it = matches.find(match_id);
	if (it == matches.end()) {
		throw MatchNotFound();
	}
	return *it->second;
}

const config::WorldEntry &
MatchesMonitor::find_world(const std::string &world_name)
{
	for (const config::WorldEntry &world : worlds) {
		// cppcheck-suppress useStlAlgorithm
		if (world.name == world_name) {
			return world;
		}
	}
	throw WorldNotFound();
}

MatchHandle MatchesMonitor::create_and_join(
	const std::string &match_name, const std::string &world_name,
	const std::string &username, const Customization::Character &character,
	const PlayerHandle &player_handle)
{
	// Garantizamos la existencia del mundo antes de tomar el lock
	const config::WorldEntry &world_entry = find_world(world_name);

	// Reservamos el id bajo lock, pero construimos la partida fuera:
	// cargar el TOML y armar el mundo es lo costoso y no debe bloquear
	// el lobby de los demás clientes.
	core::MatchId id;
	{
		std::lock_guard<std::mutex> lck(mtx);
		id = generate_id();
		while (matches.contains(id)) {
			id = generate_id();
		}
	}

	std::unique_ptr<Match> new_match;
	try {
		new_match = build_match(
			MatchInfo{
				.id = id,
				.name = match_name,
				.mode = MatchMode::SINGLE_PLAYER,
				.world =
					WorldInfo{
						.name = world_entry.name,
						.max_players =
							world_entry
								.max_players } },
			world_entry, 1);
	} catch (const toml::parse_error &) {
		std::cerr << "Mundo ignorado (TOML inválido): "
			  << world_entry.path << std::endl;
		throw WorldNotFound();
	}

	Match *match = nullptr;
	core::PlayerId player_id;
	{
		std::lock_guard<std::mutex> lck(mtx);
		const auto [it, inserted] =
			matches.try_emplace(id, std::move(new_match));
		(void)inserted;
		match = it->second.get();
		player_id = match->add_member(username, character);
	}
	match->start();
	match->get_clients_monitor().add_client_queue(
		player_id, player_handle.sender_queue);
	return MatchHandle{ username, player_id, character,
			    &match->get_requests_queue(),
			    &match->get_clients_monitor() };
}

MatchHandle MatchesMonitor::join(core::MatchId match_id,
				 const std::string &username,
				 const Customization::Character &character,
				 const PlayerHandle &player_handle)
{
	Match *match = nullptr;
	core::PlayerId player_id;
	{
		std::lock_guard<std::mutex> lck(mtx);
		match = &find_match(match_id);

		if (match->is_member(username)) {
			throw AlreadyMember();
		} else {
			// La partida ya está llena
			if (match->members_count() >=
			    match->get_info().world.max_players) {
				throw MatchFull();
			}
			// Ya hay otro jugador en la partida con mismo nombre
			if (match->is_name_taken(character.name)) {
				throw PlayerNameTaken();
			}
			player_id = match->add_member(username, character);
			match->set_multiplayer_mode();
		}
	}
	match->get_clients_monitor().add_client_queue(
		player_id, player_handle.sender_queue);
	return MatchHandle{ username, player_id, character,
			    &match->get_requests_queue(),
			    &match->get_clients_monitor() };
}

std::vector<MemberMatch>
MatchesMonitor::list_matches(const std::string &username)
{
	std::lock_guard<std::mutex> lck(mtx);
	std::vector<MemberMatch> matches_info;
	for (const auto &entry : matches) {
		const Match &match = *entry.second;
		if (!match.is_member(username)) {
			continue;
		}
		matches_info.push_back(MemberMatch{
			match.get_info(), match.member_character(username) });
	}
	return matches_info;
}

std::vector<WorldInfo> MatchesMonitor::list_worlds() const
{
	std::vector<WorldInfo> worlds_info;
	for (const auto &world : worlds) {
		// cppcheck-suppress useStlAlgorithm
		worlds_info.push_back(
			WorldInfo{ world.name, world.max_players });
	}
	return worlds_info;
}

MatchHandle MatchesMonitor::resume(core::MatchId match_id,
				   const std::string &username,
				   const PlayerHandle &player_handle)
{
	Match *match = nullptr;
	core::PlayerId player_id;
	Customization::Character character;
	{
		std::lock_guard<std::mutex> lck(mtx);
		match = &find_match(match_id);

		if (!match->is_member(username)) {
			throw NotMember();
		}

		// El usuario ya es miembro de la partida; retoma con su id
		player_id = match->member_id(username);
		character = match->member_character(username);
	}
	// Si el usuario es miembro de la partida no se crea una nueva
	// entrada al map 'members' pero se lo registra igual al monitor
	// de clientes conectados para retomar la partida.
	match->get_clients_monitor().add_client_queue(
		player_id, player_handle.sender_queue);
	return MatchHandle{ username, player_id, character,
			    &match->get_requests_queue(),
			    &match->get_clients_monitor() };
}

} // namespace infrastructure::game
