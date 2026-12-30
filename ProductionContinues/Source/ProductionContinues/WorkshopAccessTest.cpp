#include "Workshop.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void FWorkshop::TestAccess(int Step)
{
    auto Shot=[](const TCHAR* Name){
        if (FParse::Param(FCommandLine::Get(),TEXT("FactoryShots")))
            FScreenshotRequest::RequestScreenshot(FString(TEXT("Access-"))+Name,true,false);
    };
    static int LastBlows=0;
    static bool Crossed=false;
    if (Step==4)
    {
        LastBlows=0;
        Crossed=false;
        Expect(WingWalls.Num()==2,TEXT("service entrance replaces only the two west wall actors"));
        Pressed.Add(EKeys::F1);
    }
    if (Step==8) Pressed.Add(EKeys::A);
    if (Step==12) Expect(Robot.Drilling() && Access.Barred() && !bOpen,TEXT("F1 sets up live breach drill"));
    if (Step==43) Pressed.Add(EKeys::RightMouseButton);
    if (Step>=43 && Step<=120) Held.Add(EKeys::RightMouseButton);
    if (Step==90)
    {
        Expect(Access.Peeking(),TEXT("watch guard approach from behind a barricade"));
        Shot(TEXT("Peek"));
    }
    if (Step==145) Shot(TEXT("Door"));
    if (Step==250) Shot(TEXT("Splitting"));
    if (Step==365) Shot(TEXT("Breach"));
    if (Step>=10 && Step<=450 && Access.Blows()!=LastBlows)
    {
        Expect(Access.Blows()==LastBlows+1 && Robot.Position.Y<2010 && (Access.Blows()==5)==Access.Broken(),
            TEXT("one blow per hammer cycle before crossing"));
        LastBlows=Access.Blows();
    }
    if (Step>10 && Step<=450 && LastBlows==5 && !Robot.Drilling() && !Crossed)
    {
        // Once the drill ends, patrol can move in either direction.
        Crossed=true;
        const double Gap=FVector2D::Distance(FVector2D(Pawn->GetActorLocation()),Robot.Position);
        Expect(Robot.Position.Y>2010 && Gap>=79.,TEXT("breach stops short of the observer"));
    }
    if (Step==450)
    {
        Expect(LastBlows==5 && Access.Broken() && Crossed,TEXT("guard crosses after five hits"));
        Access.Jump(false);
        Robot.BeginDoorDrill();
        Robot.EndDoorDrill();
        bPeaceful=bLethal=false;
        Robot.HearImpact({-500,2320,2});
        Expect(Robot.bInvestigating,TEXT("real noise across door starts investigation"));
    }
    if (Step==1020)
    {
        Expect(Access.Broken() && Access.Blows()==3 && Robot.Position.Y>2010,TEXT("real investigation breaks unbraced door in three blows"));
        bPeaceful=true;
        Place({-1320,3458,98},180);
    }
    if (Step==1026) Shot(TEXT("Service"));
    if (Step>=1030 && Step<=1130) Pawn->AddMovementInput({-1,0,0},1);
    if (Step==1135)
    {
        const auto P=Pawn->GetActorLocation();
        UE_LOG(LogTemp,Display,TEXT("Wing crossing %s"),*P.ToString());
        Expect(P.X<-1750 && P.Z>50 && P.Z<135,TEXT("walk through west entrance on foot"));
        Shot(TEXT("Wing"));
    }
    if (Step==1145) Pressed.Add(EKeys::F1);
    if (Step==1148) Pressed.Add(EKeys::D);
    if (Step==1155)
    {
        Expect(!Access.Broken() && !Access.Barred() && Access.Blows()==0 && Access.Blocks() && !bOpen,TEXT("F1 restores door and clears damage"));
    }
    // Same guard and position on the far side of the door. The sound of
    // hurried crawling alone must be enough to change its state.
    if (Step==1160) Pressed.Add(EKeys::C);
    if (Step>=1160 && Step<1185) Held.Add(EKeys::C);
    if (Step>=1185 && Step<1210) Pawn->AddMovementInput(FVector(1,0,0),1.);
    if (Step==1191)
    {
        Robot.BeginDoorDrill();
        Robot.EndDoorDrill();
        // Patrol may have used the door while we were setting up the crawl.
        Access.Reset();
        bPeaceful=false;
    }
    if (Step==1196)
        Expect(Access.Blocks() && Robot.SightFraction(Eye)<1. && CurrentGait()==Factory::EGait::Crawl && !Robot.bVisible && !Robot.bHeard &&
            !Robot.Last.IsSet() && Pawn->GetVelocity().Size2D()>75,TEXT("normal crawl goes unheard behind closed steel"));
    if (Step>=1196 && Step<=1208) Held.Add(EKeys::LeftShift);
    if (Step==1207)
    {
        UE_LOG(LogTemp,Display,TEXT("Crawl test guard %s, player %s, speed %.1f, noise %.0f, sight %d, heard %d, memory %d"),
            *Robot.Position.ToString(),*Eye.ToString(),Pawn->GetVelocity().Size2D(),double(NoiseRadius),int(Robot.bVisible),int(Robot.bHeard),int(Robot.Last.IsSet()));
        Expect(Access.Blocks() && Robot.SightFraction(Eye)<1. && CurrentGait()==Factory::EGait::Crawl && !Robot.bVisible && Robot.bHeard && Robot.Last.IsSet() &&
            Pawn->GetVelocity().Size2D()>130,TEXT("guard hears the faster crawl without line of sight"));
        FinishTest();
    }
}
#endif
