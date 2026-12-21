#pragma once
#include <utility>
#include <variant>

namespace amber8 {
enum class Error {
    InvalidFormat, UnsupportedVersion, InvalidDimensions,
    InvalidDepth, IncompleteData, BufferTooSmall
};

// The active alternative lives inline. Check the result before reading it.
template<class T>
class [[nodiscard]] Result {
    std::variant<T, Error> state_;
public:
    constexpr Result(T value) : state_(std::in_place_index<0>, std::move(value)) {}
    constexpr Result(Error error) : state_(std::in_place_index<1>, error) {}

    constexpr explicit operator bool() const noexcept { return state_.index() == 0; }
    constexpr T& value() & { return std::get<0>(state_); }
    constexpr const T& value() const & { return std::get<0>(state_); }
    constexpr T value() && { return std::get<0>(std::move(state_)); }
    constexpr Error error() const { return std::get<1>(state_); }
};
}
