#ifndef POLITY_POPULATION_HOUSEHOLD_HPP
#define POLITY_POPULATION_HOUSEHOLD_HPP

#include <string>
#include <utility>

namespace polity {

// A persistent domestic group. Membership is not part of this type, and the
// group is not necessarily a biological family. The HouseholdId is derived
// by the entity store, not stored here. name() is a descriptive label and
// does not have to be unique.
class Household final {
public:
    explicit Household(std::string name) : name_(std::move(name)) {}

    [[nodiscard]] const std::string& name() const noexcept { return name_; }

private:
    std::string name_;
};

}  // namespace polity

#endif
