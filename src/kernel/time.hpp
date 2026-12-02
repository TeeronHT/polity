#ifndef POLITY_KERNEL_TIME_HPP
#define POLITY_KERNEL_TIME_HPP

#include <compare>
#include <cstdint>

namespace polity {

// Signed simulation time, in abstract ticks.
//
// Zero is a valid instant. Negative values are earlier than zero, so a birth
// or other event can precede the start of a simulation run. This type does
// not advance time and does not schedule events.
class Time final {
public:
    using value_type = std::int64_t;

    constexpr Time() noexcept = default;

    explicit constexpr Time(value_type value) noexcept : value_(value) {}

    [[nodiscard]] constexpr value_type value() const noexcept { return value_; }

    constexpr bool operator==(const Time&) const noexcept = default;
    constexpr auto operator<=>(const Time&) const noexcept = default;

private:
    value_type value_ = 0;
};

}  // namespace polity

#endif
