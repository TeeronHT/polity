#include "check.hpp"
#include "identity/entity_ids.hpp"

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace {

template <typename Id>
void check_id_properties() {
    static_assert(std::is_trivially_copyable_v<Id>);
    static_assert(std::is_standard_layout_v<Id>);
    static_assert(std::is_nothrow_copy_constructible_v<Id>);
    static_assert(std::is_nothrow_move_constructible_v<Id>);
    static_assert(sizeof(Id) == sizeof(typename Id::value_type));
    static_assert(sizeof(Id) == sizeof(std::uint32_t));

    constexpr Id invalid = Id::invalid();
    static_assert(!invalid.is_valid());
    static_assert(invalid.value() == 0);
    static_assert(Id{} == Id::invalid());
    static_assert(Id{0} == Id::invalid());
    static_assert(Id{1}.is_valid());
    static_assert(Id{1}.value() == 1);
    static_assert(Id::invalid() < Id{1});
    static_assert(Id{1} < Id{2});
    static_assert(Id{2} == Id{2});
    static_assert(Id{1} != Id{2});
}

template <typename Left, typename Right>
void check_not_interchangeable() {
    static_assert(!std::is_same_v<Left, Right>);
    static_assert(!std::is_convertible_v<Left, Right>);
    static_assert(!std::is_convertible_v<Right, Left>);
    static_assert(!std::is_constructible_v<Left, Right>);
    static_assert(!std::is_constructible_v<Right, Left>);
    static_assert(!std::equality_comparable_with<Left, Right>);
}

void test_domain_id_properties() {
    polity::test::section("domain identifier properties");
    check_id_properties<polity::PersonId>();
    check_id_properties<polity::HouseholdId>();
    check_id_properties<polity::OrganizationId>();
    check_id_properties<polity::AssetId>();
    check_id_properties<polity::SettlementId>();

    static_assert(!std::is_convertible_v<std::uint32_t, polity::PersonId>);
    static_assert(!std::is_convertible_v<polity::PersonId, std::uint32_t>);
    static_assert(std::is_constructible_v<polity::PersonId, std::uint32_t>);

    polity::PersonId original{4};
    polity::PersonId copy = original;
    POLITY_CHECK(copy == original);
    POLITY_CHECK(copy.value() == polity::PersonId::value_type{4});
    copy = polity::PersonId{9};
    POLITY_CHECK(original == polity::PersonId{4});
    POLITY_CHECK(copy == polity::PersonId{9});
    POLITY_CHECK(!polity::PersonId::invalid().is_valid());
}

void test_equality_and_ordering() {
    polity::test::section("equality and ordering");

    const polity::OrganizationId invalid = polity::OrganizationId::invalid();
    polity::OrganizationId previous = invalid;
    POLITY_CHECK(previous == polity::OrganizationId{0});
    POLITY_CHECK(!(previous < invalid));

    for (polity::OrganizationId::value_type value = 1; value <= 32; ++value) {
        const polity::OrganizationId current{value};
        POLITY_CHECK(current.is_valid());
        POLITY_CHECK(previous < current);
        POLITY_CHECK(current == polity::OrganizationId{value});
        POLITY_CHECK(!(current < previous));
        previous = current;
    }
}

void test_types_are_not_interchangeable() {
    polity::test::section("identifier type safety");
    check_not_interchangeable<polity::PersonId, polity::HouseholdId>();
    check_not_interchangeable<polity::PersonId, polity::OrganizationId>();
    check_not_interchangeable<polity::PersonId, polity::AssetId>();
    check_not_interchangeable<polity::PersonId, polity::SettlementId>();
    check_not_interchangeable<polity::HouseholdId, polity::OrganizationId>();
    check_not_interchangeable<polity::HouseholdId, polity::AssetId>();
    check_not_interchangeable<polity::HouseholdId, polity::SettlementId>();
    check_not_interchangeable<polity::OrganizationId, polity::AssetId>();
    check_not_interchangeable<polity::OrganizationId, polity::SettlementId>();
    check_not_interchangeable<polity::AssetId, polity::SettlementId>();
}

}  // namespace

int main() {
    test_domain_id_properties();
    test_equality_and_ordering();
    test_types_are_not_interchangeable();
    return polity::test::finish("entity_id_test");
}
