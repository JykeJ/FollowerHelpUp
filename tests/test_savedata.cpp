// What a save's records mean (core/SaveData.h). No Skyrim.

#include "core/SaveData.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using namespace fhu;

namespace
{

Distances Two()
{
    Distances d;
    d.Set("Skyrim.esm-A2C94", "Lydia", 600.0f);
    d.Set("Skyrim.esm-B9980", "Jenassa", 0.0f);
    return d;
}

} // namespace

TEST_CASE("save data: our block and record have their letters", "[savedata]")
{
    REQUIRE(kSaveBlock == 0x46485550u);        // 'FHUP'
    REQUIRE(kRunDistancesTag == 0x44495354u); // 'DIST'
    REQUIRE(kRunDistancesVersion == 1u);
    REQUIRE(FourCC("PLYR") == 0x504C5952u);
}

TEST_CASE("save data: what is written is read back the same", "[savedata]")
{
    const std::vector<SaveRecord> written = WriteSave(Two(), {});
    REQUIRE(written.size() == 1);
    REQUIRE(written[0].tag == kRunDistancesTag);
    REQUIRE(written[0].version == kRunDistancesVersion);

    const LoadedSave loaded = ReadSave(written);
    REQUIRE(loaded.warnings.empty());
    REQUIRE(loaded.carried.empty());
    REQUIRE(loaded.distances.Entries().size() == 2);
    REQUIRE(loaded.distances.For("Skyrim.esm-A2C94", 1536.0f) == 600.0f);
    REQUIRE(loaded.distances.For("Skyrim.esm-B9980", 1536.0f) == 0.0f);
}

TEST_CASE("save data: with no choices made there is no record of ours", "[savedata]")
{
    REQUIRE(WriteSave(Distances{}, {}).empty());

    const LoadedSave nothing = ReadSave({});
    REQUIRE(nothing.distances.Entries().empty());
    REQUIRE(nothing.carried.empty());
    REQUIRE(nothing.warnings.empty());
}

TEST_CASE("save data: a record this build cannot read is carried, said, and written back as it came", "[savedata]")
{
    const SaveRecord newer{kRunDistancesTag, 2, R"({"followers":[],"somethingNew":true})"};
    const SaveRecord unknown{FourCC("PLYR"), 1, "\x01\x02\x03"};
    const SaveRecord broken{kRunDistancesTag, 1, R"({"followers":[{"key":"Skyrim.esm-A2C)"};
    const std::vector<SaveRecord> records{newer, unknown, broken};

    const LoadedSave loaded = ReadSave(records);
    REQUIRE(loaded.distances.Entries().empty());
    REQUIRE(loaded.carried.size() == 3);
    REQUIRE(loaded.warnings.size() == 3);

    // The player's choices made since go first; what was carried follows,
    // byte for byte.
    const std::vector<SaveRecord> written = WriteSave(Two(), loaded.carried);
    REQUIRE(written.size() == 4);
    REQUIRE(written[0].tag == kRunDistancesTag);
    REQUIRE(written[1] == newer);
    REQUIRE(written[2] == unknown);
    REQUIRE(written[3] == broken);

    // And with no choices: only what was carried.
    REQUIRE(WriteSave(Distances{}, loaded.carried).size() == 3);
}

TEST_CASE("save data: of two records of ours the later wins", "[savedata]")
{
    Distances old;
    old.Set("Skyrim.esm-A2C94", "Lydia", 300.0f);
    old.Set("Skyrim.esm-1348C", "Faendal", 900.0f);
    std::vector<SaveRecord> records = WriteSave(old, {});
    const std::vector<SaveRecord> later = WriteSave(Two(), {});
    records.insert(records.end(), later.begin(), later.end());

    const LoadedSave loaded = ReadSave(records);
    REQUIRE(loaded.carried.empty());
    REQUIRE(loaded.distances.For("Skyrim.esm-A2C94", 1536.0f) == 600.0f);
    REQUIRE_FALSE(loaded.distances.Has("Skyrim.esm-1348C"));
}

TEST_CASE("save data: a record of ours is at most a megabyte", "[savedata]")
{
    REQUIRE(kMaxRecordBytes == (1u << 20));
}

TEST_CASE("save data: a key written for a file name outside plain ASCII comes back the same", "[savedata]")
{
    // As core/FollowerKey.h writes one: every byte printable ASCII.
    const std::string key = "%CB%E8%E4%E8%FF.esp-D62";
    Distances d;
    d.Set(key, "\xCB\xE8\xE4\xE8\xFF", 600.0f);
    const LoadedSave loaded = ReadSave(WriteSave(d, {}));
    REQUIRE(loaded.warnings.empty());
    REQUIRE(loaded.distances.Has(key));
    REQUIRE(loaded.distances.For(key, 1536.0f) == 600.0f);
}

TEST_CASE("save data: a record of ours too big to be ours is carried, not read", "[savedata]")
{
    // Good JSON, padded past the most a record of ours may be: it is not
    // taken at its word, and it is not lost either.
    fhu::Distances distances;
    distances.Set("Skyrim.esm-A2C8E", "Lydia", 576.0f);
    std::string payload = fhu::DistancesToJson(distances);
    payload.append(fhu::kMaxRecordBytes, ' ');
    const std::vector<fhu::SaveRecord> records{{fhu::kRunDistancesTag, fhu::kRunDistancesVersion, payload}};

    const fhu::LoadedSave loaded = fhu::ReadSave(records);
    REQUIRE(loaded.distances.Entries().empty());
    REQUIRE(loaded.carried == records);
    REQUIRE(loaded.warnings.size() == 1);
    REQUIRE(fhu::WriteSave(loaded.distances, loaded.carried) == records);
}

TEST_CASE("save data: how much of a record is taken off the save", "[savedata]")
{
    // All of anything up to the most that is carried; nothing of more.
    REQUIRE(fhu::kMaxCarriedBytes > fhu::kMaxRecordBytes);
    REQUIRE(fhu::CarriesRecord(0));
    REQUIRE(fhu::CarriesRecord(fhu::kMaxRecordBytes + 1));
    REQUIRE(fhu::CarriesRecord(fhu::kMaxCarriedBytes));
    REQUIRE_FALSE(fhu::CarriesRecord(fhu::kMaxCarriedBytes + 1));
}

TEST_CASE("save data: the help-the-player switch turned off is saved even with no slider touched", "[savedata]")
{
    Distances distances;
    REQUIRE(WriteSave(distances, {}).empty()); // nothing of ours to keep
    distances.helpPlayer = false;
    const auto records = WriteSave(distances, {});
    REQUIRE(records.size() == 1);
    REQUIRE_FALSE(ReadSave(records).distances.helpPlayer);
}
