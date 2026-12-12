#pragma once
// When the mod looks at the game at all. It does not watch a fight: it
// sleeps until something says there may be work -- one of the followers
// went into bleedout, a game was loaded, the menu's page was opened -- then
// looks twice a second for as long as there is something to see to, and
// sleeps again. Asked from the game's own threads and the pacing thread, so
// every call is safe from any of them. No Skyrim.

#include <atomic>
#include <cstdint>

namespace fhu
{

class Wake
{
  public:
    // There may be work. From any thread.
    void Rouse() noexcept;

    // Whether to look at all, this half second.
    [[nodiscard]] bool Awake() const noexcept;

    // At the start of a look: how often it has been roused so far.
    [[nodiscard]] std::uint32_t Mark() const noexcept;

    // At the end of a look that found nothing to do: sleep -- unless it was
    // roused since `mark`, by something the look may not have seen.
    void RestIfQuiet(std::uint32_t mark) noexcept;

  private:
    std::atomic<bool> awake_{true};
    std::atomic<std::uint32_t> roused_{0};
};

} // namespace fhu
