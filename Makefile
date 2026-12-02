# Polity simulation build.
# Project headers are included from src/, for example "kernel/entity_id.hpp".

CXX      ?= c++
CXXFLAGS ?= -std=c++23 -Wall -Wextra -Wpedantic -Werror -Isrc
SAN_FLAGS := -fsanitize=address,undefined -g
BUILD    := build

TEST_BINS := $(BUILD)/entity_id_test $(BUILD)/entity_store_test $(BUILD)/world_test
SAN_BINS := $(BUILD)/entity_id_test_san $(BUILD)/entity_store_test_san $(BUILD)/world_test_san

.PHONY: all test test-san clean

all: $(TEST_BINS)

test: $(TEST_BINS)
	@failed=0; \
	for bin in $(TEST_BINS); do \
		$$bin || failed=1; \
	done; \
	exit $$failed

test-san: $(SAN_BINS)
	@failed=0; \
	for bin in $(SAN_BINS); do \
		$$bin || failed=1; \
	done; \
	exit $$failed

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/entity_id_test: tests/entity_id_test.cpp tests/check.hpp src/kernel/entity_id.hpp src/identity/entity_ids.hpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/entity_id_test.cpp -o $@

$(BUILD)/entity_store_test: tests/entity_store_test.cpp tests/check.hpp src/kernel/entity_id.hpp src/kernel/entity_store.hpp src/identity/entity_ids.hpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/entity_store_test.cpp -o $@

$(BUILD)/world_test: tests/world_test.cpp tests/check.hpp src/kernel/time.hpp src/kernel/entity_id.hpp src/kernel/entity_store.hpp src/identity/entity_ids.hpp src/population/person.hpp src/population/household.hpp src/world/world.hpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/world_test.cpp -o $@

$(BUILD)/entity_id_test_san: tests/entity_id_test.cpp tests/check.hpp src/kernel/entity_id.hpp src/identity/entity_ids.hpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) tests/entity_id_test.cpp -o $@

$(BUILD)/entity_store_test_san: tests/entity_store_test.cpp tests/check.hpp src/kernel/entity_id.hpp src/kernel/entity_store.hpp src/identity/entity_ids.hpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) tests/entity_store_test.cpp -o $@

$(BUILD)/world_test_san: tests/world_test.cpp tests/check.hpp src/kernel/time.hpp src/kernel/entity_id.hpp src/kernel/entity_store.hpp src/identity/entity_ids.hpp src/population/person.hpp src/population/household.hpp src/world/world.hpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) tests/world_test.cpp -o $@

clean:
	rm -rf $(BUILD)
