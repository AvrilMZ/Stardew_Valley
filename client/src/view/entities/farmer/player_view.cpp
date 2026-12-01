#include "player_view.h"

PlayerView::PlayerView(const FarmerCatalog &catalog)
	: catalog(catalog)
	, drawer(catalog)
{
}

void PlayerView::delete_missing(const PlayersState &players)
{
	const auto &all = players.get_all();

	auto anim = anims.begin();
	while (anim != anims.end()) {
		bool still_connected = all.find(anim->first) != all.end();
		if (still_connected) {
			++anim;
		} else {
			anim = anims.erase(anim);
		}
	}
}

PlayerAnim &PlayerView::anim_of(uint16_t id, const Player &player)
{
	return anims.try_emplace(id, catalog, player).first->second;
}

PlayerView::Look PlayerView::look_of(const PlayersState &players,
				     uint16_t id) const
{
	if (!players.has_character(id)) {
		return std::nullopt;
	}
	return players.character_of(id).appearance;
}

void PlayerView::update(const PlayersState &players, uint64_t it)
{
	delete_missing(players);

	for (const auto &[id, player] : players.get_all()) {
		anim_of(id, player).update(player, it);
	}
}

void PlayerView::collect(const PlayersState &players,
			 std::vector<Drawable> &items) const
{
	for (const auto &[id, player] : players.get_all()) {
		const Look look = look_of(players, id);
		auto found = anims.find(id);
		if (found == anims.end()) {
			drawer.draw_standing(player, look, items);
		} else {
			drawer.draw(player, look, found->second, items);
		}
	}
}

void PlayerView::collect_others(const PlayersState &players,
				std::vector<PlayerBody> &bodies) const
{
	for (const auto &[id, player] : players.get_all()) {
		if (players.is_local(id)) {
			continue;
		}
		bodies.push_back(PlayerBody{ id, drawer.hitbox(player) });
	}
}
