#include "MillPlan.h"

void AMillBuilding::Furnish(const FMillItem& I)
{
    if (I.W <= 0 || I.D <= 0 || I.H <= 0) return;

    // Model in percentages of the unrotated envelope. X runs from back to front,
    // Y across, Z from finished floor. Rotating around the centre preserves the plan bounds.
    const FString& K = I.Kind;
    const int32 Turn = I.Turn & 3;
    const float Yaw = 90.f * Turn;
    const FQuat Rotation = FRotator(0, Yaw, 0).Quaternion();
    const FVector Origin(I.X + I.W*.5, I.Y + I.D*.5, I.Z);
    const double Length = Turn & 1 ? I.D : I.W;
    const double Width = Turn & 1 ? I.W : I.D;
    const FVector Unit(Length/100., Width/100., I.H/100.);
    auto At = [&](double X, double Y, double Z) {
        return Origin + Rotation.RotateVector(FVector(X-50, Y-50, Z) * Unit);
    };
    // Only structural parts create collision boxes. Fittings share the assembly's mesh batches.
    auto Fit = [&](const TCHAR* Shape, double X, double Y, double Z,
                   double W, double D, double H, bool Solid = false) {
        Part(Shape, At(X,Y,Z), FVector(W,D,H)*Unit, Yaw, Solid);
    };
    UStaticMesh* Drum = nullptr;
    auto Cylinder = [&](double X, double Y, double Z, double W, double D, double H, bool Across = false) {
        if (!Drum) Drum = Kit(TEXT("Tank"));
        const FVector Size = FVector(W,D,H)*Unit;
        Mesh(Drum, At(X,Y,Z), Across ? FVector(Size.Z,Size.X,Size.Y) : FVector(Size.Z,Size.Y,Size.X),
             Across ? Yaw+90 : Yaw, false, 90);
    };
    const TCHAR* Panel = TEXT("Panel");
    const TCHAR* Beam = TEXT("Beam");
    const TCHAR* Frame = TEXT("Frame");
    const TCHAR* Deck = TEXT("Deck");
    const TCHAR* Machine = TEXT("Machine");
    const TCHAR* Tank = TEXT("Tank");
    const TCHAR* Post = TEXT("Column");

    if (K == TEXT("Vent") || K == TEXT("Tunnel") || K == TEXT("Airlock") || K == TEXT("Paint"))
    {
        // Keep both ends open. The floor collision ends at Z. Raise only the visible
        // skin a few millimetres to keep it clear of the host room's floor.
        const double Side = FMath::Min(10., 8./Unit.Y);
        const double Cap = FMath::Min(10., 8./Unit.Z);
        Fit(Deck,50,50,-Cap/2+.3/Unit.Z,100,100,Cap);
        Block(At(50,50,-Cap/2), {Length,Width,Cap*Unit.Z}, Yaw);
        Fit(Panel,50,50,100-Cap/2,100,100,Cap,true);
        for (double Y : {Side/2,100-Side/2})
            Fit(Panel,50,Y,50-Cap/2,100,Side,100-Cap,true);

        const int32 Bays = K == TEXT("Airlock") ? 1 : FMath::Clamp(FMath::RoundToInt(Length/175.),1,24);
        for (int32 J=0; J<=Bays; ++J)
        {
            const double X = 2+96.*J/Bays;
            for (double Y : {Side,100-Side})
                Fit(Frame,X,Y,50,3,Side*.4,98);
            Fit(Beam,X,50,100-Cap,3,100-Side,Cap*.5);
        }
        if (K == TEXT("Airlock"))
            for (double X : {6.,94.})
                Fit(Machine,X,Side+2,45,5,4,16);
        if (K == TEXT("Paint"))
            for (double Y : {Side+4,96-Side})
                for (double X : {30.,50.,70.})
                    Fit(Machine,X,Y,66,8,8,40,true);
        return;
    }
    if (K == TEXT("Belt") || K == TEXT("XRay") || K == TEXT("Diverter"))
    {
        const double Top = K == TEXT("Belt") ? 100. : FMath::Min(75.,100./Unit.Z);
        const int32 Rollers = FMath::Clamp(FMath::RoundToInt(Length/25.),2,64);
        const double Pitch = 100./Rollers;
        const double Diameter = FMath::Min(Pitch*Unit.X*.87, Top*Unit.Z*.18);
        const double Radius = Diameter*.5/Unit.Z;
        Fit(Deck,50,50,Top*.84-Radius,100,88,Top*.28);
        Fit(Machine,94,22,Top*.53,12,25,Top*.34);
        for (double Y : {3.,97.})
            Fit(Beam,50,Y,Top*.88,100,6,Top*.24);
        for (int32 J=0; J<Rollers; ++J)
            Cylinder((J+.5)*Pitch,50,Top-Radius,Diameter/Unit.X,88,2*Radius,true);
        const int32 Spans = FMath::Clamp(FMath::CeilToInt(Length/275.),1,24);
        for (int32 J=0; J<=Spans; ++J)
            for (double Y : {6.,94.})
                Fit(Frame,4+92.*J/Spans,Y,Top*.39,FMath::Min(7.,14./Unit.X),9,Top*.78);
        Block(At(50,50,Top/2), {Length,Width,Top*Unit.Z}, Yaw);
        if (K == TEXT("XRay"))
        {
            for (double Y : {6.,94.})
                Fit(Post,50,Y,(Top+90)/2,50,12,90-Top,true);
            Fit(Machine,50,50,95,50,100,10,true);
        }
        if (K == TEXT("Diverter"))
        {
            Fit(Machine,50,12,(Top+100)/2,40,24,100-Top,true);
            Fit(Beam,50,44,(Top+90)/2,12,40,8,true);
            Fit(Panel,50,65,(Top+90)/2,48,4,90-Top,true);
        }
        return;
    }
    if (K == TEXT("Person") || K == TEXT("Crate") || K == TEXT("Tank"))
    {
        Fit(*K,50,50,50,100,100,100,true);
    }
    else if (K == TEXT("Locker") || K == TEXT("Server") || K == TEXT("FuseBox"))
    {
        Fit(Panel,47,50,50,94,100,100,true);
        Fit(Frame,96,50,50,4,92,94);
        if (K == TEXT("Server"))
        {
            for (int32 J=0; J<9; ++J)
                Fit(Machine,99,50,10+10*J,2,85,8);
        }
        else
        {
            Fit(Beam,99,19,49,2,9,13);
            if (K == TEXT("Locker"))
                for (double Z : {10.,13.,16.,84.,87.,90.})
                    Fit(Beam,99,50,Z,2,60,1.5);
            else
                for (double Y : {34.,55.,76.})
                    Fit(Machine,99,Y,64,2,16,30);
        }
    }
    else if (K == TEXT("Bench") || K == TEXT("Desk") || K == TEXT("LabBench"))
    {
        Fit(Deck,50,50,94,100,100,12,true);
        for (double Y : {8.,92.})
            Fit(Frame,50,Y,44,80,10,88,true);
        if (K == TEXT("Desk"))
            Fit(Panel,45,24,46,74,25,84,true);
        if (K == TEXT("LabBench"))
            for (double Y : {26.,74.})
                Fit(Machine,50,Y,66,85,26,44,true);
    }
    else if (K == TEXT("Turnstile"))
    {
        Fit(Machine,50,13,50,80,26,100,true);
        Cylinder(50,31,68,30,10,28,true);
        Fit(Beam,50,64,74,7,72,7,true);
        Fit(Beam,50,38,38,7,7,58);
        Fit(Beam,75,38,64,50,7,7);
    }
    else if (K == TEXT("Booth") || K == TEXT("Chamber"))
    {
        Fit(Deck,50,50,95,100,100,10,true);
        Fit(Panel,4,50,45,8,100,90,true);
        for (double Y : {4.,96.})
            Fit(TEXT("Window"),50,Y,45,84,8,90,true);
        if (K == TEXT("Booth"))
        {
            Fit(Panel,96,50,20,8,100,40,true);
            for (double Y : {4.,96.}) Fit(Post,96,Y,65,8,8,50);
        }
        else
            Fit(Tank,50,50,45,65,65,90,true);
    }
    else if (K == TEXT("Camera") || K == TEXT("Speaker") || K == TEXT("Intercom") || K == TEXT("StopSwitch"))
    {
        const bool Camera = K == TEXT("Camera");
        Fit(Frame,8,50,50,16,100,100,true);
        if (Camera)
        {
            Fit(Beam,40,50,20,48,22,18);
            Fit(Panel,55,50,60,66,82,62,true);
            Cylinder(94,50,60,12,54,36);
        }
        else if (K == TEXT("Speaker"))
        {
            Cylinder(45,50,50,58,50,50);
            Cylinder(87,50,50,26,100,100);
        }
        else
        {
            Fit(Machine,36,50,50,40,93,92,true);
            if (K == TEXT("Intercom"))
                for (double Z : {54.,64.,74.,84.}) Fit(Beam,59,50,Z,6,75,4);
            Cylinder(78,50,K == TEXT("Intercom") ? 26 : 50,44,50,32);
        }
    }
    else if (K == TEXT("Rack"))
    {
        const int32 Levels = FMath::Clamp(FMath::RoundToInt(I.H/150.),2,10);
        for (double X : {4.,96.})
            for (double Y : {2.,50.,98.})
                Fit(Post,X,Y,50,8,4,100);
        for (int32 J=0; J<Levels; ++J)
        {
            const double Z = (J+.06)*100/Levels;
            Fit(Deck,50,50,Z,100,100,8./Levels);
            Fit(TEXT("Crate"),50,J%2 ? 26 : 74,Z+36./Levels,84,42,64./Levels);
        }
        Block(At(50,50,50),{Length,Width,double(I.H)},Yaw);
    }
    else if (K == TEXT("Forklift") || K == TEXT("Wagon"))
    {
        const bool Truck = K == TEXT("Forklift");
        const double Body = Truck ? 66. : 100.;
        for (double X : {.18*Body,.82*Body})
            for (double Y : {7.,93.})
                Cylinder(X,Y,13,Truck ? 18 : 8,14,26,true);
        Fit(Machine,Body/2,50,24,Body,84,26,true);
        if (Truck)
        {
            Fit(Panel,16,50,44,32,80,14);
            Fit(Deck,36,50,89,48,90,6);
            for (double Y : {22.,78.})
            {
                Fit(Frame,14,Y,67,4,7,42);
                Fit(Post,60,Y,66,7,8,68,true);
                Fit(Beam,82,Y,5,36,10,6,true);
            }
        }
        else Fit(TEXT("Crate"),50,50,68.5,98,100,63,true);
    }
    else if (K == TEXT("Track"))
    {
        const int32 Ties = FMath::Clamp(FMath::RoundToInt(Length/70.),1,32);
        for (int32 J=0; J<Ties; ++J)
            Fit(Frame,(J+.5)*100/Ties,50,22,38./Ties,100,44);
        for (double Y : {21.,79.})
            Fit(Beam,50,Y,72,100,5,56);
        Block(At(50,50,50),{Length,Width,double(I.H)},Yaw);
    }
    else if (K == TEXT("LoadingDock"))
    {
        Fit(Panel,49,50,44,98,98,88,true);
        Fit(Deck,50,50,94,100,100,12,true);
        for (double Y : {12.,88.}) Fit(Frame,99,Y,60,2,8,40);
    }
    else if (K == TEXT("Press") || K == TEXT("Hammer") || K == TEXT("Laser"))
    {
        const bool Laser = K == TEXT("Laser");
        const bool Hammer = K == TEXT("Hammer");
        const double Bed = Laser ? 45 : 24;
        const double Span = Laser ? 16 : 94;
        Fit(Machine,50,50,Bed/2,100,100,Bed,true);
        if (Hammer)
            Fit(Post,15,50,56,28,58,64,true);
        else
            for (double Y : {6.,94.})
                Fit(Post,50,Y,(Bed+88)/2,Span,12,88-Bed,true);
        Fit(Beam,50,50,94,Span,100,12,true);
        Fit(Tank,Hammer ? 65 : 50,50,79,Laser ? 9 : 23,18,18,true);
        if (Laser)
            Fit(Frame,50,50,61,4,5,18,true);
        else
        {
            Fit(Panel,Hammer ? 65 : 50,50,63,46,Hammer ? 36 : 74,14,true);
            Fit(Deck,Hammer ? 65 : 50,50,30,50,64,12,true);
        }
    }
    else if (K == TEXT("Arm"))
    {
        Fit(Tank,23,50,13,46,100,26,true);
        Fit(Post,23,50,55,14,34,60,true);
        Cylinder(23,50,86,22,60,28,true);
        Fit(Beam,57,50,86,68,32,14,true);
        Cylinder(91,50,86,18,50,22,true);
        Fit(Frame,91,50,68,8,22,20,true);
        for (double Y : {36.,64.}) Fit(Frame,91,Y,53,8,6,16);
    }
    else if (K == TEXT("Furnace") || K == TEXT("Reactor") || K == TEXT("Core"))
    {
        const bool Furnace = K == TEXT("Furnace");
        Fit(Deck,50,50,5,100,100,10,true);
        Fit(Tank,50,50,46,70,70,72,true);
        if (Furnace)
        {
            Fit(Tank,50,50,91,32,32,18,true);
            Fit(Machine,90,50,22,20,36,24,true);
            for (double Y : {8.,92.}) Fit(Tank,24,Y,44,16,16,68,true);
        }
        else if (K == TEXT("Reactor"))
        {
            for (double Z : {20.,42.,64.}) Fit(Tank,50,50,Z,84,84,7);
            Fit(Tank,50,50,91,56,56,18,true);
            for (double Y : {6.,94.}) Fit(Post,50,Y,41,12,12,62,true);
        }
        else
        {
            for (double Y : {7.,93.})
                for (double X : {12.,50.,88.}) Fit(Machine,X,Y,46,20,14,72,true);
            Fit(Panel,50,50,91,100,100,18,true);
        }
    }
    else if (K == TEXT("Vat") || K == TEXT("Basin"))
    {
        const double Rim = K == TEXT("Vat") ? 16 : 6;
        Fit(Deck,50,50,5,100,100,10,true);
        for (double A : {Rim/2,100-Rim/2})
        {
            Fit(Panel,A,50,55,Rim,100,90,true);
            Fit(Panel,50,A,55,100-2*Rim,Rim,90,true);
        }
        if (K == TEXT("Vat"))
            Fit(Tank,50,50,23,64,64,26,true);
    }
    else if (K == TEXT("Crane"))
    {
        for (double Y : {3.,97.})
            Fit(Post,50,Y,44,20,6,88,true);
        for (double X : {10.,90.})
            Fit(Beam,X,50,94,20,100,12,true);
        Fit(Machine,50,50,91,65,16,18,true);
        for (double Y : {47.,53.}) Fit(Frame,50,Y,64,3,1,36);
        Fit(TEXT("Crate"),50,50,33,66,21,26,true);
    }
    else if (K == TEXT("Chip"))
    {
        Fit(Machine,38,50,50,76,100,100,true);
        Fit(Panel,86,50,40,20,84,80,true);
        for (double Y : {22.,50.,78.})
            Fit(Frame,98,Y,44,4,23,56);
        Fit(Beam,98,50,10,4,80,5);
    }
    else if (K == TEXT("Diagnostic") || K == TEXT("Console") || K == TEXT("Inspection") || K == TEXT("Wetware"))
    {
        const bool Console = K == TEXT("Console");
        const double Surface = Console ? 60 : 46;
        Fit(Panel,44,50,Surface/2-4,86,92,Surface-8,true);
        Fit(Deck,50,50,Surface-4,100,100,8,true);
        if (K == TEXT("Inspection"))
        {
            for (double Y : {4.,96.})
                Fit(Post,50,Y,69,12,8,46,true);
            Fit(Beam,50,50,96,20,100,8,true);
            Fit(Machine,50,50,87,18,18,10);
        }
        else if (K == TEXT("Wetware"))
        {
            for (double Y : {20.,50.,80.})
                Fit(Tank,38,Y,73,42,29,54,true);
            Fit(Machine,78,50,54,24,80,16,true);
        }
        else
        {
            Fit(Frame,20,50,(Surface+96)/2,20,80,96-Surface,true);
            const int32 Count = Console ? 3 : 1;
            for (int32 J=0; J<Count; ++J)
                Fit(Machine,36,(J+.5)*100/Count,(Surface+108)/2,12,91./Count,92-Surface,true);
            Fit(Beam,75,50,Surface+2,25,72,4);
        }
    }
    else if (K == TEXT("Pipe"))
    {
        Cylinder(50,50,50,100,84,84);
        for (double X : {2.,98.}) Cylinder(X,50,50,4,100,100);
        Block(At(50,50,50),{Length,Width*.84,I.H*.84},Yaw);
    }
    else if (K == TEXT("Pump"))
    {
        Fit(Deck,50,50,7,100,100,14,true);
        Cylinder(28,50,47,56,66,66);
        Fit(Tank,72,50,57,40,82,86,true);
        Cylinder(90,50,42,20,32,32);
        Block(At(28,50,47),FVector(56,66,66)*Unit,Yaw);
    }
    else if (K == TEXT("Cooling"))
    {
        Fit(Machine,49,50,39,98,100,78,true);
        for (double Y : {26.,74.})
            Fit(Tank,50,Y,89,61,45,22,true);
        for (double Z : {17.,28.,39.,50.,61.})
            Fit(Beam,99,50,Z,2,88,5);
    }
    else if (K == TEXT("Ladder"))
    {
        // The rails stand proud of the 10 cm wall skin on short steel brackets.
        if (I.bMounted)
            for (double Y : {6.,94.}) for (double Z : {8.,92.})
                Fit(Beam,40,Y,Z,50,9,2);
        for (double Y : {6.,94.}) Fit(Frame,75,Y,50,50,12,100);
        const int32 Rungs = FMath::Clamp(FMath::RoundToInt(I.H/30.),1,64);
        for (int32 J=0; J<Rungs; ++J)
            Fit(Beam,75,50,(J+.5)*100/Rungs,32,82,18./Rungs);
        Block(At(75,50,50),{Length*.5,Width,double(I.H)},Yaw);
    }
    else if (K == TEXT("Lift"))
    {
        Fit(Deck,50,50,2,100,100,4,true);
        Fit(Deck,50,50,96,100,100,8,true);
        Fit(Panel,3,50,48,6,100,88,true);
        for (double Y : {3.,97.})
        {
            Fit(Post,97,Y,48,6,6,88,true);
            Fit(TEXT("Rail"),50,Y,20,88,4,32,true);
        }
    }
    else
    {
        Fit(Panel,50,50,50,100,100,100,true);
    }
}
