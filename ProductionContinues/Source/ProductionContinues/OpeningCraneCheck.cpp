#include "FactoryOpening.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"

using namespace Factory;

// The short opening smoke suite has a fixed frame budget. Exercise the same
// drive and collision model here. CraneWalk additionally uses real key input.
void FFactoryOpening::BenchLift()
{
    Crane.TakeOver();
    for (int I=0;I<1900 && !(Crane.Clear() && Crane.Hook().Z>=990.);++I)
    {
        const FVector Delta=Crane.S4()-Crane.Hook();
        FVector Input=FVector::ZeroVector;
        bool Grip=false;
        if (Crane.Load()=="CargoLift") Input.Z=1;
        else if (!Crane.Aligning())
        {
            if (FMath::Abs(Delta.X)>50) Input.X=FMath::Sign(Delta.X);
            else if (FMath::Abs(Delta.Y)>48) Input.Y=FMath::Sign(Delta.Y);
            else if (Crane.Ready() && Crane.Target()=="CargoLift") Grip=true;
            else Input.Z=-1;
        }
        Crane.Update(1./45.,Input,Grip);
    }
}

// Walk each passage with the actual capsule. Enter the last one in full
// view of the cross-aisle patrol, with real damage enabled.
void FFactoryOpening::CheckCrawl(int Frame)
{
    if (Frame<5) return;
    const int Run=(Frame-5)/1460, T=(Frame-5)%1460;
    if (Run==4)
    {
        if (T==0)
        {
            JumpTo(8);
            Place(Units[1].Position()+FVector(410,0,500+StandingHalfHeight),180);
        }
        if (T==14)
        {
            Expect(!Units[1].IsChasing(),TEXT("No acquisition above the shelf"));
            Place(Units[1].Position()+FVector(410,0,StandingHalfHeight+2),180);
        }
        if (T==33) Expect(Units[1].IsChasing(),TEXT("Same approach visible on the floor"));
        // Allow the capsule to land before pressing C. Airborne input is intentionally ignored.
        if (T==28) Pressed.Add(EKeys::C);
        if (T>=28 && T<49) Held.Add(EKeys::C);
        if (T==49) Expect(CurrentGait()==EGait::Crawl && Health==100,
            TEXT("Enter exposed crawl before the first hit"));
        if (T==134)
        {
            Expect(CurrentGait()==EGait::Crawl && Health<100 && !UnderRack(),
                TEXT("Crawling in the open does not protect from a strike"));
            FinishTest();
        }
        return;
    }
    const FVector Start=Pos(Indexed(TEXT("CrawlIn"),Run));
    const FVector Mid=Pos(Indexed(TEXT("CrawlMid"),Run));
    const FVector Exit=Pos(Indexed(TEXT("CrawlOut"),Run));
    const FVector Direction=(Exit-Start).GetSafeNormal2D();
    const bool Live=Run==3;
    if (T==0)
    {
        if (Live)
        {
            Action("CoverTest");
            Expect(FVector::Dist2D(Feet(),Start)<5 && Dark && Checkpoint==7,TEXT("F10 under-rack start"));
            // Begin on the open patrol line. The cart alongside the aperture
            // can occlude a stationary worker who starts beside the sign.
            const FVector Lane=Start+Direction*((Pos("Guard3")-Start)|Direction);
            Place(Lane+FVector(0,0,StandingHalfHeight+2),Direction.Rotation().Yaw);
            BayAt=0;
        }
        else
        {
            JumpTo(8);
            Place(Start+FVector(0,0,StandingHalfHeight+2),Direction.Rotation().Yaw);
        }
        bLethal=true; bPeaceful=!Live;
        Fuse=true; GridPower(true);
    }
    if (Live && T>=8 && T<57)
    {
        Held.Add(EKeys::W);
        Held.Add(EKeys::LeftShift);
        if (((Start-Feet())|Direction)>25.) Pawn->AddMovementInput(Direction,1.f);
    }
    if (Live && T==22)
        Expect(Units[2].IsChasing() && !UnderRack() && bLethal,TEXT("Live pursuit at the service opening"));
    const int Duck=Live ? 57 : 10;
    if (T==Duck) Pressed.Add(EKeys::C);
    if (T>=Duck && T<=Duck+21) Held.Add(EKeys::C);
    if (T==Duck+24) Expect(CurrentGait()==EGait::Crawl && !UnderRack(),TEXT("Deep crawl outside the opening"));
    if (T>=Duck+25 && T<580 && ((Mid-Feet())|Direction)>3.) Pawn->AddMovementInput(Direction,1.f);
    if (Live && T>500 && T<=880 && UnderRack() && Units[2].IsPatrolling()) BayAt=T;
    if (Live && T%90==0)
        UE_LOG(LogTemp,Display,TEXT("Passage %d player %s robot %s chase=%d patrol=%d covered=%d"),
            T,*Feet().ToString(),*Units[2].Position().ToString(),int(Units[2].IsChasing()),int(Units[2].IsPatrolling()),int(UnderRack()));
    if (T==583)
    {
        UE_LOG(LogTemp,Display,TEXT("Crawl %d at %s, expected %s, HP %.1f"),Run,*Feet().ToString(),*Mid.ToString(),double(Health));
        Expect(UnderRack() && FVector::Dist2D(Feet(),Mid)<15 && Health==100,
            TEXT("Crawl into physical cover without damage"));
    }
    if (T==880 && Live)
        Expect(UnderRack() && !Units[2].IsChasing() && BayAt>500 && Health==100,
            TEXT("Search expires at the last sighting and patrol resumes"));
    if (T>=885 && T<1430)
    {
        Held.Add(EKeys::W);
        if (T>=891) Held.Add(EKeys::LeftShift);
        if (((Exit-Feet())|Direction)>6.) Pawn->AddMovementInput(Direction,1.f);
    }
    if (T==935)
        Expect(CurrentGait()==EGait::Crawl && UnderRack(),TEXT("Held sprint cannot stand under a low rack"));
    if (T==1428)
    {
        UE_LOG(LogTemp,Display,TEXT("Exit %d at %s, expected %s"),Run,*Feet().ToString(),*Exit.ToString());
        Expect(!UnderRack() && CurrentGait()==EGait::Sprint && ((Feet()-Mid)|Direction)>445.,
            TEXT("Clear the opposite lip and sprint automatically"));
    }
}

void FFactoryOpening::CheckCrane(int Frame)
{
    bLethal=false;
    if (Frame<5) return;
    if (FParse::Param(FCommandLine::Get(),TEXT("IntakeTest")))
    {
        if (Frame==5) JumpTo(6);
        if (Frame==70)
        {
            const auto* Incoming=Part("Freight0")->GetStaticMeshComponent();
            const auto* Blocker=Part("CargoLift")->GetStaticMeshComponent();
            Expect(Incoming->GetStaticMesh()==Blocker->GetStaticMesh() &&
                   Incoming->GetComponentScale().Equals(Blocker->GetComponentScale(),.001),
                   TEXT("Same case and scale at intake and S4"));
            Expect(AwaitIntake && Crane.Automatic() && Crane.Load().IsNone() && !InMotion &&
                FVector::Dist(Part("Freight0")->GetActorLocation(),Pos("IntakeLoad"))<1.,
                TEXT("The first work order waits outside dispatch control"));
            Place(Pos("BayThreshold")+FVector(15,0,StandingHalfHeight+2),0);
        }
        if (Frame==83) Expect(!AwaitIntake && InMotion && Crane.Velocity().Z<0,
                              TEXT("Crossing the threshold starts the real lowering stroke"));
        if (Frame==175)
        {
            UE_LOG(LogTemp,Display,TEXT("Intake load %s at %s"),*Crane.Load().ToString(),*Crane.Hook().ToString());
            Expect(Crane.Load()=="Freight0" && Crane.Automatic() && !Crane.Clear() &&
                   Part("Freight0")->GetActorLocation().Z>Pos("IntakeLoad").Z+40.,
                   TEXT("An identical case rises in front of the gallery while S4 stays blocked"));
            Place(Pos("Start6")+FVector(0,0,StandingHalfHeight+3),0);
        }
        if (Frame==255)
        {
            Expect(Crane.Load()=="Freight0" && !AwaitIntake && Crane.Hook().Z>750.,
                   TEXT("Stepping back does not rewind the lift"));
            Place(Pos("Start7")+FVector(0,0,StandingHalfHeight+3),0);
        }
        if (Frame==545)
            Expect(Crane.Hook().X>Pos("IntakeLoad").X+320. && Crane.Load()=="Freight0" && !Crane.Blocked(),
                   TEXT("Spreader carries the consignment over the first racks"));
        if (Frame==560)
        {
            double West=Crane.Cab().X;
            for (int I=0;I<3400 && Crane.Transfers()<3;++I)
            {
                Crane.Update(.05);
                West=FMath::Min(West,Crane.Cab().X);
            }
            UE_LOG(LogTemp,Display,TEXT("Intake transfers %d at %s stops %d"),Crane.Transfers(),*Crane.Hook().ToString(),int(Crane.BlockMask()));
            Expect(Crane.Transfers()>=3 && West<Pos("Start7").X+210 && !Crane.Clear(),
                   TEXT("First delivery joins the ordinary return and long haul"));
            JumpTo(7,true);
            Expect(AwaitIntake && Crane.Transfers()==0 && Crane.Load().IsNone() &&
                   FVector::Dist2D(Crane.Hook(),Pos("IntakeLoad"))<1.,
                   TEXT("Gallery retry restores the intake order"));
        }
        if (Frame==680)
        {
            Expect(Crane.Load()=="Freight0" && !Driving,TEXT("Gallery retry can lift again"));
            FinishTest();
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("CraneRoutes")))
    {
        if (Frame==5)
        {
            JumpTo(8); BayMode=3; BayAt=Frame;
            Place(Pos("StairWalk0")+FVector(0,0,StandingHalfHeight+3),90.);
        }
        else WalkBay();
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("CraneWalk")))
    {
        if (Frame==5) { JumpTo(7); InBayWalk=true; BayAt=Frame; }
        else WalkBay();
        return;
    }
    if (Frame==5) { JumpTo(8); StrikesBefore=BeamHits; }
    if (Frame==12 || Frame==222)
    {
        Place(Pos("DuckPoint")+FVector(0,0,StandingHalfHeight+2),180.);
    }
    if (Frame==19) Pressed.Add(EKeys::C);
    if (Frame==191)
    {
        Expect(BeamHits==StrikesBefore && Near("DuckPoint",60) && Pawn->GetSimpleCollisionHalfHeight()<68 &&
               Crane.Cab().X<Pos("DuckPoint").X-240,TEXT("Crouch clears both moving flanges"));
        Pressed.Add(EKeys::C);
    }
    if (Frame==211) JumpTo(8);
    if (Frame==332)
        Expect(BeamHits>StrikesBefore && Feet().Y<Pos("DuckPoint").Y-162 && Feet().Z<Pos("DuckPoint").Z-58,TEXT("Bridge knocks a standing worker off the rack"));
    if (Frame==335) JumpTo(8);
    if (Frame==2900)
    {
        Expect(Crane.Transfers()>=2 && Crane.Automatic(),TEXT("Unattended work cycle delivers in both directions"));
        UE_LOG(LogTemp,Display,TEXT("Freight transfers %d at %s, stops %d"),Crane.Transfers(),*Crane.Hook().ToString(),int(Crane.BlockMask()));
        JumpTo(8);
        for (int I=0;I<2500 && Crane.Load().IsNone();++I) Crane.Update(.02);
        Expect(Crane.Load()=="Freight0",TEXT("Automatic pickup uses the physical freight"));
        Crane.TakeOver();
        for (int I=0;I<130;++I) Crane.Update(.02,FVector(0,0,1));
        Expect(Crane.Load()=="Freight0" && !Crane.Automatic() && !Crane.Ready(),TEXT("Takeover retains a suspended load"));
        Crane.Update(.02,FVector::ZeroVector,true);
        Expect(!Crane.Aligning() && Crane.Load()=="Freight0",TEXT("No release in mid air"));
        const double X=Crane.Hook().X;
        for (int I=0;I<114;++I) Crane.Update(.02,FVector(1,0,0));
        for (int I=0;I<260 && !Crane.Ready();++I) Crane.Update(.02,FVector(0,0,-1));
        Crane.Update(.02,FVector::ZeroVector,true);
        for (int I=0;I<100;++I) Crane.Update(.02);
        Expect(Crane.Load().IsNone() && Part("Freight0")->GetActorLocation().X>X+390 &&
            FMath::Abs(Part("Freight0")->GetActorLocation().Z-Pos("Freight0").Z)<1,TEXT("Free placement on supported floor"));
        // Use the physical corridors, actual mesh bounds and real coupler on
        // every loose load. Each independent trial starts from the same layout.
        for(int I=0;Base.Contains(Indexed(TEXT("Freight"),I));++I)
        {
            Crane.Reset();
            Crane.TakeOver();
            const FName Id=Indexed(TEXT("Freight"),I);
            const FBox Box=Part(Id)->GetComponentsBoundingBox(true);
            const FVector Top(Box.GetCenter().X,Box.GetCenter().Y,Box.Max.Z);
            auto TravelTo=[&](int Axis,double Dest)
            {
                for (int Step=0;Step<420;++Step)
                {
                    const double Gap=Dest-Crane.Hook()[Axis];
                    const double V=Crane.Velocity()[Axis];
                    if (FMath::Abs(Gap)<3 && FMath::Abs(V)<5) return;
                    FVector Demand=FVector::ZeroVector;
                    Demand[Axis]=FMath::Clamp((Gap-V*FMath::Abs(V)/1960.)*.017,-1.,1.);
                    Crane.Update(.05,Demand);
                    if (Crane.BlockMask() & (1<<Axis)) return;
                }
            };
            TravelTo(2,1550.);
            // Enter the rear aisle at the low weighbridge. The high rack and
            // the landing physically prevent a straight crossing above them.
            const bool Rear=Top.Y>1600.;
            TravelTo(0,Rear?Pos("Freight12").X:Top.X);
            TravelTo(1,Top.Y);
            if (Rear) TravelTo(0,Top.X);
            TravelTo(2,Top.Z+52.);
            Crane.Update(.02,FVector::ZeroVector,true);
            for (int J=0;J<100 && Crane.Aligning();++J) Crane.Update(.02);
            for (int J=0;J<28;++J) Crane.Update(.03,FVector(0,0,1));
            const bool Moved=Crane.Load()==Id && Part(Id)->GetActorLocation().Z>Pos(Id).Z+50.;
            if (!Moved) UE_LOG(LogTemp,Error,TEXT("Blocked %s at %s for %s stops %d"),
                *Id.ToString(),*Crane.Hook().ToString(),*Top.ToString(),int(Crane.BlockMask()));
            Expect(Moved,*FString::Printf(TEXT("Reach, grip and lift %s"),*Id.ToString()));
        }
        Crane.Reset();
        double West=Crane.Cab().X;
        for(int I=0;I<4000 && Crane.Transfers()<3;++I)
        {
            Crane.Update(.05);
            West=FMath::Min(West,Crane.Cab().X);
        }
        Expect(West<Pos("Start7").X+210 && Crane.Transfers()>=3,TEXT("Automatic freight reaches the entrance and returns"));
        Crane.Reset();
        BenchLift();
        Expect(Crane.Clear() && Crane.Load()=="CargoLift",TEXT("S4 can stay suspended"));
        for(int I=0;I<130;++I) Crane.Update(.03,FVector(0,0,1));
        for(int I=0;I<175;++I) Crane.Update(.03,FVector(0,1,0));
        for(int I=0;I<350 && !Crane.Ready();++I) Crane.Update(.03,FVector(0,0,-1));
        Crane.Update(.02,FVector::ZeroVector,true);
        for(int I=0;I<125;++I) Crane.Update(.02);
        UE_LOG(LogTemp,Display,TEXT("S4 moved to %s load %s"),*Crane.Hook().ToString(),*Crane.Load().ToString());
        Expect(Crane.Clear() && Crane.Load().IsNone() && Crane.S4().Y>Pos("CargoLift").Y+750 &&
            FMath::Abs(Part("CargoLift")->GetActorLocation().Z-Pos("CargoLift").Z)<3,TEXT("S4 placed on an unmarked floor"));
        Crane.Update(.02,FVector::ZeroVector,true);
        for(int I=0;I<80;++I) Crane.Update(.02,FVector(0,0,1));
        Expect(Crane.Load()=="CargoLift" && Crane.S4().Z>500,TEXT("Free S4 load can be picked up again"));
        for(int I=0;I<210;++I) Crane.Update(.03,FVector(0,-1,0));
        for(int I=0;I<220;++I) Crane.Update(.03,FVector(0,0,-1));
        Expect(!Crane.Clear(),TEXT("Lowering into the threshold blocks S4 again"));
        Action("CabTest");
        Expect(InCab() && Driving && !Crane.Automatic(),TEXT("Operator in moving cabin"));
    }
    if (Frame>=2901 && Frame<=2970) Held.Add(EKeys::A);
    if (Frame>=2971 && Frame<=3020) Held.Add(EKeys::S);
    if (Frame==3034)
    {
        Expect(InCab() && Crane.Cab().X<Pos("Cab0").X-330 && Crane.Cab().Y>Pos("Cab0").Y+160,
               TEXT("Passenger follows bridge and independent cross travel"));
        Pressed.Add(EKeys::E);
    }
    if (Frame==3052)
    {
        Expect(!Driving && !Crane.Automatic() && InCab(),TEXT("Leave controls on the live deck"));
        JumpTo(8,true);
        Expect(Crane.Automatic() && !Driving && !Crane.Clear() && !Crane.Transfers() &&
            FVector::Dist(Part("Freight0")->GetActorLocation(),Pos("Freight0"))<1,TEXT("Retry resets cargo and automatic operation"));
        FinishTest();
    }
}

void FFactoryOpening::WalkBay()
{
    if (BayMode==1) { DriveTest(TestStep); return; }
    const FName Key=Indexed(BayMode==3?TEXT("StairWalk"):BayMode==4?TEXT("AltWalk"):BayMode==5?TEXT("EastWalk"):
        BayMode==6?TEXT("RightWalk"):BayMode==2?TEXT("DockWalk"):TEXT("BayWalk"),BayLeg);
    if (TestStep-BayAt>1450)
    {
        UE_LOG(LogTemp,Error,TEXT("Stopped at %s for %s (velocity %s)"),*Feet().ToString(),*Key.ToString(),*Movement->Velocity.ToString());
        Expect(false,TEXT("High bay traversable")); FinishTest(); return;
    }
    if (Worker.Rig.Traverse.Active())
    {
        if (Worker.Rig.Traverse.Hanging() && TestStep%6==0) Pressed.Add(EKeys::SpaceBar);
        return;
    }
    if (!Base.Contains(Key))
    {
        if (BayMode==6)
        {
            Expect(Dark && Units[1].HasSearchlight() && BayLeg==20 && Feet().Z>950,
                TEXT("Right from the entry gallery across C2, two gaps and C4 to the crane"));
            FinishTest(); return;
        }
        if (BayMode>=3)
        {
            Expect(BayLeg>1 && Feet().Z>950,BayMode==3?TEXT("Climb the broken stair"):
                BayMode==4?TEXT("Climb the west stacks"):TEXT("Climb the east stacks"));
            if (BayMode==5) { JumpTo(7); BayMode=6; BayLeg=0; BayAt=TestStep; return; }
            JumpTo(8); ++BayMode; BayLeg=0; BayAt=TestStep;
            Place(Pos(BayMode==4?"AltWalk0":"EastWalk0")+FVector(0,0,StandingHalfHeight+3),90.);
            return;
        }
        if (!BayMode)
        {
            Expect(Checkpoint==8 && Dark && BeamHits==0,TEXT("Patrol aisle, stacks, racks and low crossing to gallery"));
            BayMode=1; BayAt=TestStep;
            return;
        }
        const bool All=FParse::Param(FCommandLine::Get(),TEXT("OpeningThrough"));
        Expect(Clear && Dark && Crane.Clear() && !Driving,TEXT("Return on foot from the cabin through S4"));
        if (All) Expect(Unbraced && Revealed && Transfer && BridgeCount==3 && Pushed && PanelTried &&
            Powered && Entry && RailDown && JumpIssued && Fallen && Open && ReadPhone && Awake && Safe &&
            Clear,TEXT("Continuous yard to S4 with no waypoint teleports"));
        FinishTest(); return;
    }
    const FVector Offset=Pos(Key)-Feet();
    auto* Node=Part(Key);
    const bool Climb=Node->ActorHasTag("TapStep") || Node->ActorHasTag("TapGrip");
    if (Offset.Size2D()>(Climb?6.:13.) || FMath::Abs(Offset.Z)>25 || Movement->IsFalling())
    {
        FVector Direction=Offset.GetSafeNormal2D();
        Player->SetControlRotation(Direction.Rotation());
        if (Offset.Size2D()>3.) Pawn->AddMovementInput(Direction,1.f);
        return;
    }
    const FVector Facing=Base.FindChecked(Key).GetRotation().GetForwardVector();
    Player->SetControlRotation(Facing.Rotation());
    if (Climb)
    {
        if (Movement->Velocity.Size2D()>5 || (Forward|Facing)<.999) return;
        Pressed.Add(EKeys::SpaceBar);
    }
    if (Node->ActorHasTag("TapJump"))
    {
        Pressed.Add(EKeys::SpaceBar);
        Pawn->AddMovementInput(Facing,1.f);
    }
    if (Node->ActorHasTag("TapDuck") || Node->ActorHasTag("TapRise")) Pressed.Add(EKeys::C);
    UE_LOG(LogTemp,Display,TEXT("Reached %s at %s"),*Key.ToString(),*Feet().ToString());
    ++BayLeg;
    BayAt=TestStep;
}

// Rehearse a live jump, a moving-base ride, operator input and the jump back.
// These are test steering decisions only. No timing or waypoint enters gameplay.
void FFactoryOpening::DriveTest(int Frame)
{
    const FVector P=Feet(),Cab=Crane.Cab(),V=Crane.Velocity(),Hook=Crane.Hook(),S4=Crane.S4();
    const FVector Gallery=Pos(BayStage>=16 && BayStage<=18?"DockExit":"Start8");
    auto Next=[&](int Stage)
    {
        UE_LOG(LogTemp,Display,TEXT("Cab stage %d at %s, hook %s, load %s"),Stage,*P.ToString(),*Hook.ToString(),*Crane.Load().ToString());
        BayStage=Stage; BayAt=Frame;
    };
    if (Frame-BayAt>4800 || (BayStage<4 && P.Z<1460))
    {
        UE_LOG(LogTemp,Error,TEXT("Stopped stage %d, feet %s cab %s hook %s mask %d"),
            BayStage,*P.ToString(),*Cab.ToString(),*Hook.ToString(),int(Crane.BlockMask()));
        Expect(false,TEXT("Cab route")); FinishTest(); return;
    }
    const auto Key=[&](double Gap,double Speed,FKey PosKey,FKey NegKey)
    {
        if (FMath::Abs(Gap)<6. && FMath::Abs(Speed)<6.) return true;
        const double Error=Gap-Speed*FMath::Abs(Speed)/(Crane.Load().IsNone()?1960.:1380.);
        if (FMath::Abs(Gap)<69.) Held.Add(EKeys::LeftShift);
        if (FMath::Abs(Error)>3.) Held.Add(Error>0?PosKey:NegKey);
        return false;
    };
    auto X=[&](double Goal){return Key(Goal-Hook.X,V.X,EKeys::D,EKeys::A);};
    auto Y=[&](double Goal){return Key(Goal-Hook.Y,V.Y,EKeys::S,EKeys::W);};
    auto Z=[&](double Goal){return Key(Goal-Hook.Z,V.Z,EKeys::SpaceBar,EKeys::LeftControl);};
    switch(BayStage)
    {
    case 0:
        Player->SetControlRotation(FRotator(0,-90,0));
        if (FMath::Abs(Cab.X+V.X*1.04-P.X)<5 && FMath::Abs(V.X)>150) Next(19);
        break;
    case 19:
        Pawn->AddMovementInput(FVector(0,-1,0),1.f);
        if (P.Y<Gallery.Y-35.)
        {
            Pressed.Add(EKeys::SpaceBar);
            Next(1);
        }
        break;
    case 1:
        if (P.Y>Cab.Y+31) Pawn->AddMovementInput(FVector(0,-1,0),1.f);
        if (!Movement->IsFalling() && InCab()) Next(2);
        break;
    case 2:
        if (Frame-BayAt<32) break;
        Expect(InCab() && Crane.Automatic(),TEXT("Moving cabin carries the walking passenger"));
        Pressed.Add(EKeys::E);
        Next(3);
        break;
    case 3:
        Expect(Driving && !Crane.Automatic(),TEXT("In-cab takeover with E"));
        Next(Crane.Load().IsNone()?7:4);
        break;
    case 4: if (X(Pos("TransferB").X)) Next(5); break;
    case 5:
        if (Crane.Ready()) { Pressed.Add(EKeys::LeftMouseButton); Next(6); }
        else Held.Add(EKeys::LeftControl);
        break;
    case 6: if (Crane.Load().IsNone()) Next(7); break;
    case 7: if (Z(1320.)) Next(8); break;
    case 8: if (X(S4.X)) Next(9); break;
    case 9: if (Y(S4.Y)) Next(10); break;
    case 10:
        if (Crane.Ready() && Crane.Target()=="CargoLift") { Pressed.Add(EKeys::LeftMouseButton); Next(11); }
        else Held.Add(EKeys::LeftControl);
        break;
    case 11:
        if (Crane.Load()=="CargoLift") Next(12);
        break;
    case 12:
        if (!Crane.Clear()) Held.Add(EKeys::SpaceBar);
        else
        {
            Expect(Crane.Load()=="CargoLift" && Part("CargoLift")->GetActorLocation().Z>Pos("CargoLift").Z+170,
                   TEXT("S4 clearance does not release the load"));
            Next(13);
        }
        break;
    case 13: if (Z(1510.)) Next(14); break;
    case 14: if (X(Pos("DockCab").X)) Next(16); break;
    case 16:
        Pressed.Add(EKeys::E); Next(17); break;
    case 17:
        Player->SetControlRotation(FRotator(0,90,0));
        Pawn->AddMovementInput(FVector(0,1,0),1.f);
        if (P.Y>Cab.Y+72 && !Movement->IsFalling())
        {
            Pressed.Add(EKeys::SpaceBar); Next(18);
        }
        break;
    case 18:
        if (P.Y<Gallery.Y-10) Pawn->AddMovementInput(FVector(0,1,0),1.f);
        if (Frame-BayAt>20 && !Movement->IsFalling() && Near("DockExit",120))
        {
            Expect(!Driving && !InCab() && Crane.Load()=="CargoLift",TEXT("Exit at S4 with cargo suspended"));
            BayLeg=0; BayMode=2; BayAt=Frame;
        }
        break;
    }
}

void FFactoryOpening::CraneReview()
{
    const int Frame=++CabShotFrame;
    if (Frame>=585 && Frame<610) Held.Add(EKeys::C);
    auto Look=[this](FVector Point,FRotator Angle) {
        Place(Point+FVector(0,0,StandingHalfHeight+3),Angle.Yaw);
        Player->SetControlRotation(Angle);
    };
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FString(TEXT("Crane-"))+Name+TEXT(".png"),true,false);
    };
    switch(Frame)
    {
    case 3: bLethal=false; JumpTo(7); break;
    case 40: Player->SetControlRotation({-8,6,0}); break;
    case 77: Shot(TEXT("Hall"));break;
    case 78: JumpTo(8); Look(Pos("BayWalk5")-FVector(216,32,0),{13,51,0});
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        break;
    case 114: Shot(TEXT("Ascent"));break;
    case 116: JumpTo(8);
        Fuse=true;
        GridPower(true);
        for(int I=0;I<123;++I) Crane.Update(.05);
        Look(Pos("BayWalk29"),{-9,-116,0});
        if (Worker.Value("torch")==TEXT("On")) Worker.Action("torch");
        break;
    case 154: Shot(TEXT("Stacks"));break;
    case 156: JumpTo(8); Look(Pos("DuckPoint"),{-12,-10,0});
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        break;
    case 160: Pressed.Add(EKeys::C);break;
    case 193: Shot(TEXT("Beam"));break;
    case 198: JumpTo(8);Look(Pos("Start8"),{-8,-121,0});
        if (Worker.Value("torch")==TEXT("On")) Worker.Action("torch");
        break;
    case 230: Shot(TEXT("Jump"));break;
    case 232: Action("CabTest");break;
    case 265: Shot(TEXT("Cabin"));break;
    case 266:
        for(int I=0;I<122;++I) Crane.Update(.04,FVector(0,0,-1));
        Player->SetControlRotation(FRotator(-70,-90,0)); break;
    case 295: Shot(TEXT("Hook"));break;
    case 296: Action("CabTest"); BenchLift(); Player->SetControlRotation(FRotator(-57,-87,0)); break;
    case 326: Shot(TEXT("Lock"));break;
    case 330: JumpTo(8); Look(Pos("StairWalk0")-FVector(0,220,0),{13,90,0});
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        break;
    case 360: Shot(TEXT("Stair"));break;
    case 365: JumpTo(8); Look(Pos("DockExit"),{-20,85,0});
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        break;
    case 395: Shot(TEXT("Dock"));break;
    case 401: JumpTo(7); Look(Pos("RightWalk1")-FVector(0,320,0),{-4,80,0});break;
    case 435: Shot(TEXT("Right"));break;
    case 437: Look(Pos("RightWalk5")-FVector(140,0,0),{-20,8,0});break;
    case 474: Shot(TEXT("Crossing"));break;
    case 476: JumpTo(8);
        Fuse=true; GridPower(true);
        Look(Units[1].Position()+FVector(690,0,0),{-6,180,0});
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        break;
    case 516: Shot(TEXT("Run"));break;
    case 530: Shot(TEXT("Stride"));break;
    case 538: JumpTo(8);Look(Pos("CrawlIn1")-FVector(165,0,0),{-18,0,0});
        if (Worker.Value("torch")!=TEXT("On")) Worker.Action("torch");
        break;
    case 577: Shot(TEXT("Hide"));break;
    case 578: Look(Pos("CrawlIn1"),{0,0,0});break;
    case 585: Pressed.Add(EKeys::C);break;
    case 634: Shot(TEXT("Low"));break;
    case 643: JumpTo(7); Look(Pos("BayThreshold")+FVector(50,0,0),{-7,0,0});
        if (Worker.Value("torch")==TEXT("On")) Worker.Action("torch");
        break;
    case 674: Shot(TEXT("Entry"));break;
    case 675: Look(Pos("Start7"),{-12,-19,0});break;
    case 713: Shot(TEXT("Latch"));break;
    case 805: Shot(TEXT("Lift"));break;
    case 817: Player->SetControlRotation({-12,-39,0});break;
    case 853: Shot(TEXT("ExitView"));break;
    case 860: Look(Pos("BayWalk3"),{7,-83,0});break;
    case 912: Shot(TEXT("Outage"));break;
    case 920: Look(Pos("CargoLift")+FVector(75,845,0),{11,-94,0});break;
    case 971: Shot(TEXT("Sealed"));break;
    case 985: JumpTo(8); BenchLift(); Look(Pos("CargoLift")+FVector(75,845,0),{11,-94,0});break;
    case 1031: Shot(TEXT("Open"));break;
    case 1040: UE_LOG(LogTemp,Display,TEXT("Crane review finished"));FPlatformMisc::RequestExitWithStatus(false,0);break;
    }
}
#endif
