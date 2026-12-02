#ifndef POLITY_IDENTITY_ENTITY_IDS_HPP
#define POLITY_IDENTITY_ENTITY_IDS_HPP

#include "kernel/entity_id.hpp"

namespace polity {
namespace detail {

struct PersonIdTag {};
struct HouseholdIdTag {};
struct OrganizationIdTag {};
struct AssetIdTag {};
struct SettlementIdTag {};

}  // namespace detail

// Identifiers for persistent societal entities. Each alias uses a distinct
// tag and a std::uint32_t value, so the types are not implicitly
// interchangeable. Zero is invalid. These aliases define no entity behavior.
using PersonId = EntityId<detail::PersonIdTag>;
using HouseholdId = EntityId<detail::HouseholdIdTag>;
using OrganizationId = EntityId<detail::OrganizationIdTag>;
using AssetId = EntityId<detail::AssetIdTag>;
using SettlementId = EntityId<detail::SettlementIdTag>;

}  // namespace polity

#endif
