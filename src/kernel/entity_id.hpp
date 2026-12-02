#ifndef POLITY_KERNEL_ENTITY_ID_HPP
#define POLITY_KERNEL_ENTITY_ID_HPP

#include <compare>
#include <concepts>
#include <cstdint>

namespace polity {

// Fixed-width identifier for one kind of entity.
//
// Tag keeps identifier types from converting to each other. The stored value
// is an integer, not a memory address. Zero is the only invalid value.
// Identifiers are trivially copyable and are meant to be passed by value.
template <typename Tag, std::unsigned_integral Value = std::uint32_t>
class EntityId final {
public:
    using value_type = Value;

    constexpr EntityId() noexcept = default;

    explicit constexpr EntityId(value_type value) noexcept : value_(value) {}

    [[nodiscard]] static constexpr EntityId invalid() noexcept {
        return EntityId{};
    }

    [[nodiscard]] constexpr bool is_valid() const noexcept {
        return value_ != 0;
    }

    [[nodiscard]] constexpr value_type value() const noexcept {
        return value_;
    }

    constexpr bool operator==(const EntityId&) const noexcept = default;
    constexpr auto operator<=>(const EntityId&) const noexcept = default;

private:
    value_type value_ = 0;
};

}  // namespace polity

#endif
