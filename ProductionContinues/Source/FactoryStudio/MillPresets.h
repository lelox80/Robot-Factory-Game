#pragma once

#include "MillCatalog.h"
#include "MillPlan.h"

struct FMillPreset
{
    FString Label;
    int32 W, D, H;
    TArray<FMillItem> Props;
};

inline const TArray<FMillPreset>& MillPresets()
{
    // Positions are relative to the room's minimum corner. The placement tool
    // assigns IDs and applies the floor elevation when copying the items.
    static const TArray<FMillPreset> Presets = [] {
        auto Prop = [](const TCHAR* Kind, int32 X, int32 Y, int32 Turn = 0)
        {
            const FMillTool* Tool = MillCatalog().FindByPredicate(
                [Kind](const FMillTool& Entry) { return Entry.Kind == Kind; });
            checkf(Tool, TEXT("Missing room preset prop %s"), Kind);
            FMillItem Item;
            Item.Kind = Tool->Kind;
            Item.Name = Tool->Label;
            Item.X = X;
            Item.Y = Y;
            Item.Turn = Turn;
            Item.W = Turn % 2 ? Tool->D : Tool->W;
            Item.D = Turn % 2 ? Tool->W : Tool->D;
            Item.H = Tool->H;
            return Item;
        };

        // Keep both centre lines open for doors and a continuous cross aisle.
        return TArray<FMillPreset>{
            {TEXT("Press hall"), 2000, 1600, 800, {
                Prop(TEXT("Press"), 100, 100),
                Prop(TEXT("Arm"), 480, 200, 2),
                Prop(TEXT("Press"), 1600, 100, 2),
                Prop(TEXT("Arm"), 1220, 200),
                Prop(TEXT("Belt"), 100, 1300),
                Prop(TEXT("Crate"), 150, 1000),
                Prop(TEXT("Belt"), 1300, 1300, 2),
                Prop(TEXT("Console"), 1550, 1000, 1)
            }},
            {TEXT("Quality control"), 1600, 1200, 400, {
                Prop(TEXT("XRay"), 100, 100),
                Prop(TEXT("Diverter"), 1100, 75),
                Prop(TEXT("Inspection"), 50, 850),
                Prop(TEXT("Diagnostic"), 400, 900, 2),
                Prop(TEXT("Chip"), 1100, 800, 2)
            }},
            {TEXT("Freight depot"), 2200, 1600, 800, {
                Prop(TEXT("Rack"), 100, 100),
                Prop(TEXT("Rack"), 750, 100, 2),
                Prop(TEXT("Rack"), 1300, 100),
                Prop(TEXT("Rack"), 1950, 100, 2),
                Prop(TEXT("Forklift"), 400, 1000, 3),
                Prop(TEXT("Crate"), 100, 1300),
                Prop(TEXT("LoadingDock"), 1700, 1100),
                Prop(TEXT("Crate"), 1350, 1300)
            }},
            {TEXT("Research lab"), 1400, 1200, 400, {
                Prop(TEXT("Chamber"), 100, 100),
                Prop(TEXT("Console"), 100, 850),
                Prop(TEXT("Wetware"), 1100, 100, 2),
                Prop(TEXT("LabBench"), 1200, 850, 2),
                Prop(TEXT("Desk"), 900, 850)
            }},
            {TEXT("Pump room"), 1800, 1400, 400, {
                Prop(TEXT("Tank"), 100, 100),
                Prop(TEXT("Tank"), 450, 100),
                Prop(TEXT("Pump"), 100, 380),
                Prop(TEXT("Basin"), 1200, 100),
                Prop(TEXT("Pump"), 1300, 1000, 2),
                Prop(TEXT("Cooling"), 100, 900),
                Prop(TEXT("FuseBox"), 1750, 1150, 2)
            }},
            {TEXT("Server room"), 1400, 1400, 400, {
                Prop(TEXT("Core"), 900, 100, 2),
                Prop(TEXT("Console"), 1200, 950, 2),
                Prop(TEXT("Server"), 100, 100),
                Prop(TEXT("Server"), 100, 200),
                Prop(TEXT("Server"), 100, 300),
                Prop(TEXT("Server"), 400, 100, 2),
                Prop(TEXT("Server"), 400, 200, 2),
                Prop(TEXT("Server"), 400, 300, 2),
                Prop(TEXT("Cooling"), 100, 900)
            }},
            {TEXT("Changing room"), 1000, 1000, 400, {
                Prop(TEXT("Locker"), 30, 50),
                Prop(TEXT("Locker"), 30, 100),
                Prop(TEXT("Locker"), 30, 150),
                Prop(TEXT("Locker"), 30, 200),
                Prop(TEXT("Bench"), 250, 50),
                Prop(TEXT("Locker"), 910, 750, 2),
                Prop(TEXT("Locker"), 910, 800, 2),
                Prop(TEXT("Locker"), 910, 850, 2),
                Prop(TEXT("Locker"), 910, 900, 2),
                Prop(TEXT("Bench"), 700, 750),
                Prop(TEXT("Bench"), 700, 50, 1),
                Prop(TEXT("Bench"), 100, 900, 3)
            }},
            {TEXT("Security office"), 1200, 1000, 400, {
                Prop(TEXT("Console"), 50, 100),
                Prop(TEXT("Console"), 1050, 100, 2),
                Prop(TEXT("Desk"), 100, 750, 3),
                Prop(TEXT("Server"), 1050, 700, 2),
                Prop(TEXT("Server"), 1050, 800, 2),
                Prop(TEXT("Locker"), 800, 890, 3)
            }}
        };
    }();
    return Presets;
}
