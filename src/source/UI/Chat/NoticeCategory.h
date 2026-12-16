#pragma once

#include <cstdint>

// Equilibrium notice categories. The server marks a 0x0D notice with a
// four-character ASCII code in the packet's Color field (bytes 8..11), which the
// stock client ignores for the blue (1) and golden (0) notice types. A
// category only picks the line colour; the text is shown as sent.
namespace UI::Chat
{
enum class NoticeCategory : std::uint8_t
{
    None,
    Experience,
    Zen,
    Hunter,
    SpiritCoinLarge,
    Jewel,
    Excellent,
    Socket,
    Ancient,
    Event,
    Quest,
    Reset,
    Upgrade,
    RareMonster,
    Boss,
    PvP,
};

struct NoticeColor
{
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

// Reads the category code from the raw Color field as it lies in the packet.
[[nodiscard]] NoticeCategory ParseNoticeCategory(std::uint32_t rawColorField);

// The text colour of a category; None keeps the caller's default colour.
[[nodiscard]] bool TryGetNoticeColor(NoticeCategory category, NoticeColor& color);
} // namespace UI::Chat
