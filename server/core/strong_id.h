//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_STRONG_ID_H
#define STARDEW_VALLEY_STRONG_ID_H

#include <cstddef>
#include <functional>

namespace core
{
template <typename EntityTag, typename UnderlyingType> class StrongId {
    public:
	StrongId() = default;
	constexpr explicit StrongId(UnderlyingType v)
		: value_(v)
	{
	}

	[[nodiscard]] constexpr const UnderlyingType &value() const noexcept
	{
		return value_;
	}

	constexpr StrongId &operator++() noexcept
	{
		++value_;
		return *this;
	}

	friend constexpr bool operator==(const StrongId &a,
					 const StrongId &b) noexcept
	{
		return a.value_ == b.value_;
	}

	friend constexpr bool operator!=(const StrongId &a,
					 const StrongId &b) noexcept
	{
		return a.value_ != b.value_;
	}

	friend constexpr bool operator<(const StrongId &a,
					const StrongId &b) noexcept
	{
		return a.value_ < b.value_;
	}

    private:
	UnderlyingType value_{};
};
} // namespace core

namespace std
{
template <typename EntityTag, typename UnderlyingType>
struct hash<core::StrongId<EntityTag, UnderlyingType> > {
	std::size_t operator()(
		const core::StrongId<EntityTag, UnderlyingType> &id) const noexcept
	{
		return std::hash<UnderlyingType>{}(id.value());
	}
};
} // namespace std

#endif //STARDEW_VALLEY_STRONG_ID_H
