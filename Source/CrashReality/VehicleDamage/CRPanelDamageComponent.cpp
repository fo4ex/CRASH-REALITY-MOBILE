#include "CRPanelDamageComponent.h"

UCRPanelDamageComponent::UCRPanelDamageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    for (uint8 Value = static_cast<uint8>(ECRVehiclePanel::FrontBumper);
         Value <= static_cast<uint8>(ECRVehiclePanel::Windshield); ++Value)
    {
        FCRPanelDamage Entry;
        Entry.Panel = static_cast<ECRVehiclePanel>(Value);
        Entry.Damage = 0.0f;
        Panels.Add(Entry);
    }
}

int32 UCRPanelDamageComponent::FindPanelIndex(ECRVehiclePanel Panel) const
{
    return Panels.IndexOfByPredicate(
        [Panel](const FCRPanelDamage& Entry) { return Entry.Panel == Panel; });
}

void UCRPanelDamageComponent::ApplyPanelDamage(ECRVehiclePanel Panel, float DamageAmount)
{
    const int32 Index = FindPanelIndex(Panel);
    if (!Panels.IsValidIndex(Index) || DamageAmount <= 0.0f)
    {
        return;
    }

    FCRPanelDamage& Entry = Panels[Index];
    const float UpdatedDamage = FMath::Clamp(Entry.Damage + DamageAmount, 0.0f, 1.0f);

    if (!FMath::IsNearlyEqual(UpdatedDamage, Entry.Damage))
    {
        Entry.Damage = UpdatedDamage;
        OnPanelDamageChanged.Broadcast(Panel, Entry.Damage);
    }
}

void UCRPanelDamageComponent::RepairPanel(ECRVehiclePanel Panel)
{
    const int32 Index = FindPanelIndex(Panel);
    if (!Panels.IsValidIndex(Index) || FMath::IsNearlyZero(Panels[Index].Damage))
    {
        return;
    }

    Panels[Index].Damage = 0.0f;
    OnPanelDamageChanged.Broadcast(Panel, 0.0f);
}

void UCRPanelDamageComponent::RepairAllPanels()
{
    for (FCRPanelDamage& Entry : Panels)
    {
        if (!FMath::IsNearlyZero(Entry.Damage))
        {
            Entry.Damage = 0.0f;
            OnPanelDamageChanged.Broadcast(Entry.Panel, 0.0f);
        }
    }
}

float UCRPanelDamageComponent::GetPanelDamage(ECRVehiclePanel Panel) const
{
    const int32 Index = FindPanelIndex(Panel);
    return Panels.IsValidIndex(Index) ? Panels[Index].Damage : 0.0f;
}
