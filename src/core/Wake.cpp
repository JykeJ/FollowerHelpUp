#include "core/Wake.h"

namespace fhu
{

void Wake::Rouse() noexcept
{
    // The count first: a look that ends between the two lines still sees it.
    roused_.fetch_add(1);
    awake_.store(true);
}

bool Wake::Awake() const noexcept
{
    return awake_.load();
}

std::uint32_t Wake::Mark() const noexcept
{
    return roused_.load();
}

void Wake::RestIfQuiet(std::uint32_t mark) noexcept
{
    awake_.store(false);
    if (roused_.load() != mark)
        awake_.store(true);
}

} // namespace fhu
