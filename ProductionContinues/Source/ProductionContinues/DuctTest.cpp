#include "ServiceDuct.h"
#include "FactoryGame.h"
#include "Engine/World.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FServiceDuct::Test(int Step)
{
    using namespace Factory;
    const auto Position=G->Pawn->GetActorLocation();
    const auto Height=G->Pawn->GetSimpleCollisionHalfHeight();
    auto Check=[&](bool Ok,const TCHAR* Caption){ G->Expect(Ok,Caption); };
    auto Shot=[](const TCHAR* Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("Duct-"))+Name,true,false);
    };
    auto AtCover=[&](int Index)
    {
        const auto Center=Ports[Index].Center;
        return G->World->LineTraceTestByChannel(Center-FVector(0,22,0),Center+FVector(0,65,0),ECC_Pawn,
                                               FCollisionQueryParams(NAME_None,false,G->Pawn));
    };
    auto AtSill=[&]()
    {
        G->Place({-1850,3680,98},90);
        G->Player->SetControlRotation({36,90,0});
    };
    auto MoveTo=[&](double X,double Y)
    {
        const FVector Delta=FVector(X,Y,Position.Z)-Position;
        if(Delta.Size2D()>1.5) G->Pawn->AddMovementInput(Delta.GetSafeNormal2D(),1.);
    };
    if(Step==3) AtSill();
    if(Step>=12 && Step<=38) G->Held.Add(EKeys::E);
    if(Step==39)
    {
        Check(AtCover(0) && AtCover(1),TEXT("Both vent panels block the passage"));
        Check(!Equipped && Ports[0].Released==0.,TEXT("No bare-handed fastener bypass"));
        Shot(TEXT("Grille"));
        G->Pressed.Add(EKeys::F1);
    }
    if(Step==42) G->Pressed.Add(EKeys::W);
    if(Step==58)
    {
        Check(!G->bOpen && FMath::Abs(Position.X-ToolAt.X)<2,TEXT("Service wing tool bench shortcut"));
        Shot(TEXT("Tool"));
        G->Pressed.Add(EKeys::E);
    }
    if(Step==65)
    {
        Check(Equipped,TEXT("Collect screwdriver at bench"));
        AtSill();
    }
    if(Step>=80 && Step<108) G->Held.Add(EKeys::E);
    if(Step==101) Shot(TEXT("Screw"));
    if(Step==123)
    {
        Check(FMath::IsNearlyEqual(Ports[0].Released,28.*1.9/45.,.002) && AtCover(0) && !Turning,
            TEXT("Stopping mid-turn keeps the first bolt out and cover secured"));
    }
    if(Step>=126 && Step<207) G->Held.Add(EKeys::LeftMouseButton);
    if(Step==235)
    {
        Check(!AtCover(0) && Ports[0].Open() && AtCover(1),TEXT("High vent opens independently"));
        Shot(TEXT("Sill"));
        G->Pressed.Add(EKeys::SpaceBar);
    }
    if(Step==257)
    {
        Check(Busy() && Position.Z>Height+23 && !G->CanOpenMenu(),TEXT("Catch lip and lock movement"));
        Shot(TEXT("Grip"));
        G->Pressed.Add(EKeys::C);
    }
    if(Step==266)
    {
        Check(!Busy() && !G->Player->IsMoveInputIgnored() && !G->Player->IsLookInputIgnored()
            && Position.Z<Height+5 && G->CurrentGait()==EGait::Walk,TEXT("Drop safely without toggling sneak"));
        G->Pressed.Add(EKeys::SpaceBar);
    }
    if(Step==286 || Step==296 || Step==306 || Step==316) G->Pressed.Add(EKeys::SpaceBar);
    if(Step==313) Check(Busy() && Strokes==3,TEXT("Repeat presses lift the operator"));
    if(Step==328) Shot(TEXT("Pull"));
    if(Step==375)
    {
        Check(!Busy() && Position.Y>3840 && Position.Z-Height>198 && Position.Z-Height<205,
            TEXT("Pull-up clears the lip and lands inside vent"));
        Check(G->CurrentGait()==EGait::Crawl && G->Movement->IsMovingOnGround() &&
            !G->Player->IsMoveInputIgnored(),TEXT("Real crawl capsule takes control"));
        Shot(TEXT("Elbow"));
    }

    // From here to the return drop the sole driver of position is pawn input.
    if(Step>=376 && Step<670) MoveTo(-1850,4150);
    if(Step==657)
    {
        Check(FMath::Abs(Position.Y-4150)<9,TEXT("High elbow reached on hands and knees"));
        G->Player->SetControlRotation({-10,180,0});
    }
    if(Step==675) Shot(TEXT("Ramp"));
    if(Step>=670 && Step<1775) MoveTo(-3000,4150);
    if(Step==1190)
    {
        Check(FMath::Abs(Position.X+2425)<47 && FMath::Abs(Position.Z-Height-100)<13 &&
            G->Movement->IsMovingOnGround(),TEXT("Supported on the continuous descending incline"));
        Shot(TEXT("Middle"));
    }
    if(Step==1760)
    {
        Check(FMath::Abs(Position.X+3000)<9 && Position.Z<Height+7,TEXT("Reach low elbow without falling through floor"));
        G->Player->SetControlRotation({4,-90,0});
    }
    if(Step>=1775 && Step<2040) MoveTo(-3000,3890);
    if(Step==2039)
    {
        Check(FMath::Abs(Position.Y-3890)<9 && AtCover(1),TEXT("Second cover still blocks exit from inside"));
        Shot(TEXT("Return"));
    }
    if(Step>=2045 && Step<2150) G->Held.Add(EKeys::E);
    if(Step==2180)
    {
        Check(Ports[1].Open() && !AtCover(1),TEXT("Undo second cover from inside the duct"));
        Shot(TEXT("Exit"));
    }
    if(Step>=2181 && Step<2405) MoveTo(-3000,3680);
    if(Step==2405)
    {
        Check(Position.Y<3700 && G->CurrentGait()==EGait::Crawl,TEXT("Continuous route to the floor exit"));
        G->Pressed.Add(EKeys::C);
        G->Player->SetControlRotation({-37,90,0});
    }
    if(Step==2434)
    {
        Check(G->CurrentGait()==EGait::Walk,TEXT("Stand again in the aisle"));
        Shot(TEXT("Low"));
    }
    if(Step>=2435 && Step<2470) MoveTo(-3000,4150);
    if(Step==2470)
    {
        Check(Position.Y>3720 && Position.Y<3790,TEXT("Low header physically stops a standing player"));
        G->Pressed.Add(EKeys::C);
    }
    if(Step>=2470 && Step<2500) G->Held.Add(EKeys::C);
    if(Step>=2500 && Step<2915) MoveTo(-3000,4150);
    if(Step==2630) G->Pressed.Add(EKeys::C);
    if(Step==2670)
    {
        Check(Position.Y>3880 && G->CurrentGait()==EGait::Crawl,TEXT("Duct prevents standing even after a stand request"));
    }
    if(Step==2900)
    {
        Check(FMath::Abs(Position.Y-4150)<9,TEXT("Enter low opening in reverse"));
        G->Player->SetControlRotation({10,0,0});
    }
    if(Step>=2915 && Step<4015) MoveTo(-1850,4150);
    if(Step==3125) Shot(TEXT("Uphill"));
    if(Step==4000)
    {
        Check(FMath::Abs(Position.X+1850)<9 && Position.Z-Height>197,TEXT("Climb the incline in reverse"));
        G->Player->SetControlRotation({-6,-90,0});
    }
    if(Step>=4015 && Step<4680) MoveTo(-1850,3650);
    if (Step==4360 || Step==4380 || Step==4410 || Step==4450)
        UE_LOG(LogTemp,Display,TEXT("Return duct %d %s height %.1f mode %d vel %s floor %s"),Step,*Position.ToString(),
            double(Height),int(G->Movement->MovementMode),*G->Movement->Velocity.ToString(),*GetNameSafe(G->Movement->CurrentFloor.HitResult.GetActor()));
    if (Step==4460)
        Check(Position.Y<3710 && Position.Z<Height+6 && G->Movement->IsMovingOnGround(),
            TEXT("High exit clears the sill after a blocked stand request"));
    if (Step==4670) Shot(TEXT("Landing"));
    if(Step==4680)
    {
        Check(Position.Y<3710 && Position.Z<Height+6 && G->Movement->IsMovingOnGround(),
            TEXT("Return to aisle under gravity through the upper opening"));
        Reset();
        Check(!Equipped && !Busy() && AtCover(0) && AtCover(1),TEXT("Restore both physical covers and the tool"));
        Jump();
    }
    if(Step==4700) G->Pressed.Add(EKeys::LeftMouseButton);
    if(Step==4705)
    {
        Check(Equipped,TEXT("Can retrieve the screwdriver with LMB after reset"));
        G->FinishTest();
    }
}
#endif
