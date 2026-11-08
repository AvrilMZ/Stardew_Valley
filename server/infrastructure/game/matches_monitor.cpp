#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "matches_monitor.h"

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
	core::MatchId id = next_id;
	next_id.operator++();
	return id;
}

Match &MatchesMonitor::create_match(const std::string &name)
{
	std::lock_guard<std::mutex> lck(mtx);
	core::MatchId id = generate_id();
	while (matches.contains(id)) {
		id = generate_id();
	}
	matches.try_emplace(id, MatchInfo{ id, name }, config, game_data,
			    items, crops);
	return matches.at(id);
}

Match &MatchesMonitor::find_match(core::MatchId match_id)
{
	std::lock_guard<std::mutex> lck(mtx);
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
		player_handle.player_id, player_handle.client_queue);
	return match;
}

Match &MatchesMonitor::join(core::MatchId match_id,
			    const PlayerHandle &player_handle)
{
	// TODO: Validar cantidad máxima de jugadores
	Match &match = find_match(match_id);
	match.get_clients_monitor().add_client_queue(
		player_handle.player_id, player_handle.client_queue);
	return match;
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
