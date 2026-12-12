#include "core/FollowerKey.h"

#include <format>
#include <iterator>

namespace fhu
{
namespace
{

// The file name with every byte that is not printable ASCII, and the per
// cent sign, written %XX.
[[nodiscard]] std::string PlainAscii(std::string_view fileName)
{
    std::string plain;
    plain.reserve(fileName.size());
    for (const char character : fileName)
    {
        const auto byte = static_cast<unsigned char>(character);
        const bool asItIs = byte >= 0x20 && byte <= 0x7E && byte != '%';
        if (asItIs)
            plain.push_back(character);
        else
            std::format_to(std::back_inserter(plain), "%{:02X}", byte);
    }
    return plain;
}

} // namespace

std::string FollowerKeyOf(const FormOrigin &base, const FormOrigin &reference, std::uint32_t runtimeId)
{
    for (const FormOrigin *origin : {&base, &reference})
        if (!origin->plugin.empty())
            // The id as a plugin writes its own: no leading zeros.
            return std::format("{}-{:X}", PlainAscii(origin->plugin), origin->localId);
    return std::format("dynamic-{:08X}", runtimeId);
}

} // namespace fhu
