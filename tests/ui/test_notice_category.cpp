#include "doctest.h"

#include "UI/Chat/NoticeCategory.h"

#include <cstdint>
#include <cstring>

namespace
{
std::uint32_t RawField(const char (&code)[5])
{
    std::uint32_t raw = 0;
    std::memcpy(&raw, code, sizeof(raw));
    return raw;
}
} // namespace

TEST_CASE("Notice category codes are read from the packet's Color bytes [ui][chat]")
{
    CHECK(UI::Chat::ParseNoticeCategory(RawField("EXC0")) == UI::Chat::NoticeCategory::Excellent);
    CHECK(UI::Chat::ParseNoticeCategory(RawField("PVP0")) == UI::Chat::NoticeCategory::PvP);
    CHECK(UI::Chat::ParseNoticeCategory(RawField("SPC5")) == UI::Chat::NoticeCategory::SpiritCoinLarge);
}

TEST_CASE("The stock OpenMU zero prefix keeps the default notice style [ui][chat]")
{
    const UI::Chat::NoticeCategory category = UI::Chat::ParseNoticeCategory(RawField("0000"));
    CHECK(category == UI::Chat::NoticeCategory::None);
    UI::Chat::NoticeColor color{};
    CHECK_FALSE(UI::Chat::TryGetNoticeColor(category, color));
}

TEST_CASE("Rarity categories match the item tooltip palette [ui][chat]")
{
    UI::Chat::NoticeColor excellent{};
    UI::Chat::NoticeColor ancient{};
    REQUIRE(UI::Chat::TryGetNoticeColor(UI::Chat::NoticeCategory::Excellent, excellent));
    REQUIRE(UI::Chat::TryGetNoticeColor(UI::Chat::NoticeCategory::Ancient, ancient));
    CHECK(excellent.g == 255);
    CHECK(ancient.b > ancient.r);
}
