#pragma once

#include "CoreMinimal.h"

struct FMillTool
{
    FString Kind, Label, Group;
    int32 W, D, H;
};

// Kind is persisted. Defaults are the unrotated envelope in centimetres.
inline const TArray<FMillTool>& MillCatalog()
{
    static const TArray<FMillTool> Tools = {
        {TEXT("Person"),     TEXT("Scale figure"),      TEXT("Staff"),       40,  60, 180},
        {TEXT("Locker"),     TEXT("Locker"),            TEXT("Staff"),       60,  50, 200},
        {TEXT("Bench"),      TEXT("Changing bench"),    TEXT("Staff"),       50, 200,  45},
        {TEXT("Desk"),       TEXT("Office desk"),       TEXT("Staff"),       90, 160,  75},
        {TEXT("Turnstile"),  TEXT("Turnstile"),         TEXT("Staff"),      100, 150, 110},
        {TEXT("Booth"),      TEXT("Gatehouse"),         TEXT("Staff"),      250, 300, 300},
        {TEXT("Intercom"),   TEXT("Intercom"),          TEXT("Staff"),       20,  30,  50},
        {TEXT("Camera"),     TEXT("Security camera"),   TEXT("Staff"),       60,  25,  40},
        {TEXT("Speaker"),    TEXT("Loudspeaker"),       TEXT("Staff"),       50,  50,  50},
        {TEXT("StopSwitch"), TEXT("Emergency stop"),    TEXT("Staff"),       20,  25,  30},

        {TEXT("Crate"),       TEXT("Robot crate"),      TEXT("Logistics"),  240, 150, 150},
        {TEXT("Rack"),        TEXT("High bay rack"),    TEXT("Logistics"),  150, 400, 600},
        {TEXT("Forklift"),    TEXT("Forklift"),         TEXT("Logistics"),  350, 150, 240},
        {TEXT("Track"),       TEXT("Rail track"),       TEXT("Logistics"),  600, 250,  20},
        {TEXT("Wagon"),       TEXT("Freight wagon"),    TEXT("Logistics"), 1200, 300, 350},
        {TEXT("LoadingDock"), TEXT("Loading dock"),     TEXT("Logistics"),  400, 400, 120},

        {TEXT("Belt"),    TEXT("Roller conveyor"),      TEXT("Production"), 600, 150, 100},
        {TEXT("Press"),   TEXT("Stamping press"),       TEXT("Production"), 300, 400, 350},
        {TEXT("Arm"),     TEXT("Robot arm"),            TEXT("Production"), 300, 150, 250},
        {TEXT("Furnace"), TEXT("Blast furnace"),        TEXT("Production"), 500, 500, 900},
        {TEXT("Vat"),     TEXT("Smelting vat"),         TEXT("Production"), 300, 300, 200},
        {TEXT("Hammer"),  TEXT("Forge hammer"),         TEXT("Production"), 250, 200, 350},
        {TEXT("Laser"),   TEXT("Laser cutter"),         TEXT("Production"), 450, 250, 200},
        {TEXT("Paint"),   TEXT("Paint booth"),          TEXT("Production"), 600, 400, 350},
        {TEXT("Crane"),   TEXT("Bridge crane"),         TEXT("Production"), 300,1000, 600},

        {TEXT("Chip"),       TEXT("Chip machine"),      TEXT("Quality"),    400, 300, 250},
        {TEXT("Diagnostic"), TEXT("Diagnostic station"),TEXT("Quality"),    150, 200, 200},
        {TEXT("XRay"),       TEXT("X-ray tunnel"),      TEXT("Quality"),    400, 150, 220},
        {TEXT("Inspection"), TEXT("Inspection bench"),  TEXT("Quality"),    150, 250, 220},
        {TEXT("Diverter"),   TEXT("Reject diverter"),   TEXT("Quality"),    300, 250, 150},

        {TEXT("Console"),  TEXT("Control console"),     TEXT("Research"),   100, 200, 150},
        {TEXT("Chamber"),  TEXT("Test chamber"),        TEXT("Research"),   300, 300, 350},
        {TEXT("LabBench"), TEXT("Prototype bench"),     TEXT("Research"),   100, 250, 100},
        {TEXT("Wetware"),  TEXT("Wetware station"),     TEXT("Research"),   180, 250, 220},

        {TEXT("Tank"),    TEXT("Storage tank"),         TEXT("Utilities"),  200, 200, 350},
        {TEXT("Pump"),    TEXT("Water pump"),           TEXT("Utilities"),  200, 120, 120},
        {TEXT("Pipe"),    TEXT("Service pipe"),         TEXT("Utilities"),  400,  50,  50},
        {TEXT("FuseBox"), TEXT("Fuse box"),             TEXT("Utilities"),   30,  80, 100},
        {TEXT("Server"),  TEXT("Server cabinet"),       TEXT("Utilities"),  100,  80, 220},
        {TEXT("Reactor"), TEXT("Reactor"),              TEXT("Utilities"),  500, 500, 700},
        {TEXT("Cooling"), TEXT("Cooling unit"),         TEXT("Utilities"),  300, 400, 300},
        {TEXT("Basin"),   TEXT("Treatment basin"),      TEXT("Utilities"),  500, 400, 140},
        {TEXT("Core"),    TEXT("AI core"),              TEXT("Utilities"),  400, 400, 350},

        {TEXT("Vent"),    TEXT("Crawl vent"),           TEXT("Access"),     400, 150, 150},
        {TEXT("Ladder"),  TEXT("Ladder"),               TEXT("Access"),      30,  80, 400},
        {TEXT("Lift"),    TEXT("Freight lift"),         TEXT("Access"),     400, 400, 350},
        {TEXT("Airlock"), TEXT("Airlock"),              TEXT("Access"),     300, 250, 300},
        {TEXT("Tunnel"),  TEXT("Service tunnel"),       TEXT("Access"),     600, 250, 250},
    };
    return Tools;
}
