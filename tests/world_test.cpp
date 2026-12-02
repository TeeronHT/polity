#include "check.hpp"
#include "kernel/time.hpp"
#include "world/world.hpp"

#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

void test_time_values() {
    polity::test::section("time values");

    static_assert(std::is_trivially_copyable_v<polity::Time>);
    static_assert(sizeof(polity::Time) == sizeof(polity::Time::value_type));
    static_assert(!std::is_convertible_v<polity::Time::value_type, polity::Time>);
    static_assert(!std::is_convertible_v<int, polity::Time>);
    static_assert(std::is_constructible_v<polity::Time, polity::Time::value_type>);

    constexpr polity::Time zero;
    static_assert(zero == polity::Time{0});
    static_assert(zero.value() == 0);
    static_assert(polity::Time{-1200} < zero);
    static_assert(zero < polity::Time{15});

    POLITY_CHECK(polity::Time{-1200}.value() ==
                 polity::Time::value_type{-1200});
    POLITY_CHECK(polity::Time{std::numeric_limits<polity::Time::value_type>::min()} <
                 polity::Time{-1});
}

void test_empty_world() {
    polity::test::section("empty world");

    const polity::World world;
    POLITY_CHECK(world.person_count() == std::size_t{0});
    POLITY_CHECK(world.household_count() == std::size_t{0});
    POLITY_CHECK(world.find_person(polity::PersonId::invalid()) == nullptr);
    POLITY_CHECK(world.find_person(polity::PersonId{1}) == nullptr);
    POLITY_CHECK(world.find_household(polity::HouseholdId::invalid()) == nullptr);
    POLITY_CHECK(world.find_household(polity::HouseholdId{1}) == nullptr);

    int people_seen = 0;
    int households_seen = 0;
    world.for_each_person([&](polity::PersonId, const polity::Person&) {
        ++people_seen;
    });
    world.for_each_household([&](polity::HouseholdId, const polity::Household&) {
        ++households_seen;
    });
    POLITY_CHECK(people_seen == 0);
    POLITY_CHECK(households_seen == 0);
}

void test_person_creation_and_lookup() {
    polity::test::section("person creation and lookup");

    const polity::Person value{"Edwin Marlow", polity::Time{-1200}};
    POLITY_CHECK(value.name() == "Edwin Marlow");
    POLITY_CHECK(value.birth_time() == polity::Time{-1200});

    polity::World world;
    const std::string name = "Edwin Marlow";
    const auto person = world.create_person(name, polity::Time{-1200});

    POLITY_CHECK(name == "Edwin Marlow");
    POLITY_CHECK(person == polity::PersonId{1});
    POLITY_CHECK(world.person_count() == std::size_t{1});
    POLITY_CHECK(world.household_count() == std::size_t{0});

    const polity::Person* found = world.find_person(person);
    POLITY_CHECK(found != nullptr);
    if (found != nullptr) {
        POLITY_CHECK(found->name() == "Edwin Marlow");
        POLITY_CHECK(found->birth_time() == polity::Time{-1200});
    }
}

void test_household_creation_and_lookup() {
    polity::test::section("household creation and lookup");

    const polity::Household value{"Marlow"};
    POLITY_CHECK(value.name() == "Marlow");

    polity::World world;
    const auto household = world.create_household("Marlow");

    POLITY_CHECK(household == polity::HouseholdId{1});
    POLITY_CHECK(world.household_count() == std::size_t{1});
    POLITY_CHECK(world.person_count() == std::size_t{0});

    const polity::Household* found = world.find_household(household);
    POLITY_CHECK(found != nullptr);
    if (found != nullptr) {
        POLITY_CHECK(found->name() == "Marlow");
    }
}

void test_negative_birth_times() {
    polity::test::section("negative birth times");

    polity::World world;
    const auto early = world.create_person(
        "Early", polity::Time{std::numeric_limits<polity::Time::value_type>::min()});
    const auto before = world.create_person("Before", polity::Time{-1200});
    const auto at_zero = world.create_person("Zero", polity::Time{0});
    const auto after = world.create_person("After", polity::Time{42});

    const polity::Person* found_early = world.find_person(early);
    const polity::Person* found_before = world.find_person(before);
    const polity::Person* found_zero = world.find_person(at_zero);
    const polity::Person* found_after = world.find_person(after);

    POLITY_CHECK(found_early != nullptr &&
                 found_early->birth_time() ==
                     polity::Time{std::numeric_limits<polity::Time::value_type>::min()});
    POLITY_CHECK(found_before != nullptr &&
                 found_before->birth_time() == polity::Time{-1200});
    POLITY_CHECK(found_zero != nullptr && found_zero->birth_time() == polity::Time{0});
    POLITY_CHECK(found_after != nullptr && found_after->birth_time() == polity::Time{42});
    POLITY_CHECK(found_before->birth_time() < found_zero->birth_time());
    POLITY_CHECK(found_zero->birth_time() < found_after->birth_time());
}

void test_duplicate_names() {
    polity::test::section("duplicate names");

    polity::World world;
    const auto first = world.create_person("Ada", polity::Time{-10});
    const auto second = world.create_person("Ada", polity::Time{30});
    const auto unnamed = world.create_person("", polity::Time{1});
    const auto home = world.create_household("Marlow");
    const auto same_home = world.create_household("Marlow");
    const auto blank_home = world.create_household("");

    POLITY_CHECK(first != second);
    POLITY_CHECK(home != same_home);
    POLITY_CHECK(world.find_person(first)->name() == "Ada");
    POLITY_CHECK(world.find_person(second)->name() == "Ada");
    POLITY_CHECK(world.find_person(first)->birth_time() == polity::Time{-10});
    POLITY_CHECK(world.find_person(second)->birth_time() == polity::Time{30});
    POLITY_CHECK(world.find_person(unnamed)->name().empty());
    POLITY_CHECK(world.find_household(home)->name() == "Marlow");
    POLITY_CHECK(world.find_household(same_home)->name() == "Marlow");
    POLITY_CHECK(world.find_household(blank_home)->name().empty());
    POLITY_CHECK(world.person_count() == std::size_t{3});
    POLITY_CHECK(world.household_count() == std::size_t{3});
}

void test_deterministic_allocation() {
    polity::test::section("deterministic allocation");

    polity::World first;
    polity::World second;
    std::vector<polity::PersonId> first_people;
    std::vector<polity::PersonId> second_people;
    std::vector<polity::HouseholdId> first_households;
    std::vector<polity::HouseholdId> second_households;

    for (polity::PersonId::value_type index = 0; index < 16; ++index) {
        const auto birth = polity::Time{static_cast<polity::Time::value_type>(index) - 8};
        const auto person_a = first.create_person("person", birth);
        const auto person_b = second.create_person("other", birth);
        const auto household_a = first.create_household("house");
        const auto household_b = second.create_household("other house");

        POLITY_CHECK(person_a == person_b);
        POLITY_CHECK(household_a == household_b);
        POLITY_CHECK(person_a.value() == index + 1);
        POLITY_CHECK(household_a.value() == index + 1);
        POLITY_CHECK(person_a.value() == household_a.value());
        first_people.push_back(person_a);
        second_people.push_back(person_b);
        first_households.push_back(household_a);
        second_households.push_back(household_b);
    }

    POLITY_CHECK(first_people == second_people);
    POLITY_CHECK(first_households == second_households);
    POLITY_CHECK(first.person_count() == std::size_t{16});
    POLITY_CHECK(second.household_count() == std::size_t{16});
}

void test_independent_identifier_spaces() {
    polity::test::section("independent identifier spaces");

    static_assert(!std::is_invocable_v<decltype(&polity::World::find_person),
                                       const polity::World&, polity::HouseholdId>);
    static_assert(!std::is_invocable_v<decltype(&polity::World::find_household),
                                       const polity::World&, polity::PersonId>);
    static_assert(std::is_invocable_v<decltype(&polity::World::find_person),
                                      const polity::World&, polity::PersonId>);
    static_assert(std::is_invocable_v<decltype(&polity::World::find_household),
                                      const polity::World&, polity::HouseholdId>);

    polity::World world;
    const auto person = world.create_person("Edwin Marlow", polity::Time{-1200});
    const auto household = world.create_household("Marlow");
    const auto later = world.create_person("Ilya Voss", polity::Time{4});

    POLITY_CHECK(person == polity::PersonId{1});
    POLITY_CHECK(later == polity::PersonId{2});
    POLITY_CHECK(household == polity::HouseholdId{1});
    POLITY_CHECK(world.find_person(person)->name() == "Edwin Marlow");
    POLITY_CHECK(world.find_household(household)->name() == "Marlow");
    POLITY_CHECK(world.find_person(later)->name() == "Ilya Voss");
    POLITY_CHECK(world.person_count() == std::size_t{2});
    POLITY_CHECK(world.household_count() == std::size_t{1});
}

void test_independent_worlds() {
    polity::test::section("independent worlds");

    polity::World left;
    polity::World right;
    const auto left_person = left.create_person("Edwin Marlow", polity::Time{-1200});
    const auto right_person = right.create_person("Ilya Voss", polity::Time{40});
    const auto left_household = left.create_household("Marlow");

    POLITY_CHECK(left_person == right_person);
    POLITY_CHECK(left.find_person(left_person) != right.find_person(right_person));
    POLITY_CHECK(left.find_person(left_person)->name() == "Edwin Marlow");
    POLITY_CHECK(right.find_person(right_person)->name() == "Ilya Voss");
    POLITY_CHECK(right.find_household(left_household) == nullptr);
    POLITY_CHECK(left.household_count() == std::size_t{1});
    POLITY_CHECK(right.household_count() == std::size_t{0});
    POLITY_CHECK(right.person_count() == std::size_t{1});

    polity::World copy = left;
    const auto extra = copy.create_person("Ada", polity::Time{1});
    POLITY_CHECK(left.person_count() == std::size_t{1});
    POLITY_CHECK(copy.person_count() == std::size_t{2});
    POLITY_CHECK(left.find_person(extra) == nullptr);
    POLITY_CHECK(copy.find_person(left_person)->name() == "Edwin Marlow");
    POLITY_CHECK(copy.find_person(left_person) != left.find_person(left_person));
    POLITY_CHECK(copy.find_household(left_household)->name() == "Marlow");

    polity::World moved = std::move(copy);
    POLITY_CHECK(moved.person_count() == std::size_t{2});
    POLITY_CHECK(moved.find_person(extra)->name() == "Ada");
    POLITY_CHECK(moved.find_household(left_household)->name() == "Marlow");
}

void test_invalid_lookups() {
    polity::test::section("invalid lookups");

    polity::World world;
    const auto huge_person = polity::PersonId{
        std::numeric_limits<polity::PersonId::value_type>::max()};
    const auto huge_household = polity::HouseholdId{
        std::numeric_limits<polity::HouseholdId::value_type>::max()};

    POLITY_CHECK(world.find_person(polity::PersonId{}) == nullptr);
    POLITY_CHECK(world.find_person(polity::PersonId{0}) == nullptr);
    POLITY_CHECK(world.find_person(polity::PersonId{1}) == nullptr);
    POLITY_CHECK(world.find_person(huge_person) == nullptr);
    POLITY_CHECK(world.find_household(polity::HouseholdId{}) == nullptr);
    POLITY_CHECK(world.find_household(huge_household) == nullptr);

    const auto person = world.create_person("Edwin Marlow", polity::Time{5});
    const auto household = world.create_household("Marlow");
    POLITY_CHECK(world.find_person(person) != nullptr);
    POLITY_CHECK(world.find_household(household) != nullptr);
    POLITY_CHECK(world.find_person(polity::PersonId{2}) == nullptr);
    POLITY_CHECK(world.find_household(polity::HouseholdId{2}) == nullptr);
    POLITY_CHECK(world.find_person(huge_person) == nullptr);
    POLITY_CHECK(world.find_household(huge_household) == nullptr);
}

void test_deterministic_iteration() {
    polity::test::section("deterministic iteration");

    polity::World first;
    polity::World second;
    const polity::Time births[] = {polity::Time{-3}, polity::Time{0}, polity::Time{9}};
    const char* names[] = {"Ada", "Edwin Marlow", "Ilya Voss"};
    const char* households[] = {"North", "Marlow", "North"};

    for (std::size_t index = 0; index < 3; ++index) {
        (void)first.create_person(names[index], births[index]);
        (void)second.create_person(names[index], births[index]);
        (void)first.create_household(households[index]);
        (void)second.create_household(households[index]);
    }

    std::vector<std::string> first_names;
    std::vector<polity::Time> first_births;
    std::vector<polity::PersonId> first_ids;
    first.for_each_person([&](polity::PersonId id, const polity::Person& person) {
        POLITY_CHECK(first.find_person(id) == &person);
        first_ids.push_back(id);
        first_names.push_back(person.name());
        first_births.push_back(person.birth_time());
    });

    std::vector<std::string> second_names;
    std::vector<polity::PersonId> second_ids;
    second.for_each_person([&](polity::PersonId id, const polity::Person& person) {
        second_ids.push_back(id);
        second_names.push_back(person.name());
        POLITY_CHECK(person.birth_time() == first_births[second_names.size() - 1]);
    });

    POLITY_CHECK(first_ids == second_ids);
    POLITY_CHECK(first_names == second_names);
    POLITY_CHECK(first_ids.size() == std::size_t{3});
    POLITY_CHECK(first_ids[0] == polity::PersonId{1});
    POLITY_CHECK(first_ids[2] == polity::PersonId{3});
    POLITY_CHECK(first_births[0] == polity::Time{-3});
    POLITY_CHECK(first_births[2] == polity::Time{9});

    std::vector<std::string> first_household_names;
    std::vector<polity::HouseholdId> first_household_ids;
    first.for_each_household(
        [&](polity::HouseholdId id, const polity::Household& household) {
            POLITY_CHECK(first.find_household(id) == &household);
            first_household_ids.push_back(id);
            first_household_names.push_back(household.name());
        });
    std::vector<std::string> second_household_names;
    second.for_each_household(
        [&](polity::HouseholdId, const polity::Household& household) {
            second_household_names.push_back(household.name());
        });

    POLITY_CHECK(first_household_names == second_household_names);
    POLITY_CHECK(first_household_ids[0] == polity::HouseholdId{1});
    POLITY_CHECK(first_household_ids[2] == polity::HouseholdId{3});
    POLITY_CHECK(first_household_names[0] == "North");
    POLITY_CHECK(first_household_names[2] == "North");
}

void test_retrieval_after_expansion() {
    polity::test::section("retrieval after expansion");

    polity::World world;
    const auto first = world.create_person("First", polity::Time{-5});
    const auto home = world.create_household("First house");
    const auto person_address =
        reinterpret_cast<std::uintptr_t>(world.find_person(first));
    const auto household_address =
        reinterpret_cast<std::uintptr_t>(world.find_household(home));

    for (int index = 0; index < 256; ++index) {
        (void)world.create_person("later", polity::Time{index});
        (void)world.create_household("later house");
    }

    const polity::Person* found_person = world.find_person(first);
    const polity::Household* found_household = world.find_household(home);
    POLITY_CHECK(found_person != nullptr);
    POLITY_CHECK(found_household != nullptr);
    if (found_person != nullptr && found_household != nullptr) {
        POLITY_CHECK(found_person->name() == "First");
        POLITY_CHECK(found_person->birth_time() == polity::Time{-5});
        POLITY_CHECK(found_household->name() == "First house");
        POLITY_CHECK(reinterpret_cast<std::uintptr_t>(found_person) != person_address);
        POLITY_CHECK(reinterpret_cast<std::uintptr_t>(found_household) !=
                     household_address);
    }
    POLITY_CHECK(world.person_count() == std::size_t{257});
    POLITY_CHECK(world.household_count() == std::size_t{257});
    POLITY_CHECK(world.find_person(polity::PersonId{257})->name() == "later");
    POLITY_CHECK(world.find_household(polity::HouseholdId{2})->name() == "later house");
}

void test_large_population() {
    polity::test::section("large population");

    constexpr int population = 10000;
    polity::World world;
    std::vector<polity::PersonId> people;
    std::vector<polity::HouseholdId> households;
    people.reserve(static_cast<std::size_t>(population));
    households.reserve(static_cast<std::size_t>(population));

    for (int index = 0; index < population; ++index) {
        const auto birth =
            polity::Time{static_cast<polity::Time::value_type>(index) - 4000};
        const auto person = world.create_person("person-" + std::to_string(index), birth);
        const auto household =
            world.create_household("household-" + std::to_string(index));
        POLITY_CHECK(person.value() ==
                     static_cast<polity::PersonId::value_type>(index + 1));
        POLITY_CHECK(household.value() ==
                     static_cast<polity::HouseholdId::value_type>(index + 1));
        people.push_back(person);
        households.push_back(household);
    }

    POLITY_CHECK(world.person_count() == static_cast<std::size_t>(population));
    POLITY_CHECK(world.household_count() == static_cast<std::size_t>(population));

    std::size_t seen_people = 0;
    world.for_each_person([&](polity::PersonId id, const polity::Person& person) {
        POLITY_CHECK(id == people[seen_people]);
        POLITY_CHECK(&person == world.find_person(id));
        POLITY_CHECK(person.name() == "person-" + std::to_string(seen_people));
        POLITY_CHECK(person.birth_time() ==
                     polity::Time{static_cast<polity::Time::value_type>(seen_people) -
                                  4000});
        ++seen_people;
    });
    POLITY_CHECK(seen_people == world.person_count());

    std::size_t seen_households = 0;
    world.for_each_household(
        [&](polity::HouseholdId id, const polity::Household& household) {
            POLITY_CHECK(id == households[seen_households]);
            POLITY_CHECK(&household == world.find_household(id));
            POLITY_CHECK(household.name() ==
                         "household-" + std::to_string(seen_households));
            ++seen_households;
        });
    POLITY_CHECK(seen_households == world.household_count());

    const polity::Person* earliest = world.find_person(people.front());
    const polity::Person* latest = world.find_person(people.back());
    POLITY_CHECK(earliest != nullptr && earliest->birth_time() == polity::Time{-4000});
    POLITY_CHECK(latest != nullptr && latest->name() == "person-9999");
    POLITY_CHECK(world.find_household(households.front())->name() == "household-0");
    POLITY_CHECK(world.find_household(households.back())->name() == "household-9999");
}

}  // namespace

int main() {
    test_time_values();
    test_empty_world();
    test_person_creation_and_lookup();
    test_household_creation_and_lookup();
    test_negative_birth_times();
    test_duplicate_names();
    test_deterministic_allocation();
    test_independent_identifier_spaces();
    test_independent_worlds();
    test_invalid_lookups();
    test_deterministic_iteration();
    test_retrieval_after_expansion();
    test_large_population();
    return polity::test::finish("world_test");
}
