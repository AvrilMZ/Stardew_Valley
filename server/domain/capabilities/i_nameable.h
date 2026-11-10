//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_I_NAMEABLE_H
#define STARDEW_VALLEY_I_NAMEABLE_H
#include <string_view>

namespace domain::capabilities
{
class INameable {
public:
	INameable() = default;
	virtual ~INameable() = default;

	/**
	 * @return The name of the entity.
	 */
	[[nodiscard]] virtual std::string_view get_name() const noexcept = 0;

	INameable(const INameable &) = delete;
	INameable &operator=(const INameable &) = delete;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_NAMEABLE_H
