#ifndef POLITY_TESTS_CHECK_HPP
#define POLITY_TESTS_CHECK_HPP

#include <cstdlib>
#include <iostream>
#include <source_location>
#include <string_view>

namespace polity::test {

struct CheckState {
    int failures = 0;
    int checks = 0;
    std::string_view section{"test"};
};

inline CheckState& state() {
    static CheckState current;
    return current;
}

// `name` must refer to a string with static storage, such as a literal.
inline void section(std::string_view name) { state().section = name; }

inline void check(bool condition, std::string_view expression,
                  std::source_location location = std::source_location::current()) {
    CheckState& current = state();
    ++current.checks;
    if (!condition) {
        std::cerr << location.file_name() << ":" << location.line() << " ("
                  << current.section << "): check failed: " << expression
                  << "\n";
        ++current.failures;
    }
}

inline int finish(std::string_view name) {
    const CheckState& current = state();
    if (current.failures != 0) {
        std::cerr << name << ": " << current.failures << " of " << current.checks
                  << " checks failed\n";
        return EXIT_FAILURE;
    }
    std::cout << name << ": " << current.checks << " checks passed\n";
    return EXIT_SUCCESS;
}

}  // namespace polity::test

#define POLITY_CHECK(expression) \
    ::polity::test::check(static_cast<bool>(expression), #expression)

#endif
