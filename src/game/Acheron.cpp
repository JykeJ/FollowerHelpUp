#include "game/Acheron.h"

namespace fhu::game
{
namespace
{

RE::BGSKeyword *DefeatedKeyword()
{
    static RE::BGSKeyword *const keyword = [] {
        auto *data = RE::TESDataHandler::GetSingleton();
        return data ? data->LookupForm<RE::BGSKeyword>(0x801, "Acheron.esm") : nullptr; // AcheronDefeated
    }();
    return keyword;
}

} // namespace

bool AcheronLoaded()
{
    return DefeatedKeyword() != nullptr;
}

bool AcheronDefeated(RE::Actor *actor)
{
    auto *keyword = DefeatedKeyword();
    // Acheron puts its keyword on the actor's base record.
    auto *base = actor && keyword ? actor->GetActorBase() : nullptr;
    return base && base->HasKeyword(keyword);
}

void AcheronRescue(RE::Actor *actor)
{
    auto *vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
    if (!vm || !actor)
        return;
    RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> noResult;
    // The VM takes the arguments, as SKSE's own registration maps hand them over.
    vm->DispatchStaticCall("Acheron", "RescueActor", RE::MakeFunctionArguments(std::move(actor), true), noResult);
}

} // namespace fhu::game
