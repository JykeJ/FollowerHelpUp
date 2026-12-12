#pragma once
// The name a follower goes by in the save. A form's id in the running game
// depends on the load order, so what is written down is where the form is
// defined: the plugin's file name and the id inside that plugin. No Skyrim.

#include <cstdint>
#include <string>
#include <string_view>

namespace fhu
{

// Where a form is defined: a plugin's file name and the form's id inside it.
// An empty plugin name means no plugin defines it -- it was made while the
// game ran.
struct FormOrigin
{
    std::string_view plugin;
    std::uint32_t localId{0};
};

// The key for an actor, from where their base record and their placed
// reference are defined:
//   - the base record's origin when a plugin defines it -- "Skyrim.esm-A2C8E";
//   - else the reference's -- someone placed in the world from a template;
//   - else "dynamic-FF000DE0" from the id they have right now, which is as
//     good as it gets for someone made at run time from a made-up record.
// A byte of the file name outside printable ASCII is written %XX, and so is
// the per cent sign: the key goes into the save as JSON text, where a byte of
// the system's code page would not come back the same.
[[nodiscard]] std::string FollowerKeyOf(const FormOrigin &base, const FormOrigin &reference, std::uint32_t runtimeId);

} // namespace fhu
