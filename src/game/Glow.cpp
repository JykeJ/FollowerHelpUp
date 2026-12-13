#include "game/Glow.h"

#include "game/Log.h"
#include "game/Party.h"

#include <array>
#include <atomic>

namespace fhu::game
{
namespace
{

// How long a glow lasts; a preview longer, to outlast the menu closing.
constexpr float kGlowSeconds = 1.5f;
constexpr float kPreviewSeconds = 5.0f;

// Shaders of Skyrim.esm, by editor id, that may read as stamina (green) and
// health (red). Which looks right on an actor in a fight is for play to show.
constexpr std::array kTiredShaders{
    GlowShader{"EnchArmorStaminaFXS", 0x00092DED}, GlowShader{"AdrenalineRushFXS", 0x0010F4A8},
    GlowShader{"AbsorbGreenFXS", 0x000ABF07},      GlowShader{"EnchGreenFXShader", 0x0005D606},
    GlowShader{"EnchDamageGreenFXS", 0x0010ECCE},  GlowShader{"AlchArmorPoisonFXS", 0x0010BEAD},
};
constexpr std::array kHurtShaders{
    GlowShader{"EnchArmorHealthFXS", 0x00092DEC}, GlowShader{"DamageHealthFXS", 0x000B93D8},
    GlowShader{"AbsorbHealthFXS", 0x000ABEFF},    GlowShader{"EnchRedFXShader", 0x000D7661},
    GlowShader{"BerserkerFXS", 0x000FD7D9},       GlowShader{"GhostRedFXShader", 0x000FE68C},
    GlowShader{"LifeDetectedEnemy", 0x000DC209},
};

std::atomic<int> g_tired{0};
std::atomic<int> g_hurt{0};
std::atomic<bool> g_on{true};

std::atomic<int> *ChoiceOf(Glow glow)
{
    return glow == Glow::Tired ? &g_tired : glow == Glow::Hurt ? &g_hurt : nullptr;
}

const GlowShader *Chosen(Glow glow)
{
    const auto shaders = GlowShaders(glow);
    const auto *choice = ChoiceOf(glow);
    if (shaders.empty() || !choice)
        return nullptr;
    const int index = choice->load();
    return index >= 0 && static_cast<std::size_t>(index) < shaders.size() ? &shaders[index] : nullptr;
}

} // namespace

std::span<const GlowShader> GlowShaders(Glow glow)
{
    if (glow == Glow::Tired)
        return kTiredShaders;
    if (glow == Glow::Hurt)
        return kHurtShaders;
    return {};
}

int ChosenGlowShader(Glow glow)
{
    const auto *choice = ChoiceOf(glow);
    return choice ? choice->load() : -1;
}

void ChooseGlowShader(Glow glow, int index)
{
    if (auto *choice = ChoiceOf(glow))
        choice->store(index);
}

bool GlowOn()
{
    return g_on.load();
}

void SetGlowOn(bool on)
{
    g_on.store(on);
}

void FlashGlow(RE::Actor *actor, Glow glow, bool always, float seconds)
{
    if ((!always && !g_on.load()) || !actor || actor->IsPlayerRef() || !actor->Is3DLoaded())
        return;
    const GlowShader *shader = Chosen(glow);
    if (!shader)
        return;
    auto *form = RE::TESForm::LookupByID<RE::TESEffectShader>(shader->formId);
    if (!form)
    {
        log::warn("glow: shader {} ({:08X}) not found", shader->name, shader->formId);
        return;
    }
    actor->ApplyEffectShader(form, seconds > 0.0f ? seconds : kGlowSeconds);
    log::info("glow: {} {} ({})", NameAndId(actor), glow == Glow::Tired ? "green, too tired" : "red, too hurt",
              shader->name);
}

void PreviewGlow(Glow glow)
{
    const auto *tasks = SKSE::GetTaskInterface();
    if (!tasks)
        return;
    tasks->AddTask([glow] {
        for (RE::Actor *actor : PartyNearby())
            FlashGlow(actor, glow, /*always*/ true, kPreviewSeconds);
    });
}

} // namespace fhu::game
