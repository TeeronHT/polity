#ifndef POLITY_WORLD_WORLD_HPP
#define POLITY_WORLD_WORLD_HPP

#include "identity/entity_ids.hpp"
#include "kernel/entity_store.hpp"
#include "population/household.hpp"
#include "population/person.hpp"

#include <cstddef>
#include <string>
#include <utility>

namespace polity {

// Authoritative people and households for one independently owned world.
//
// Each world has its own identifier sequences. A PersonId from one world
// does not refer to a person in another. Person and household sequences are
// also independent of each other. Identifiers are derived from store order,
// not saved inside Person or Household.
//
// find_person and find_household return pointers into world-owned storage.
// for_each_person and for_each_household pass references into that storage.
// A later create_person or create_household can reallocate the corresponding
// store and invalidate those pointers and references. Values that must
// survive later creation are identifiers, not pointers.
//
// The stores are not exposed. Lookup is const, so inspection does not change
// authoritative state. This world does not keep a clock or a scheduler.
class World final {
public:
    [[nodiscard]] PersonId create_person(std::string name, Time birth_time) {
        return people_.insert(Person{std::move(name), birth_time});
    }

    [[nodiscard]] HouseholdId create_household(std::string name) {
        return households_.insert(Household{std::move(name)});
    }

    // Returns nullptr when id is invalid or is not in this world.
    // A non-null pointer is invalidated by a later create_person that
    // reallocates person storage.
    [[nodiscard]] const Person* find_person(PersonId id) const noexcept {
        return people_.find(id);
    }

    // Returns nullptr when id is invalid or is not in this world.
    // A non-null pointer is invalidated by a later create_household that
    // reallocates household storage.
    [[nodiscard]] const Household* find_household(HouseholdId id) const noexcept {
        return households_.find(id);
    }

    [[nodiscard]] std::size_t person_count() const noexcept {
        return people_.size();
    }

    [[nodiscard]] std::size_t household_count() const noexcept {
        return households_.size();
    }

    // Visits people in identifier order. The callback receives
    // (PersonId, const Person&). The reference is invalidated if the
    // callback creates a person and that creation reallocates storage.
    template <typename Function>
    void for_each_person(Function&& function) const {
        people_.for_each(std::forward<Function>(function));
    }

    template <typename Function>
    void for_each_household(Function&& function) const {
        households_.for_each(std::forward<Function>(function));
    }

private:
    EntityStore<PersonId, Person> people_;
    EntityStore<HouseholdId, Household> households_;
};

}  // namespace polity

#endif
