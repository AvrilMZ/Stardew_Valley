//
// Estado compartido del centro comunitario.
//

#include "community_center.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace domain::community
{
CommunityCenter::CommunityCenter(std::vector<CommunitySet> sets)
	: sets_(std::move(sets))
{
	std::unordered_set<std::string> ids;
	for (CommunitySet &set : sets_) {
		if (set.id.empty()) {
			throw std::invalid_argument(
				"Un set del centro comunitario no puede tener ID vacío");
		}
		if (!ids.insert(set.id).second) {
			throw std::invalid_argument(
				"ID de set del centro comunitario duplicado '" +
				set.id + "'");
		}
		if (set.requirements.empty()) {
			throw std::invalid_argument(
				"El set '" + set.id +
				"' debe declarar al menos un requisito");
		}

		SetState state;
		state.requirements.resize(set.requirements.size());
		for (const Requirement &requirement : set.requirements) {
			if (requirement.target() <= 0) {
				throw std::invalid_argument(
					"El set '" + set.id +
					"' tiene un requisito sin objetivo positivo");
			}
		}
		states_.push_back(std::move(state));
	}
}

void CommunityCenter::restore(const std::string_view &set_id,
			      const SetProgress &progress) noexcept
{
	std::optional<std::size_t> set_idx = index_of(set_id);
	if (!set_idx.has_value()) {
		return;
	}
	SetState &state = states_[set_idx.value()];
	state.complete = progress.complete;
	state.claimed = progress.claimed;

	// Usamos el mismo contador para acceder a la lista de requisitos
	// persistidos y de dominio.
	const std::size_t count = std::min(progress.requirements.size(),
					   state.requirements.size());
	for (std::size_t i = 0; i < count; i++) {
		state.requirements[i].current =
			progress.requirements[i].current;
		state.requirements[i].complete =
			progress.requirements[i].complete;
	}
}

const std::vector<CommunitySet> &CommunityCenter::sets() const noexcept
{
	return sets_;
}

const CommunitySet *
CommunityCenter::find(const std::string_view id) const noexcept
{
	const std::optional<std::size_t> index = index_of(id);
	if (!index.has_value()) {
		return nullptr;
	}
	return &sets_[*index];
}

std::optional<std::size_t>
CommunityCenter::index_of(const std::string_view id) const noexcept
{
	for (std::size_t index = 0; index < sets_.size(); ++index) {
		if (sets_[index].id == id) {
			return index;
		}
	}
	return std::nullopt;
}

std::size_t CommunityCenter::size() const noexcept
{
	return sets_.size();
}

std::vector<SetStatus> CommunityCenter::statuses() const
{
	std::vector<SetStatus> result;
	result.reserve(sets_.size());
	for (std::size_t set_index = 0; set_index < sets_.size(); ++set_index) {
		const std::optional<SetStatus> status = status_of(set_index);
		if (status) {
			result.push_back(*status);
		}
	}
	return result;
}

std::optional<SetStatus>
CommunityCenter::status_of(const std::size_t set_index) const
{
	if (set_index >= sets_.size() || set_index >= states_.size()) {
		return std::nullopt;
	}

	const CommunitySet &set = sets_[set_index];
	const SetState &state = states_[set_index];

	SetStatus status;
	status.definition = &set;
	status.complete = state.complete;
	status.claimed = state.claimed;
	status.requirements.reserve(set.requirements.size());

	for (std::size_t requirement_index = 0;
	     requirement_index < set.requirements.size(); ++requirement_index) {
		if (requirement_index >= state.requirements.size()) {
			break;
		}

		const Requirement &requirement =
			set.requirements[requirement_index];
		const RequirementState &requirement_state =
			state.requirements[requirement_index];

		status.requirements.push_back(RequirementStatus{
			.definition = &requirement,
			.current = requirement_state.current,
			.target = requirement.target(),
			.complete = requirement_state.complete,
		});
	}

	return status;
}

bool CommunityCenter::set_complete(const std::size_t set_index) const noexcept
{
	return set_index < states_.size() && states_[set_index].complete;
}

bool CommunityCenter::set_claimed(const std::size_t set_index) const noexcept
{
	return set_index < states_.size() && states_[set_index].claimed;
}

bool CommunityCenter::all_complete() const noexcept
{
	for (const SetState &state : states_) {
		if (!state.complete) {
			return false;
		}
	}
	return true;
}

bool CommunityCenter::all_claimed() const noexcept
{
	for (const SetState &state : states_) {
		if (!state.claimed) {
			return false;
		}
	}
	return true;
}

void CommunityCenter::force_complete(const std::size_t set_index) noexcept
{
	if (set_index >= sets_.size() || set_index >= states_.size()) {
		return;
	}
	SetState &state = states_[set_index];
	for (std::size_t i = 0; i < state.requirements.size(); ++i) {
		if (i >= sets_[set_index].requirements.size()) {
			break;
		}
		state.requirements[i].current =
			sets_[set_index].requirements[i].target();
		state.requirements[i].complete = true;
	}
	state.complete = true;
}

std::int32_t CommunityCenter::add_progress(const std::size_t set_index,
					   const std::size_t requirement_index,
					   const std::int32_t amount) noexcept
{
	if (set_index >= sets_.size() || set_index >= states_.size() ||
	    amount <= 0) {
		return 0;
	}

	CommunitySet &set = sets_[set_index];
	SetState &set_state = states_[set_index];
	if (requirement_index >= set.requirements.size() ||
	    requirement_index >= set_state.requirements.size()) {
		return 0;
	}

	// Solo los requisitos de objetos y donaciones de oro admiten
	// progreso acumulativo.
	const Requirement &requirement = set.requirements[requirement_index];
	if (requirement.kind != RequirementKind::Item &&
	    requirement.kind != RequirementKind::DonateGold) {
		return 0;
	}

	RequirementState &state = set_state.requirements[requirement_index];
	if (state.complete) {
		return 0;
	}

	const std::int32_t missing = requirement.target() - state.current;
	if (missing <= 0) {
		// Sincronizo el estado si el progreso ya alcanzó el objetivo.
		state.current = requirement.target();
		state.complete = true;
		refresh_set(set_index);
		return 0;
	}

	// No acumulo más progreso del necesario
	const std::int32_t accepted = std::min(amount, missing);
	state.current += accepted;
	if (state.current >= requirement.target()) {
		state.current = requirement.target();
		state.complete = true;
	}

	// Actualizo el estado general del set
	refresh_set(set_index);
	return accepted;
}

void CommunityCenter::record_enemy_defeat(const EnemyDefeat &defeat)
{
	for (std::size_t set_index = 0; set_index < sets_.size(); ++set_index) {
		CommunitySet &set = sets_[set_index];
		SetState &set_state = states_[set_index];

		bool set_has_new_completion = false;

		for (std::size_t i = 0; i < set.requirements.size(); ++i) {
			const Requirement &requirement = set.requirements[i];
			if (requirement.kind != RequirementKind::KillEnemy ||
			    !matches_enemy(requirement, defeat.enemy_type)) {
				continue;
			}

			RequirementState &state = set_state.requirements[i];
			if (state.complete) {
				continue;
			}

			if (apply_kill_requirement(requirement, state,
						   defeat)) {
				set_has_new_completion = true;
			}
		}

		// Sólo hace falta recalcular el set si algún requisito terminó
		// de completarse.
		if (set_has_new_completion) {
			refresh_set(set_index);
		}
	}
}

bool CommunityCenter::apply_kill_requirement(const Requirement &requirement,
					     RequirementState &state,
					     const EnemyDefeat &defeat)
{
	switch (requirement.condition) {
	case KillCondition::ConsecutiveRooms:
		return apply_consecutive_rooms(requirement, state, defeat);
	case KillCondition::SamePair:
		return apply_same_pair(requirement, state, defeat);
	case KillCondition::SameGroup:
		return apply_same_group(requirement, state, defeat);
	case KillCondition::None:
		return apply_count_kill(requirement, state);
	case KillCondition::NoDamageInRoom:
		return false;
	}
	return false;
}

bool CommunityCenter::apply_count_kill(const Requirement &requirement,
				       RequirementState &state)
{
	state.current = std::min(state.current + 1, requirement.target());
	return mark_complete_if_reached(requirement, state);
}

bool CommunityCenter::apply_consecutive_rooms(const Requirement &requirement,
					      RequirementState &state,
					      const EnemyDefeat &defeat)
{
	auto &rooms = state.rooms_by_player[defeat.player_id];
	rooms.insert(defeat.cavern_level);

	const std::int32_t run = longest_consecutive_run(rooms);
	// El progreso es compartido: otro jugador puede empezar su propia
	// corrida sin borrar la mejor racha ya lograda por el equipo.
	state.current =
		std::max(state.current, std::min(run, requirement.target()));
	return mark_complete_if_reached(requirement, state);
}

bool CommunityCenter::apply_same_pair(const Requirement &requirement,
				      RequirementState &state,
				      const EnemyDefeat &defeat)
{
	state.dead_pair_members.insert(defeat.enemy_id);
	if (!defeat.partner_id.has_value()) {
		return false;
	}

	const core::EnemyId partner = *defeat.partner_id;
	if (!state.dead_pair_members.contains(partner)) {
		return false;
	}

	// La pareja se identifica con el menor de sus dos IDs.
	core::EnemyId pair_id = defeat.enemy_id;
	if (partner < pair_id) {
		pair_id = partner;
	}
	state.completed_pairs.insert(pair_id);

	state.current = std::min<std::int32_t>(
		static_cast<std::int32_t>(state.completed_pairs.size()),
		requirement.target());
	return mark_complete_if_reached(requirement, state);
}

bool CommunityCenter::apply_same_group(const Requirement &requirement,
				       RequirementState &state,
				       const EnemyDefeat &defeat)
{
	if (!defeat.group_id.has_value()) {
		return false;
	}

	const core::EnemyGroupId group_id = *defeat.group_id;
	auto &members = state.group_members[group_id];
	members.insert(defeat.enemy_id);

	// Solo cambió este grupo => recalcular únicamente ese.
	const std::int32_t group_count = std::min<std::int32_t>(
		static_cast<std::int32_t>(members.size()),
		requirement.target());
	state.current = std::max(state.current, group_count);

	return mark_complete_if_reached(requirement, state);
}

bool CommunityCenter::mark_complete_if_reached(const Requirement &requirement,
					       RequirementState &state) noexcept
{
	if (state.current >= requirement.target()) {
		state.complete = true;
		return true;
	}
	return false;
}

void CommunityCenter::record_player_damage(
	const core::PlayerId player_id) noexcept
{
	const auto found = room_visits_.find(player_id);
	if (found != room_visits_.end() && found->second.valid) {
		found->second.damaged = true;
	}
}

void CommunityCenter::observe_player_room(const core::PlayerId player_id,
					  const core::MapId map_id,
					  const bool has_skull,
					  const bool alive)
{
	const auto found = room_visits_.find(player_id);
	if (found == room_visits_.end() || !found->second.valid) {
		// Primera vez que visita la habitación.
		room_visits_[player_id] = RoomVisit{
			.map_id = map_id,
			.had_skull = has_skull,
			.damaged = false,
			.valid = true,
		};
		return;
	}

	RoomVisit &visit = found->second;
	if (visit.map_id != map_id) {
		if (visit.had_skull && alive && !visit.damaged) {
			complete_survival_requirements();
		}

		// Reinicio el seguimiento para la nueva habitación.
		visit = RoomVisit{
			.map_id = map_id,
			.had_skull = has_skull,
			.damaged = false,
			.valid = true,
		};
		return;
	}

	if (has_skull) {
		visit.had_skull = true;
	}
}

bool CommunityCenter::claim(const std::size_t set_index) noexcept
{
	if (set_index >= states_.size()) {
		return false;
	}

	SetState &state = states_[set_index];
	if (!state.complete || state.claimed) {
		return false;
	}
	state.claimed = true;
	return true;
}

bool CommunityCenter::matches_enemy(
	const Requirement &requirement,
	const std::string_view enemy_type) const noexcept
{
	if (requirement.condition == KillCondition::SamePair) {
		return is_vampire(enemy_type);
	}
	return enemy_type == requirement.enemy_id;
}

bool CommunityCenter::is_vampire(const std::string_view enemy_type) noexcept
{
	// Verifico si arranca con "vampire" (puede ser "_female" o "_male").
	constexpr std::string_view VAMPIRE_PREFIX = "vampire";
	return enemy_type.substr(0, VAMPIRE_PREFIX.size()) == VAMPIRE_PREFIX;
}

std::int32_t CommunityCenter::longest_consecutive_run(
	const std::set<std::int32_t> &rooms) noexcept
{
	std::int32_t longest = 0;
	std::int32_t current = 0;
	std::optional<std::int32_t> previous;

	for (const std::int32_t room : rooms) {
		if (previous.has_value() && room == *previous + 1) {
			++current;
		} else {
			current = 1;
		}
		longest = std::max(longest, current);
		previous = room;
	}
	return longest;
}

void CommunityCenter::refresh_set(const std::size_t set_index) noexcept
{
	if (set_index >= states_.size()) {
		return;
	}

	SetState &state = states_[set_index];
	state.complete = true;
	for (const RequirementState &requirement : state.requirements) {
		if (!requirement.complete) {
			state.complete = false;
			break;
		}
	}
}

void CommunityCenter::complete_survival_requirements()
{
	for (std::size_t set_index = 0; set_index < sets_.size(); ++set_index) {
		CommunitySet &set = sets_[set_index];
		SetState &set_state = states_[set_index];

		bool set_has_new_completion = false;

		for (std::size_t i = 0; i < set.requirements.size(); ++i) {
			const Requirement &requirement = set.requirements[i];
			if (requirement.kind != RequirementKind::SurviveEnemy) {
				continue;
			}

			RequirementState &state = set_state.requirements[i];
			if (state.complete) {
				continue;
			}

			// Avanzo los requisitos que no estaban completados
			if (advance_requirement(requirement, state)) {
				set_has_new_completion = true;
			}
		}

		if (set_has_new_completion) {
			refresh_set(set_index);
		}
	}
}

bool CommunityCenter::advance_requirement(const Requirement &requirement,
					  RequirementState &state) noexcept
{
	state.current = std::min(state.current + 1, requirement.target());
	return mark_complete_if_reached(requirement, state);
}
} // namespace domain::community
