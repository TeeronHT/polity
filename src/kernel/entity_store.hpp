#ifndef POLITY_KERNEL_ENTITY_STORE_HPP
#define POLITY_KERNEL_ENTITY_STORE_HPP

#include <concepts>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace polity {

// Contiguous store of one concrete entity type.
//
// insert() allocates identifiers in increasing order, starting at 1.
// The identifier of an entity is its insertion position plus one. Identifiers
// are never reused. This store does not delete entities, so that mapping stays
// dense: an identifier is present exactly when it is valid and its value is
// less than or equal to size().
//
// Iteration follows identifier order, which is insertion order, and is
// deterministic for a given sequence of inserts. The entity at iteration
// position n (from zero) has identifier value n + 1.
//
// Identifiers are derived from that position. They are not stored inside
// entities. for_each() is the way to visit an entity together with its
// identifier. begin() and end() visit entities alone, in the same order.
//
// Pointers, references, and iterators into the store are invalidated when
// insert() or reserve() reallocates the underlying vector. Identifiers stay
// valid across reallocation. Persistent relationships must store identifiers,
// not pointers or references to entities. A for_each callback must not keep
// a reference to an entity past an insert or reserve that reallocates.
//
// Id must look like EntityId:
//   - Id::value_type is an unsigned integer no wider than std::size_t
//   - Id{} and a value of zero are invalid (is_valid() == false)
//   - Id(value_type) is an explicit constructor
//   - value() returns the stored integer
template <typename Id, typename Entity>
class EntityStore final {
public:
    using id_type = Id;
    using entity_type = Entity;
    using size_type = std::size_t;
    using iterator = typename std::vector<Entity>::iterator;
    using const_iterator = typename std::vector<Entity>::const_iterator;

    static_assert(std::unsigned_integral<typename Id::value_type>,
                  "EntityStore identifiers must use an unsigned integer value");
    static_assert(sizeof(typename Id::value_type) <= sizeof(size_type),
                  "EntityStore identifier values must fit in size_type");

    [[nodiscard]] size_type size() const noexcept { return entities_.size(); }

    [[nodiscard]] bool empty() const noexcept { return entities_.empty(); }

    [[nodiscard]] size_type capacity() const noexcept {
        return entities_.capacity();
    }

    // Requests room for at least `capacity` entities. Pointers, references,
    // and iterators are invalidated only when this reallocates.
    void reserve(size_type capacity) { entities_.reserve(capacity); }

    // Appends a copy or move of `entity` and returns its identifier.
    // May reallocate, which invalidates pointers, references, and iterators.
    // Throws std::overflow_error if every valid identifier is already in use.
    // That failure happens before the store is modified.
    [[nodiscard]] Id insert(Entity entity) {
        using value_type = typename Id::value_type;
        if (entities_.size() == std::numeric_limits<value_type>::max()) {
            throw std::overflow_error(
                "polity::EntityStore identifier space exhausted");
        }

        entities_.push_back(std::move(entity));
        return Id{static_cast<value_type>(entities_.size())};
    }

    [[nodiscard]] bool contains(Id id) const noexcept {
        if (!id.is_valid()) {
            return false;
        }
        return static_cast<size_type>(id.value()) <= entities_.size();
    }

    // Returns nullptr when `id` is invalid or not in this store.
    // A non-null pointer is invalidated by a later reallocation.
    [[nodiscard]] Entity* find(Id id) noexcept {
        if (!contains(id)) {
            return nullptr;
        }
        return &entities_[static_cast<size_type>(id.value()) - 1];
    }

    [[nodiscard]] const Entity* find(Id id) const noexcept {
        if (!contains(id)) {
            return nullptr;
        }
        return &entities_[static_cast<size_type>(id.value()) - 1];
    }

    [[nodiscard]] iterator begin() noexcept { return entities_.begin(); }
    [[nodiscard]] iterator end() noexcept { return entities_.end(); }

    [[nodiscard]] const_iterator begin() const noexcept {
        return entities_.begin();
    }
    [[nodiscard]] const_iterator end() const noexcept {
        return entities_.end();
    }

    // Calls function(id, entity) once per entity, in identifier order.
    // The entity argument refers to storage inside this store.
    template <typename Function>
    void for_each(Function&& function) {
        for (size_type index = 0; index < entities_.size(); ++index) {
            function(Id{static_cast<typename Id::value_type>(index + 1)},
                     entities_[index]);
        }
    }

    template <typename Function>
    void for_each(Function&& function) const {
        for (size_type index = 0; index < entities_.size(); ++index) {
            function(Id{static_cast<typename Id::value_type>(index + 1)},
                     entities_[index]);
        }
    }

private:
    std::vector<Entity> entities_;
};

}  // namespace polity

#endif
