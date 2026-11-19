#include "placeable_registry.h"

#include <algorithm>
#include <utility>

namespace domain::world
{
bool PlaceableRegistry::add(std::unique_ptr<decoration::Placeable> placeable)
{
	if (placeable == nullptr) {
		return false;
	}

	const core::PlaceableId id = placeable->get_id();
	if (placeables_.contains(id)) {
		return false;
	}

	const bool is_bed = dynamic_cast<const decoration::Bed *>(
				    placeable.get()) != nullptr;
	placeables_.emplace(id, std::move(placeable));
	if (is_bed) {
		bed_ids_.push_back(id);
	}
	return true;
}

decoration::Placeable *
PlaceableRegistry::find(const core::PlaceableId id) noexcept
{
	const auto it = placeables_.find(id);
	if (it == placeables_.end()) {
		return nullptr;
	}
	return it->second.get();
}

const decoration::Placeable *
PlaceableRegistry::find(const core::PlaceableId id) const noexcept
{
	const auto it = placeables_.find(id);
	if (it == placeables_.end()) {
		return nullptr;
	}
	return it->second.get();
}

std::size_t PlaceableRegistry::placeable_count() const noexcept
{
	return placeables_.size();
}

std::size_t PlaceableRegistry::bed_count() const noexcept
{
	return bed_ids_.size();
}

std::vector<const decoration::Placeable *> PlaceableRegistry::get_all() const
{
	std::vector<const decoration::Placeable *> result;
	result.reserve(placeables_.size());
	for (const auto &entry : placeables_) {
		result.push_back(entry.second.get());
	}
	return result;
}

bool PlaceableRegistry::remove(const core::PlaceableId id) noexcept
{
	const auto it = placeables_.find(id);
	if (it == placeables_.end()) {
		return false;
	}

	const bool is_bed = dynamic_cast<const decoration::Bed *>(
				    it->second.get()) != nullptr;
	placeables_.erase(it);
	if (is_bed) {
		std::erase(bed_ids_, id);
		for (auto bed_it = bed_of_player_.begin();
		     bed_it != bed_of_player_.end();) {
			if (bed_it->second == id) {
				bed_it = bed_of_player_.erase(bed_it);
			} else {
				++bed_it;
			}
		}
	}
	return true;
}

bool PlaceableRegistry::assign_bed(const core::PlayerId player_id,
				   const core::PlaceableId bed_id)
{
	const auto it = placeables_.find(bed_id);
	if (it == placeables_.end()) {
		return false;
	}

	auto *bed = dynamic_cast<decoration::Bed *>(it->second.get());
	if (bed == nullptr ||
	    (bed->is_assigned() && bed->get_owner() != player_id)) {
		return false;
	}

	bed->assign_owner(player_id);
	bed_of_player_[player_id] = bed_id;
	return true;
}

bool PlaceableRegistry::assign_available_bed(const core::PlayerId player_id)
{
	if (find_bed(player_id) != nullptr) {
		return true;
	}

	for (const core::PlaceableId bed_id : bed_ids_) {
		const auto *bed =
			dynamic_cast<const decoration::Bed *>(find(bed_id));
		if (bed != nullptr && !bed->is_assigned()) {
			return assign_bed(player_id, bed_id);
		}
	}
	return false;
}

decoration::Bed *
PlaceableRegistry::find_bed(const core::PlayerId player_id) noexcept
{
	const auto bed_it = bed_of_player_.find(player_id);
	if (bed_it == bed_of_player_.end()) {
		return nullptr;
	}
	return dynamic_cast<decoration::Bed *>(find(bed_it->second));
}

const decoration::Bed *
PlaceableRegistry::find_bed(const core::PlayerId player_id) const noexcept
{
	const auto bed_it = bed_of_player_.find(player_id);
	if (bed_it == bed_of_player_.end()) {
		return nullptr;
	}
	return dynamic_cast<const decoration::Bed *>(find(bed_it->second));
}
} // namespace domain::world
