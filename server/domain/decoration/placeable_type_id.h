//
// Created by avril on 19/10/26.
//

#ifndef STARDEW_VALLEY_PLACEABLETYPEID_H
#define STARDEW_VALLEY_PLACEABLETYPEID_H
#include <cstdint>

// FIXME: de momento pongo un enum aunque luego estaria bueno sacarlo.
namespace domain::decoration
{
enum class PlaceableTypeId : std::uint16_t {
	Bed
};
} // namespace domain::decoration

#endif //STARDEW_VALLEY_PLACEABLETYPEID_H
