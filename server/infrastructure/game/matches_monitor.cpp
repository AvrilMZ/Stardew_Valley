#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "matches_monitor.h"
#include "common/match_mode.h"

namespace infrastructure::game
{

MatchesMonitor::MatchesMonitor(const domain::config::GameConfig &config,
			       const domain::config::GameData &game_data,
			       const application::item::ItemRegistry &items,
			       const application::farming::CropRegistry &crops)
	: config(config)
	, game_data(game_data)
	, items(items)
	, crops(crops)
{
}

core::MatchId MatchesMonitor::generate_id()
{
	uint32_t id = match_counter;
	match_counter++;
	return core::MatchId{ std::to_string(id) };
}
Match &MatchesMonitor::create_match(const std::string &name)
{
	std::lock_guard<std::mutex> lck(mtx);
	core::MatchId id = generate_id();
	while (matches.contains(id)) {
		id = generate_id();
	}
	// TODO (cuando se use data de mapas): min(config.game.max_players, #cabanias)
	MatchInfo info{ id, name, MatchMode::SINGLE_PLAYER,
			config.game.max_players };
	matches.try_emplace(id, info, config, game_data, items, crops);

	Match &match = matches.at(id);
	match.increment_players_counter(); // creador de la partida
	return match;
}

Match &MatchesMonitor::find_match(core::MatchId match_id)
{
	auto it = matches.find(match_id);
	if (it == matches.end()) {
		throw MatchNotFound();
	}
	return it->second;
}

Match &MatchesMonitor::create_and_join(const std::string &name,
				       const PlayerHandle &player_handle)
{
	Match &match = create_match(name);
	match.start();
	match.get_clients_monitor().add_client_queue(
		player_handle.player_id, player_handle.sender_queue);
	return match;
}

Match &MatchesMonitor::join(core::MatchId match_id,
			    const PlayerHandle &player_handle)
{
	Match *match = nullptr;
	{
		std::lock_guard<std::mutex> lck(mtx);
		match = &find_match(match_id);
		if (match->players_count() >= match->get_info().max_players) {
			throw MatchFull();
		}
		match->set_multiplayer_mode();
		match->increment_players_counter();
	}
	match->get_clients_monitor().add_client_queue(
		player_handle.player_id, player_handle.sender_queue);
	return *match;
}

std::vector<MatchInfo> MatchesMonitor::list()
{
	std::lock_guard<std::mutex> lck(mtx);
	std::vector<MatchInfo> matches_info;
	for (const auto &match : matches) {
		// cppcheck-suppress useStlAlgorithm
		matches_info.push_back(match.second.get_info());
	}
	return matches_info;
}

} // namespace infrastructure::game
