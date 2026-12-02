#include "check.hpp"
#include "identity/entity_ids.hpp"
#include "kernel/entity_store.hpp"

#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

struct Marker {
    int label = 0;
};

struct MoveOnlyMarker {
    std::unique_ptr<int> label;
};

struct ExhaustionTag {};

using ExhaustionId = polity::EntityId<ExhaustionTag, std::uint8_t>;

void test_empty_store() {
    polity::test::section("empty store");

    polity::EntityStore<polity::PersonId, Marker> store;
    const polity::EntityStore<polity::PersonId, Marker>& readonly = store;

    POLITY_CHECK(store.empty());
    POLITY_CHECK(store.size() == std::size_t{0});
    POLITY_CHECK(store.begin() == store.end());
    POLITY_CHECK(readonly.begin() == readonly.end());
    POLITY_CHECK(!store.contains(polity::PersonId::invalid()));
    POLITY_CHECK(!store.contains(polity::PersonId{1}));
    POLITY_CHECK(store.find(polity::PersonId{1}) == nullptr);
    POLITY_CHECK(readonly.find(polity::PersonId::invalid()) == nullptr);

    bool visited = false;
    for (const Marker& marker : readonly) {
        (void)marker;
        visited = true;
    }
    POLITY_CHECK(!visited);
}

void test_insert_and_retrieve() {
    polity::test::section("insert and retrieve");

    polity::EntityStore<polity::SettlementId, Marker> store;
    const Marker original{11};
    const polity::SettlementId first = store.insert(original);
    const polity::SettlementId second = store.insert(Marker{22});

    POLITY_CHECK(original.label == 11);
    POLITY_CHECK(first == polity::SettlementId{1});
    POLITY_CHECK(second == polity::SettlementId{2});
    POLITY_CHECK(first < second);
    POLITY_CHECK(store.size() == std::size_t{2});
    POLITY_CHECK(!store.empty());
    POLITY_CHECK(store.contains(first));
    POLITY_CHECK(store.contains(second));

    const Marker* found_first = store.find(first);
    Marker* found_second = store.find(second);
    POLITY_CHECK(found_first != nullptr && found_first->label == 11);
    POLITY_CHECK(found_second != nullptr && found_second->label == 22);

    found_second->label = 23;
    POLITY_CHECK(store.find(second)->label == 23);

    const polity::EntityStore<polity::SettlementId, Marker>& readonly = store;
    const Marker* const_found = readonly.find(first);
    POLITY_CHECK(readonly.contains(second));
    POLITY_CHECK(const_found != nullptr && const_found->label == 11);
}

void test_invalid_identifiers() {
    polity::test::section("invalid identifiers");

    polity::EntityStore<polity::AssetId, Marker> store;
    const auto missing = polity::AssetId::invalid();
    const auto zero = polity::AssetId{0};
    const auto not_yet = polity::AssetId{1};
    const auto huge = polity::AssetId{
        std::numeric_limits<polity::AssetId::value_type>::max()};

    POLITY_CHECK(!store.contains(missing));
    POLITY_CHECK(!store.contains(zero));
    POLITY_CHECK(!store.contains(not_yet));
    POLITY_CHECK(!store.contains(huge));
    POLITY_CHECK(store.find(missing) == nullptr);
    POLITY_CHECK(store.find(zero) == nullptr);
    POLITY_CHECK(store.find(not_yet) == nullptr);
    POLITY_CHECK(store.find(huge) == nullptr);

    const auto id = store.insert(Marker{3});
    POLITY_CHECK(store.contains(id));
    POLITY_CHECK(store.find(id) != nullptr && store.find(id)->label == 3);
    POLITY_CHECK(!store.contains(polity::AssetId{2}));
    POLITY_CHECK(store.find(polity::AssetId{2}) == nullptr);
    POLITY_CHECK(!store.contains(huge));
    POLITY_CHECK(store.find(huge) == nullptr);
}

void test_identifier_allocation() {
    polity::test::section("identifier allocation");

    polity::EntityStore<polity::PersonId, Marker> first;
    polity::EntityStore<polity::PersonId, Marker> second;
    std::vector<polity::PersonId> first_ids;
    std::vector<polity::PersonId> second_ids;
    polity::PersonId previous = polity::PersonId::invalid();

    for (polity::PersonId::value_type index = 0; index < 32; ++index) {
        const auto left = first.insert(Marker{static_cast<int>(index)});
        const auto right = second.insert(Marker{static_cast<int>(index) + 1000});
        first_ids.push_back(left);
        second_ids.push_back(right);

        POLITY_CHECK(left.is_valid());
        POLITY_CHECK(previous < left);
        POLITY_CHECK(left.value() == index + 1);
        POLITY_CHECK(left == right);
        POLITY_CHECK(first.find(left) != second.find(right));
        previous = left;
    }

    POLITY_CHECK(first_ids == second_ids);
    POLITY_CHECK(first.size() == std::size_t{32});
    POLITY_CHECK(second.size() == std::size_t{32});
    POLITY_CHECK(first.find(first_ids.front())->label == 0);
    POLITY_CHECK(second.find(second_ids.back())->label == 1031);
}

void test_independent_identifier_types() {
    polity::test::section("independent identifier types");

    polity::EntityStore<polity::PersonId, Marker> people;
    polity::EntityStore<polity::HouseholdId, Marker> households;
    const auto person = people.insert(Marker{1});
    const auto household = households.insert(Marker{2});

    POLITY_CHECK(person.value() == household.value());
    POLITY_CHECK(people.size() == std::size_t{1});
    POLITY_CHECK(households.size() == std::size_t{1});
    POLITY_CHECK(people.find(person)->label == 1);
    POLITY_CHECK(households.find(household)->label == 2);
    POLITY_CHECK(people.find(person) != nullptr);
    POLITY_CHECK(households.find(household) != nullptr);
}

void test_deterministic_iteration() {
    polity::test::section("deterministic iteration");

    polity::EntityStore<polity::PersonId, Marker> first;
    polity::EntityStore<polity::PersonId, Marker> second;
    std::vector<int> expected;
    for (int label = 0; label < 8; ++label) {
        (void)first.insert(Marker{label});
        (void)second.insert(Marker{label});
        expected.push_back(label);
    }

    const polity::EntityStore<polity::PersonId, Marker>& readonly = first;
    std::vector<int> seen_first;
    for (const Marker& marker : readonly) {
        seen_first.push_back(marker.label);
    }
    std::vector<int> seen_second;
    for (const Marker& marker : second) {
        seen_second.push_back(marker.label);
    }

    POLITY_CHECK(seen_first == expected);
    POLITY_CHECK(seen_second == expected);

    std::size_t index = 0;
    for (const Marker& marker : first) {
        const auto id = polity::PersonId{
            static_cast<polity::PersonId::value_type>(index + 1)};
        const Marker* found = first.find(id);
        POLITY_CHECK(found != nullptr && found->label == marker.label);
        POLITY_CHECK(marker.label == static_cast<int>(index));
        ++index;
    }
    POLITY_CHECK(index == first.size());
}

void test_retrieval_after_expansion() {
    polity::test::section("retrieval after expansion");

    polity::EntityStore<polity::PersonId, Marker> store;
    const auto first = store.insert(Marker{10});
    const auto second = store.insert(Marker{20});
    const auto address_before =
        reinterpret_cast<std::uintptr_t>(store.find(first));
    const auto capacity_before = store.capacity();

    while (store.size() <= capacity_before) {
        (void)store.insert(Marker{30});
    }

    const Marker* found_first = store.find(first);
    const Marker* found_second = store.find(second);
    POLITY_CHECK(found_first != nullptr);
    POLITY_CHECK(found_second != nullptr);
    if (found_first != nullptr && found_second != nullptr) {
        POLITY_CHECK(found_first->label == 10);
        POLITY_CHECK(found_second->label == 20);
        POLITY_CHECK(reinterpret_cast<std::uintptr_t>(found_first) !=
                     address_before);
    }

    std::size_t index = 0;
    for (const Marker& marker : store) {
        const auto id = polity::PersonId{
            static_cast<polity::PersonId::value_type>(index + 1)};
        const Marker* found = store.find(id);
        POLITY_CHECK(found != nullptr && found->label == marker.label);
        ++index;
    }
    POLITY_CHECK(index == store.size());
    POLITY_CHECK(store.size() > capacity_before);
}

void test_reserve() {
    polity::test::section("reserve");

    polity::EntityStore<polity::HouseholdId, Marker> store;
    store.reserve(4);
    POLITY_CHECK(store.empty());
    POLITY_CHECK(store.capacity() >= std::size_t{4});

    const auto first = store.insert(Marker{7});
    POLITY_CHECK(first == polity::HouseholdId{1});
    Marker* stable = store.find(first);
    POLITY_CHECK(stable != nullptr);

    const auto reserved = store.capacity();
    while (store.size() < reserved) {
        (void)store.insert(Marker{8});
    }

    POLITY_CHECK(store.find(first) == stable);
    if (stable != nullptr) {
        POLITY_CHECK(stable->label == 7);
    }
    POLITY_CHECK(store.contains(polity::HouseholdId{
        static_cast<polity::HouseholdId::value_type>(store.size())}));
    POLITY_CHECK(!store.contains(polity::HouseholdId{
        static_cast<polity::HouseholdId::value_type>(store.size() + 1)}));
}

void test_value_semantics() {
    polity::test::section("value semantics");

    polity::EntityStore<polity::OrganizationId, Marker> store;
    const auto id = store.insert(Marker{4});
    auto copy = store;

    POLITY_CHECK(copy.size() == store.size());
    POLITY_CHECK(copy.contains(id));
    POLITY_CHECK(copy.find(id) != store.find(id));
    POLITY_CHECK(copy.find(id)->label == 4);

    const auto extra = copy.insert(Marker{5});
    POLITY_CHECK(extra == polity::OrganizationId{2});
    POLITY_CHECK(copy.size() == std::size_t{2});
    POLITY_CHECK(store.size() == std::size_t{1});
    POLITY_CHECK(!store.contains(extra));
    POLITY_CHECK(store.find(id)->label == 4);

    auto moved = std::move(copy);
    POLITY_CHECK(moved.contains(id));
    POLITY_CHECK(moved.contains(extra));
    POLITY_CHECK(moved.find(extra)->label == 5);
}

void test_move_only_entity() {
    polity::test::section("move-only entity");

    polity::EntityStore<polity::AssetId, MoveOnlyMarker> store;
    MoveOnlyMarker marker;
    marker.label = std::make_unique<int>(42);
    const auto id = store.insert(std::move(marker));

    POLITY_CHECK(marker.label == nullptr);
    const MoveOnlyMarker* found = store.find(id);
    POLITY_CHECK(found != nullptr && found->label != nullptr &&
                 *found->label == 42);
    POLITY_CHECK(id == polity::AssetId{1});
}

void test_identifier_exhaustion() {
    polity::test::section("identifier exhaustion");

    polity::EntityStore<ExhaustionId, Marker> store;
    for (int label = 0; label < 255; ++label) {
        const auto id = store.insert(Marker{label});
        POLITY_CHECK(id == ExhaustionId{static_cast<std::uint8_t>(label + 1)});
    }

    POLITY_CHECK(store.size() == std::size_t{255});
    POLITY_CHECK(store.contains(ExhaustionId{1}));
    POLITY_CHECK(store.contains(ExhaustionId{255}));
    POLITY_CHECK(store.find(ExhaustionId{1})->label == 0);
    POLITY_CHECK(store.find(ExhaustionId{255})->label == 254);

    bool first_insert_threw = false;
    try {
        (void)store.insert(Marker{1000});
    } catch (const std::overflow_error&) {
        first_insert_threw = true;
    }
    POLITY_CHECK(first_insert_threw);
    POLITY_CHECK(store.size() == std::size_t{255});

    bool second_insert_threw = false;
    try {
        (void)store.insert(Marker{1001});
    } catch (const std::overflow_error&) {
        second_insert_threw = true;
    }
    POLITY_CHECK(second_insert_threw);
    POLITY_CHECK(store.size() == std::size_t{255});
    POLITY_CHECK(!store.contains(ExhaustionId{0}));
    POLITY_CHECK(store.find(ExhaustionId{1})->label == 0);
    POLITY_CHECK(store.find(ExhaustionId{255})->label == 254);
}

void test_for_each_pairs_derived_identifiers() {
    polity::test::section("for_each identifiers");

    polity::EntityStore<polity::PersonId, Marker> store;
    int visits = 0;
    store.for_each([&](polity::PersonId, Marker&) { ++visits; });
    POLITY_CHECK(visits == 0);

    const auto first = store.insert(Marker{1});
    const auto second = store.insert(Marker{2});
    std::vector<polity::PersonId> ids;

    store.for_each([&](polity::PersonId id, Marker& marker) {
        POLITY_CHECK(&marker == store.find(id));
        ids.push_back(id);
        marker.label += 10;
    });

    POLITY_CHECK(ids.size() == std::size_t{2});
    POLITY_CHECK(ids[0] == first);
    POLITY_CHECK(ids[1] == second);
    POLITY_CHECK(store.find(first)->label == 11);
    POLITY_CHECK(store.find(second)->label == 12);

    const polity::EntityStore<polity::PersonId, Marker>& readonly = store;
    std::vector<int> labels;
    readonly.for_each([&](polity::PersonId id, const Marker& marker) {
        POLITY_CHECK(&marker == readonly.find(id));
        labels.push_back(marker.label);
    });
    POLITY_CHECK(labels.size() == std::size_t{2});
    POLITY_CHECK(labels[0] == 11);
    POLITY_CHECK(labels[1] == 12);
}

}  // namespace

int main() {
    test_empty_store();
    test_insert_and_retrieve();
    test_invalid_identifiers();
    test_identifier_allocation();
    test_independent_identifier_types();
    test_deterministic_iteration();
    test_retrieval_after_expansion();
    test_reserve();
    test_value_semantics();
    test_move_only_entity();
    test_identifier_exhaustion();
    test_for_each_pairs_derived_identifiers();
    return polity::test::finish("entity_store_test");
}
