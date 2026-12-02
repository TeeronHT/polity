#ifndef POLITY_POPULATION_PERSON_HPP
#define POLITY_POPULATION_PERSON_HPP

#include "kernel/time.hpp"

#include <string>
#include <utility>

namespace polity {

// A person stored by World. The person's PersonId is not a member: the
// entity store derives it from insertion order and returns it from
// create_person and for_each_person.
//
// Age is not stored. When a simulation clock exists, age is the difference
// between that clock and birth_time(). Birth times may be negative.
class Person final {
public:
    Person(std::string name, Time birth_time)
        : name_(std::move(name)), birth_time_(birth_time) {}

    [[nodiscard]] const std::string& name() const noexcept { return name_; }

    [[nodiscard]] Time birth_time() const noexcept { return birth_time_; }

private:
    std::string name_;
    Time birth_time_{};
};

}  // namespace polity

#endif
