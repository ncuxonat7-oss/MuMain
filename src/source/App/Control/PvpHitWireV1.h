#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace App::Control::Events::PvpWireV1
{
inline constexpr std::uint8_t Opcode = 0xEE;
inline constexpr std::uint16_t Unknown = 0xFFFF;
inline constexpr std::size_t HitSize = 42;

[[nodiscard]] constexpr auto Capability(bool enabled)
{
    return std::array<std::uint8_t, 6>{0xC1, 6, Opcode, 1, 0, static_cast<std::uint8_t>(enabled)};
}

struct Hit
{
    std::uint64_t id;
    std::uint16_t source;
    std::uint16_t target;
    std::uint16_t skill;
    std::uint64_t cast;
    std::uint16_t lane;
    std::uint32_t hp;
    std::uint32_t sd;
    std::uint32_t attributes;
    bool pet;
};

template<typename T>
[[nodiscard]] constexpr T ReadLe(std::span<const std::uint8_t> packet, std::size_t offset)
{
    std::uint64_t value = 0;
    for (std::size_t byte = 0; byte < sizeof(T); ++byte)
    {
        value |= std::uint64_t{packet[offset + byte]} << (byte * 8);
    }
    return static_cast<T>(value);
}

[[nodiscard]] constexpr std::optional<Hit> Decode(std::span<const std::uint8_t> p)
{
    if (p.size() != HitSize || p[0] != 0xC1 || p[1] != HitSize || p[2] != Opcode
        || p[3] != 1 || p[4] != 1 || p[5] > 1)
    {
        return std::nullopt;
    }

    Hit h{ReadLe<std::uint64_t>(p, 6), ReadLe<std::uint16_t>(p, 14),
          ReadLe<std::uint16_t>(p, 16), ReadLe<std::uint16_t>(p, 18),
          ReadLe<std::uint64_t>(p, 20), ReadLe<std::uint16_t>(p, 28),
          ReadLe<std::uint32_t>(p, 30), ReadLe<std::uint32_t>(p, 34),
          ReadLe<std::uint32_t>(p, 38), p[5] == 1};
    if (h.id == 0 || h.source == Unknown || h.target == Unknown || h.source == h.target
        || (h.cast == 0) != (h.lane == Unknown))
    {
        return std::nullopt;
    }
    return h;
}

[[nodiscard]] constexpr bool IsParticipant(const Hit& h, int self)
{
    return self >= 0 && ((h.source == self) != (h.target == self));
}
} // namespace App::Control::Events::PvpWireV1
