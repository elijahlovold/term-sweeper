#pragma once

#include <cstdint>
#include <random>
#include <cstring>

template <typename T>
struct Vec2 {
    T x{};
    T y{};

    constexpr Vec2() = default;
    constexpr Vec2(T x_, T y_) : x(x_), y(y_) {}
    template <typename U>
    Vec2(const Vec2<U>& other)
        : x(static_cast<T>(other.x)),
          y(static_cast<T>(other.y)) {}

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
using BoardId = uuid;
using PlayerId = uuid;

inline uuid GenUuid64() {
    static std::random_device rd;
    static std::mt19937_64 rng(rd());
    static std::uniform_int_distribution<uint64_t> dist;
    return dist(rng);
}


struct ReadBuffer {
    std::vector<std::byte> data;
    size_t rd = 0;

    template<typename T>
    T read() {
        static_assert(std::is_trivially_copyable_v<T>);
        T v;
        std::memcpy(&v, data.data() + rd, sizeof(T));
        rd += sizeof(T);
        return v;
    }

    std::string read_string() {
        size_t n = read<size_t>();
        std::string s(n, '\0');
        std::memcpy(s.data(), data.data() + rd, n);
        rd += n;
        return s;
    }

    template<typename T> requires std::is_trivially_copyable_v<T>
    std::vector<T> read_vector() {
        size_t n = read<size_t>();
        std::vector<T> v(n);
        size_t n_bytes = sizeof(T) * n;
        std::memcpy(v.data(), data.data() + rd, n_bytes);
        rd += n_bytes;
        return v;
    }

    template<typename T> requires std::is_trivially_copyable_v<T>
    std::vector<std::vector<T>> read_vector2d() {
        size_t n = read<size_t>();
        std::vector<std::vector<T>> v;
        v.reserve(n);
        for (size_t i{0}; i < n; ++i) {
            v.emplace_back(read_vector<T>());
        }
        return v;
    }

    // ReadBuffer read_buffer() {
    //     size_t n = read<size_t>();
    //     ReadBuffer b;
    //     b.data.resize(n);
    //     size_t n_bytes = sizeof(std::byte) * n;
    //     std::memcpy(b.data.data(), data.data() + rd, n_bytes);
    //     rd += n_bytes;
    //     return b;
    // }
};

struct WriteBuffer {
    std::vector<std::byte> data;

    template<typename T> requires std::is_trivially_copyable_v<T>
    void write(const T& v) {
        auto p = reinterpret_cast<const std::byte*>(&v);
        data.insert(data.end(), p, p + sizeof(T));
    }

    void write(const std::string& s) {
        write<size_t>(s.size());
        data.insert(data.end(),
            reinterpret_cast<const std::byte*>(s.data()),
            reinterpret_cast<const std::byte*>(s.data()) + s.size());
    }

    template<typename T> requires std::is_trivially_copyable_v<T>
    void write(const std::vector<T>& v) {
        write<size_t>(v.size());
        size_t offset = data.size();
        size_t n_bytes = sizeof(T) * v.size();
        data.resize(offset + n_bytes);
        std::memcpy(data.data() + offset, v.data(), n_bytes);
    }

    template<typename T> requires std::is_trivially_copyable_v<T>
    void write(const std::vector<std::vector<T>>& v) {
        write<size_t>(v.size());
        for (std::vector<T> _v : v) {
            write(_v);
        }
    }
    //
    // void write(const WriteBuffer& b) {
    //     write<size_t>(b.data.size());  // write length
    //     size_t offset = data.size();
    //     size_t n_bytes = sizeof(std::byte) * b.data.size();
    //     data.resize(offset + n_bytes);  // make space
    //     std::memcpy(data.data() + offset, b.data.data(), n_bytes);
    // }
};
