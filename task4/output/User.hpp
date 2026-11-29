#pragma once

#include <cstdint>
#include <ostream>
#include <array>

namespace model {

struct User {
    std::uint32_t id{0};
    std::int32_t age{-1};
    bool is_active{false};
    std::array<char, 32> login{};

    User() = default;
    int process(std::int32_t mode = 0, std::uint32_t retries = 3);
    void reset();
};

bool operator==(const User& lhs, const User& rhs);
bool operator!=(const User& lhs, const User& rhs);
std::ostream& operator<<(std::ostream& os, const User& value);

} // namespace model
