// doctest unit tests for the control socket's event ring.
//
// The ring is plain bookkeeping: no window, no packets. Object names resolve
// against the client's (empty) character table here, so the shape of the JSON
// is what is asserted, not the names of live objects.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "Control events"

#include "doctest.h"

#include "App/Control/ControlEvents.h"

#include "json.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace Events = App::Control::Events;

namespace
{
// Every case starts from an empty, enabled ring with no followers.
struct RingFixture
{
    RingFixture()
    {
        Events::Reset();
        Events::SetEnabled(true);
    }

    ~RingFixture()
    {
        Events::SetEnabled(false);
        Events::Reset();
    }
};

nlohmann::json FieldsOf(const Events::Record& record)
{
    return nlohmann::json::parse(record.fields, nullptr, false);
}
} // namespace

TEST_CASE("Control events number every record and keep order [network][control-events]")
{
    const RingFixture fixture;

    CHECK(Events::LastSequence() == 0);
    CHECK(Events::Since(0).empty());

    Events::RecordScene("login");
    Events::RecordScene("character_list");
    Events::RecordScene("world");

    const std::vector<Events::Record> all = Events::Since(0);
    REQUIRE(all.size() == 3);
    CHECK(all[0].seq == 1);
    CHECK(all[1].seq == 2);
    CHECK(all[2].seq == 3);
    CHECK(Events::LastSequence() == 3);

    CHECK(FieldsOf(all[0])["scene"] == "login");
    CHECK(FieldsOf(all[2])["scene"] == "world");

    // A UTC timestamp with milliseconds, e.g. 2026-09-16T11:22:33.456Z.
    CHECK(all[0].utc.size() == 24);
    CHECK(all[0].utc.back() == 'Z');
    CHECK(all[0].utc[10] == 'T');
}

TEST_CASE("Control events return only what is newer than a sequence [network][control-events]")
{
    const RingFixture fixture;

    Events::RecordScene("login");
    Events::RecordScene("character_list");
    Events::RecordScene("world");

    const std::vector<Events::Record> afterFirst = Events::Since(1);
    REQUIRE(afterFirst.size() == 2);
    CHECK(afterFirst.front().seq == 2);

    CHECK(Events::Since(3).empty());
    CHECK(Events::Since(99).empty());
}

TEST_CASE("Control events keep the newest records across wrap-around [network][control-events]")
{
    const RingFixture fixture;

    // Two and a half rings of events: the sequence must stay strictly
    // increasing while the oldest entries are overwritten.
    const std::size_t written = Events::RingCapacity * 2 + Events::RingCapacity / 2;
    for (std::size_t index = 0; index < written; ++index)
    {
        Events::RecordStat("life", static_cast<long long>(index), 1000);
    }

    CHECK(Events::LastSequence() == written);

    const std::vector<Events::Record> retained = Events::Since(0);
    REQUIRE(retained.size() == Events::RingCapacity);
    // The spec's floor.
    CHECK(retained.size() >= 1000);

    CHECK(retained.front().seq == written - Events::RingCapacity + 1);
    CHECK(retained.back().seq == written);
    for (std::size_t index = 1; index < retained.size(); ++index)
    {
        REQUIRE(retained[index].seq == retained[index - 1].seq + 1);
    }

    // Asking from inside the retained window still cuts at the right place.
    const std::vector<Events::Record> tail = Events::Since(written - 5);
    REQUIRE(tail.size() == 5);
    CHECK(tail.front().seq == written - 4);
    CHECK(FieldsOf(tail.back())["value"] == static_cast<long long>(written - 1));
}

TEST_CASE("Control events record nothing while disabled [network][control-events]")
{
    Events::Reset();
    Events::SetEnabled(false);

    Events::RecordScene("world");
    Events::RecordHit(Events::Direction::Dealt, 1, 2, 10, 0, false, false);
    Events::RecordChat(L"someone", L"hello", "public");
    Events::RecordStat("life", 100, 1000);
    Events::RecordDrop(5, L"Jewel of Bless", 140, 130);
    Events::RecordDropGone(5, "picked");
    Events::RecordMap(0, L"Lorencia", 140, 130);
    Events::RecordViewEnter(7);
    Events::RecordViewLeave(7);
    Events::RecordParty("joined", L"test2");
    Events::RecordDeath(1, 2);
    Events::RecordDisconnect("server closed the connection");
    Events::RecordError("move", "no_path", "unreachable");

    CHECK(Events::LastSequence() == 0);
    CHECK(Events::Since(0).empty());
}

TEST_CASE("Control events describe a hit on both sides [network][control-events]")
{
    const RingFixture fixture;

    Events::RecordHit(Events::Direction::Received, 4321, 1234, 57, 3, true, false);

    const std::vector<Events::Record> recorded = Events::Since(0);
    REQUIRE(recorded.size() == 1);
    CHECK(recorded.front().name == "hit");

    const nlohmann::json fields = FieldsOf(recorded.front());
    REQUIRE_FALSE(fields.is_discarded());
    CHECK(fields["direction"] == "received");
    CHECK(fields["damage"] == 57);
    CHECK(fields["shield_damage"] == 3);
    CHECK(fields["critical"] == true);
    CHECK(fields["missed"] == false);

    REQUIRE(fields.contains("attacker"));
    REQUIRE(fields.contains("target"));
    CHECK(fields["attacker"]["id"] == 4321);
    CHECK(fields["target"]["id"] == 1234);
    for (const char* side : {"attacker", "target"})
    {
        CAPTURE(side);
        CHECK(fields[side].contains("id"));
        CHECK(fields[side].contains("name"));
        CHECK(fields[side].contains("kind"));
        // Out of view here, so the kind is honest about not knowing.
        CHECK(fields[side]["kind"] == "unknown");
    }

    Events::RecordHit(Events::Direction::Dealt, 1234, 4321, 12, 0, false, true);
    const std::vector<Events::Record> dealt = Events::Since(1);
    REQUIRE(dealt.size() == 1);
    CHECK(FieldsOf(dealt.front())["direction"] == "dealt");
    CHECK(FieldsOf(dealt.front())["missed"] == true);
}

TEST_CASE("Control events name each recorder's fields [network][control-events]")
{
    const RingFixture fixture;

    Events::RecordChat(L"test2", L"hello", "public");
    Events::RecordStat("mana", 40, 120);
    Events::RecordStat("level", 7, -1);
    Events::RecordDrop(9, L"Jewel of Bless", 140, 130);
    Events::RecordDropGone(9, "picked");
    Events::RecordMap(2, L"Devias", 10, 20);
    Events::RecordParty("joined", L"test2");
    Events::RecordDisconnect("server closed the connection");
    Events::RecordError("move", "no_path", "unreachable tile");

    const std::vector<Events::Record> recorded = Events::Since(0);
    REQUIRE(recorded.size() == 9);

    CHECK(recorded[0].name == "chat");
    CHECK(FieldsOf(recorded[0])["sender"] == "test2");
    CHECK(FieldsOf(recorded[0])["text"] == "hello");
    CHECK(FieldsOf(recorded[0])["kind"] == "public");

    CHECK(recorded[1].name == "stat");
    CHECK(FieldsOf(recorded[1])["stat"] == "mana");
    CHECK(FieldsOf(recorded[1])["value"] == 40);
    CHECK(FieldsOf(recorded[1])["max"] == 120);
    // A stat without a maximum carries no `max` rather than a fake one.
    CHECK_FALSE(FieldsOf(recorded[2]).contains("max"));

    CHECK(recorded[3].name == "drop");
    CHECK(FieldsOf(recorded[3])["id"] == 9);
    CHECK(FieldsOf(recorded[3])["item"] == "Jewel of Bless");
    CHECK(FieldsOf(recorded[3])["position"] == nlohmann::json::array({140, 130}));

    CHECK(recorded[4].name == "drop_gone");
    CHECK(FieldsOf(recorded[4])["reason"] == "picked");

    CHECK(recorded[5].name == "map");
    CHECK(FieldsOf(recorded[5])["map"] == 2);
    CHECK(FieldsOf(recorded[5])["map_name"] == "Devias");

    CHECK(recorded[6].name == "party");
    CHECK(FieldsOf(recorded[6])["change"] == "joined");

    CHECK(recorded[7].name == "disconnect");
    CHECK(FieldsOf(recorded[7])["reason"] == "server closed the connection");

    CHECK(recorded[8].name == "error");
    CHECK(FieldsOf(recorded[8])["command"] == "move");
    CHECK(FieldsOf(recorded[8])["error"] == "no_path");
}

TEST_CASE("Control events describe the steps of a trade [network][control-events]")
{
    const RingFixture fixture;

    Events::RecordTrade("requested", "testgm2Sum", "");
    Events::RecordTrade("partner_confirm", "", "checked");
    Events::RecordTrade("closed", "", "completed");

    const std::vector<Events::Record> recorded = Events::Since(0);
    REQUIRE(recorded.size() == 3);

    CHECK(recorded[0].name == "trade");
    CHECK(FieldsOf(recorded[0])["change"] == "requested");
    CHECK(FieldsOf(recorded[0])["name"] == "testgm2Sum");
    CHECK_FALSE(FieldsOf(recorded[0]).contains("state"));

    // The confirm button reports its state; the end of a trade its result.
    CHECK(FieldsOf(recorded[1])["state"] == "checked");
    CHECK_FALSE(FieldsOf(recorded[1]).contains("name"));
    CHECK(FieldsOf(recorded[2])["change"] == "closed");
    CHECK(FieldsOf(recorded[2])["result"] == "completed");
}


TEST_CASE("Hit attribution never infers an incoming source from an animation [network][control-events]")
{
    for (const bool participantRouting : {false, true})
    {
        const auto incoming = Events::AttributeHit(512, 512, participantRouting, true);
        REQUIRE(incoming);
        CHECK(incoming->direction == Events::Direction::Received);
        CHECK(incoming->attackerKey == -1);
        CHECK(incoming->evidence == Events::HitAttackerEvidence::Unknown);
    }
}

TEST_CASE("Participant routing attributes delayed outgoing damage without a live swing [network][control-events]")
{
    const auto outgoing = Events::AttributeHit(512, 514, true, false);
    REQUIRE(outgoing);
    CHECK(outgoing->direction == Events::Direction::Dealt);
    CHECK(outgoing->attackerKey == 512);
    CHECK(outgoing->evidence == Events::HitAttackerEvidence::ParticipantRouting);
    CHECK_FALSE(Events::AttributeHit(512, 514, false, false));
    CHECK_FALSE(Events::AttributeHit(512, -1, true, true));

    const auto legacy = Events::AttributeHit(512, 514, false, true);
    REQUIRE(legacy);
    CHECK(legacy->evidence == Events::HitAttackerEvidence::LocalActionHint);
}

TEST_CASE("Hit events keep separate packets and expose the evidence [network][control-events]")
{
    const RingFixture fixture;
    for (int i = 0; i < 3; ++i)
    {
        Events::RecordHit(Events::Direction::Dealt, 512, 514, 15, 140, false, false,
                          Events::HitAttackerEvidence::ParticipantRouting, 2);
    }
    Events::RecordHit(Events::Direction::Received, -1, 512, 0, 12, false, false);

    const auto events = Events::Since(0);
    REQUIRE(events.size() == 4);
    for (std::size_t i = 0; i < 3; ++i)
    {
        const auto fields = FieldsOf(events[i]);
        CHECK(fields["attacker"]["id"] == 512);
        CHECK(fields["target"]["id"] == 514);
        CHECK(fields["attacker_evidence"] == "participant_routing");
        CHECK(fields["damage_type"] == 2);
    }
    const auto incoming = FieldsOf(events[3]);
    CHECK(incoming["attacker"]["id"] == -1);
    CHECK(incoming["attacker_evidence"] == "unknown");
}

namespace
{
namespace Wire = Events::PvpWireV1;

template<typename T>
constexpr void WriteLe(std::array<std::uint8_t, Wire::HitSize>& packet, std::size_t offset, T value)
{
    for (std::size_t index = 0; index < sizeof(T); ++index)
    {
        packet[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
    }
}

constexpr auto MakeWireHit()
{
    std::array<std::uint8_t, Wire::HitSize> packet{0xC1, 42, 0xEE, 1, 1, 0};
    WriteLe(packet, 6, std::uint64_t{9007199254740993ULL});
    WriteLe(packet, 14, std::uint16_t{512});
    WriteLe(packet, 16, std::uint16_t{756});
    WriteLe(packet, 18, std::uint16_t{24});
    WriteLe(packet, 20, std::uint64_t{9007199254740995ULL});
    WriteLe(packet, 28, std::uint16_t{2});
    WriteLe(packet, 30, std::uint32_t{123456});
    WriteLe(packet, 34, std::uint32_t{789});
    return packet;
}
} // namespace

TEST_CASE("PvP wire v1 accepts only well-formed participant records [network][control-events]")
{
    static_assert(Wire::Capability(true) == std::array<std::uint8_t, 6>{0xC1, 6, 0xEE, 1, 0, 1});
    static_assert(Wire::Capability(false)[5] == 0);

    constexpr auto packet = MakeWireHit();
    const auto hit = Wire::Decode(packet);
    REQUIRE(hit.has_value());
    CHECK(hit->source == 512);
    CHECK(hit->target == 756);
    CHECK(hit->skill == 24);
    CHECK(hit->lane == 2);
    CHECK(hit->hp == 123456);
    CHECK(hit->sd == 789);
    CHECK(Wire::IsParticipant(*hit, 512));
    CHECK(Wire::IsParticipant(*hit, 756));
    CHECK_FALSE(Wire::IsParticipant(*hit, 43));

    for (std::size_t size = 0; size < packet.size(); ++size)
    {
        CAPTURE(size);
        CHECK_FALSE(Wire::Decode(std::span(packet).first(size)).has_value());
    }
    CHECK_FALSE(Wire::Decode(std::array<std::uint8_t, Wire::HitSize + 1>{}).has_value());
    for (std::size_t offset = 0; offset < 6; ++offset)
    {
        auto invalid = packet;
        invalid[offset] = 0xFF;
        CAPTURE(offset);
        CHECK_FALSE(Wire::Decode(invalid).has_value());
    }

    auto invalid = packet;
    WriteLe(invalid, 6, std::uint64_t{0});
    CHECK_FALSE(Wire::Decode(invalid).has_value());
    invalid = packet;
    WriteLe(invalid, 16, std::uint16_t{512});
    CHECK_FALSE(Wire::Decode(invalid).has_value());
    invalid = packet;
    WriteLe(invalid, 14, Wire::Unknown);
    CHECK_FALSE(Wire::Decode(invalid).has_value());
    invalid = packet;
    WriteLe(invalid, 20, std::uint64_t{0});
    CHECK_FALSE(Wire::Decode(invalid).has_value());
    invalid = packet;
    WriteLe(invalid, 28, Wire::Unknown);
    CHECK_FALSE(Wire::Decode(invalid).has_value());
}

TEST_CASE("PvP wire v1 preserves attribution and stays separate from legacy hits [network][control-events]")
{
    const RingFixture fixture;
    const auto hit = Wire::Decode(MakeWireHit());
    REQUIRE(hit.has_value());
    Events::SetEnabled(false);
    Events::RecordAuthoritativePvpHit(*hit, 512);
    CHECK(Events::Since(0).empty());
    Events::SetEnabled(true);
    Events::RecordAuthoritativePvpHit(*hit, 43);
    CHECK(Events::Since(0).empty());

    Events::RecordAuthoritativePvpHit(*hit, 512);
    Events::RecordAuthoritativePvpHit(*hit, 756);

    auto reflectedPacket = MakeWireHit();
    WriteLe(reflectedPacket, 6, std::uint64_t{9007199254740994ULL});
    WriteLe(reflectedPacket, 18, Wire::Unknown);
    WriteLe(reflectedPacket, 20, std::uint64_t{0});
    WriteLe(reflectedPacket, 28, Wire::Unknown);
    WriteLe(reflectedPacket, 38, std::uint32_t{64});
    auto reflected = Wire::Decode(reflectedPacket);
    REQUIRE(reflected.has_value());
    Events::RecordAuthoritativePvpHit(*reflected, 756);
    Events::RecordHit(Events::Direction::Received, -1, 512, 1, 0, false, false);

    const auto records = Events::Since(0);
    REQUIRE(records.size() == 4);
    CHECK(records[0].name == "pvp_hit_v1");
    CHECK(records[1].name == "pvp_hit_v1");
    CHECK(records[2].name == "pvp_hit_v1");
    CHECK(records[3].name == "hit");

    const auto outgoing = FieldsOf(records[0]);
    const auto incoming = FieldsOf(records[1]);
    const auto reflectedFields = FieldsOf(records[2]);
    CHECK(outgoing["attacker_evidence"] == "server_authoritative");
    CHECK(outgoing["attacker"]["id"] == 512);
    CHECK(outgoing["target"]["id"] == 756);
    CHECK(outgoing["direction"] == "dealt");
    CHECK(incoming["direction"] == "received");
    CHECK(outgoing["hit_id"] == "9007199254740993");
    CHECK(incoming["hit_id"] == outgoing["hit_id"]);
    CHECK(reflectedFields["hit_id"] == "9007199254740994");
    CHECK(outgoing["cast_id"] == "9007199254740995");
    CHECK(outgoing["skill_id"] == 24);
    CHECK(outgoing["projectile_index"] == 2);
    CHECK(outgoing["damage"] == 123456);
    CHECK(outgoing["shield_damage"] == 789);
    CHECK(reflectedFields["damage_attributes"] == 64);
    CHECK(reflectedFields["skill_id"].is_null());
    CHECK(reflectedFields["cast_id"].is_null());
    CHECK(reflectedFields["projectile_index"].is_null());
    CHECK_FALSE(FieldsOf(records[3]).contains("hit_id"));
}
