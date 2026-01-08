#pragma once

#include <cstdint>
#include <random>

template <typename T>
struct Vec2 {
    T x{};
    T y{};

    Vec2() = default;
    Vec2(T x_, T y_) : x(x_), y(y_) {}

    template <typename U>
    Vec2& operator+=(const Vec2<U>& other) {
        x += other.x;
        y += other.y;
        return *this;
    }
    template <typename U>
    Vec2 operator+(const Vec2<U>& other) const {
        Vec2 result = *this;
        result += other;
        return result;
    }
    template <typename U>
    Vec2& operator-=(const Vec2<U>& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    template <typename U>
    Vec2 operator-(const Vec2<U>& other) const {
        Vec2 result = *this;
        result -= other;
        return result;
    }
    template <typename U>
    bool operator==(const Vec2<U>& other) const {
        return x == other.x && y == other.y;
    }
};

template <typename T>
struct Vec2Hash {
    std::size_t operator()(const Vec2<T>& v) const noexcept {
        return std::hash<T>()(v.x) ^ (std::hash<T>()(v.y) << 1);
    }
};

using uuid = uint64_t;

inline uuid GenUuid64() {
    static std::random_device rd;
    static std::mt19937_64 rng(rd());
    static std::uniform_int_distribution<uint64_t> dist;
    return dist(rng);
}
