#include "NoticeCategory.h"

#include <array>

namespace UI::Chat
{
namespace
{
struct CategoryCode
{
    char code[4];
    NoticeCategory category;
};

// Codes as the server writes them (docs/plans/CHAT-NOTIFY.md in Equilibrium-Claude).
constexpr std::array<CategoryCode, 15> kCategoryCodes{{
    {{'E', 'X', 'P', '0'}, NoticeCategory::Experience},
    {{'Z', 'E', 'N', '0'}, NoticeCategory::Zen},
    {{'H', 'N', 'T', '0'}, NoticeCategory::Hunter},
    {{'S', 'P', 'C', '5'}, NoticeCategory::SpiritCoinLarge},
    {{'J', 'W', 'L', '0'}, NoticeCategory::Jewel},
    {{'E', 'X', 'C', '0'}, NoticeCategory::Excellent},
    {{'S', 'O', 'C', '0'}, NoticeCategory::Socket},
    {{'A', 'N', 'C', '0'}, NoticeCategory::Ancient},
    {{'E', 'V', 'T', '0'}, NoticeCategory::Event},
    {{'Q', 'S', 'T', '0'}, NoticeCategory::Quest},
    {{'R', 'S', 'T', '0'}, NoticeCategory::Reset},
    {{'U', 'P', 'G', '0'}, NoticeCategory::Upgrade},
    {{'R', 'A', 'R', '0'}, NoticeCategory::RareMonster},
    {{'B', 'O', 'S', '0'}, NoticeCategory::Boss},
    {{'P', 'V', 'P', '0'}, NoticeCategory::PvP},
}};

// Palette shared with the item tooltip colours, so Excellent/Ancient/Socket
// read the same in the log as in the item window.
constexpr NoticeColor kNativeBlue{100, 150, 255};
constexpr NoticeColor kYellow{255, 220, 60};
constexpr NoticeColor kExcellentGreen{80, 255, 80};
constexpr NoticeColor kSocketViolet{200, 130, 255};
constexpr NoticeColor kAncientTurquoise{60, 220, 210};
constexpr NoticeColor kAlertRed{255, 60, 50};

constexpr std::uint8_t CodeByte(std::uint32_t raw, int index)
{
    constexpr int kBitsPerByte = 8;
    return static_cast<std::uint8_t>(raw >> (index * kBitsPerByte));
}
} // namespace

NoticeCategory ParseNoticeCategory(std::uint32_t rawColorField)
{
    for (const CategoryCode& entry : kCategoryCodes)
    {
        bool same = true;
        for (int i = 0; i < 4 && same; ++i)
            same = CodeByte(rawColorField, i) == static_cast<std::uint8_t>(entry.code[i]);
        if (same)
            return entry.category;
    }
    return NoticeCategory::None;
}

bool TryGetNoticeColor(NoticeCategory category, NoticeColor& color)
{
    switch (category)
    {
    case NoticeCategory::Experience:
    case NoticeCategory::Zen:
    case NoticeCategory::Hunter:
    case NoticeCategory::Event:
    case NoticeCategory::Quest:
    case NoticeCategory::Reset:
        color = kNativeBlue;
        return true;
    case NoticeCategory::SpiritCoinLarge:
    case NoticeCategory::Jewel:
    case NoticeCategory::Upgrade:
    case NoticeCategory::RareMonster:
        color = kYellow;
        return true;
    case NoticeCategory::Excellent:
        color = kExcellentGreen;
        return true;
    case NoticeCategory::Socket:
        color = kSocketViolet;
        return true;
    case NoticeCategory::Ancient:
        color = kAncientTurquoise;
        return true;
    case NoticeCategory::Boss:
    case NoticeCategory::PvP:
        color = kAlertRed;
        return true;
    case NoticeCategory::None:
        break;
    }
    return false;
}
} // namespace UI::Chat
