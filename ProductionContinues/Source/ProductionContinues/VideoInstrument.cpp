#include "VideoInstrument.h"
#include "FactoryGame.h"

namespace VideoParts
{
const FLinearColor Seal(.012f,.018f,.016f),Ink(.019f,.035f,.032f), Cream(.78f,.69f,.5f);
const FLinearColor Allied(.042f,.106f,.098f), Nickel(.45f,.46f,.40f), Signal(.82f,.16f,.027f);
FVector Pin(double X,double Y,double Out=0) { return {-Out,(X-512)/16.,(400-Y)/16.}; }
void PrintAt(FLabCanvas& C,const FString& Title,double X,double Y,double Size,FLinearColor Color)
{
    C.Text(Title,X-(Title.Len()*6-1)*Size*.5,Y,Size,Color);
}
}

FVector2D FVideoInstrument::Target(EControl Key) const
{
    if (Key==EControl::Lever) return {811,594};
    return {Key==EControl::Bench?175.:442.,662};
}

FVideoInstrument::EControl FVideoInstrument::Hit(const FLabInput& Input) const
{
    if (!Input.Hover) return EControl::None;
    for (EControl Key : {EControl::Lever,EControl::Bench,EControl::Dock})
    {
        const FVector2D Delta=(Input.AtDepth(Depth(Key))-Target(Key)).GetAbs();
        if (Key==EControl::Lever)
        {
            if (Delta.X<=103 && Delta.Y<=115) return Key;
        }
        else if (!Remote && Delta.X<=100 && Delta.Y<=65) return Key;
    }
    return EControl::None;
}

void FVideoInstrument::Setup(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing,bool IsRemote)
{
    using namespace VideoParts;
    G=&Game;
    Frame=FTransform(Facing,Center);
    Remote=IsRemote;
    Plate.Setup(Game,Center,Facing,1.,true);
    Plate.Phosphor(36,59,612,491);
    FLabParts Body;
    Body.Init(Game,Center,Facing);
    // Hood with a stepped seal. The meter and toggle sit proud of the enamel.
    for (double S:{-1.,1.})
    {
        Body.Box(Pin(324+S*300,275,1),{2.1,1.58,29.4},Seal);
        Body.Box(Pin(324,275+S*227,1),{2.1,38.5,1.5},Seal);
        Body.Box(Pin(324+S*296,275,2.1),{.39,.46,28.3},Allied);
        Body.Box(Pin(324,275+S*224,2.1),{.39,37.5,.46},Allied);
        Body.Box(Pin(815+S*166,221,.44),{1.1,.95,17.1},Seal);
        Body.Box(Pin(815,221+S*131,.44),{1.1,21.6,1.},Seal);
        Body.Box(Pin(811+S*130,594,2.2),{4.7,.93,13.8},Nickel);
        Body.Box(Pin(811,594+S*108,.54),{1.1,16.9,.75},Allied);
        for (double T:{-1.,1.})
        {
            Body.Box(Pin(324+S*276,275+T*205,1.3),{2.7,3.8,1.7},Seal,{0,0,S*T*45});
            Body.Disc(Pin(815+S*146,221+T*108,.28),.53,.5,Nickel);
        }
    }
    Body.Box(Pin(324,45,2.3),{4.75,39.,.8},Allied);
    Body.Disc(Pin(815,307,.66),1.25,1.4,Seal);
    Body.Disc(Pin(815,307,1.39),.72,.35,Nickel);
    Needle.Init(Game,Center,Facing);
    Needle.Box({-1.,0,4.4},{.25,.25,9.3},Signal);
    Body.Box(Pin(811,594,.3),{.9,6.3,12.4},Seal);
    Body.Disc(Pin(811,594,.9),2.65,1.63,Nickel);
    Body.Disc(Pin(811,594,1.8),2.1,.8,Seal);
    Lever.Init(Game,Center,Facing);
    Lever.Rod({-1.6,0,0},{-7.3,0,0},.8,Nickel);
    Lever.Rod({-7.,-4.8,0},{-7.,4.8,0},1.53,Remote?Signal:Cream);
    for (double S:{-1.,1.})
        Lever.Rod({-7.,S*3.86,0},{-7.,S*4.4,0},1.58,Seal);
    Body.Box(Pin(707,427,.4),{1,4.9,3.7},Seal);
    Pilot=Lab::Box(Game,Frame.TransformPosition(Pin(707,427,1.1)),{.7,3.9,2.6},Facing,TEXT("/Game/Factory/M_Stop"));
    if (!Remote)
    {
        for (int I=0;I<2;++I)
        {
            const double X=I?442.:175.;
            Body.Box(Pin(X,662,.4),{1.1,13.3,8.7},Seal);
            Keys[I].Init(Game,Center,Facing);
            Keys[I].Box({-1.65,0,0},{3.6,11.9,7.2},I?Signal:Cream);
            Keys[I].Box({-3.52,0,0},{.17,8.6,.65},Seal);
            for (int J=0;J<=I;++J)
                Keys[I].Box({-3.56,(J-I*.5)*1.5,1.8},{.26,.69,1.62},Seal);
        }
    }
    else
    {
        for (int I=0;I<15;++I)
        {
            Body.Box(Pin(58+I*18,649,.27),{.62,.65,9.6},Seal);
            Body.Box(Pin(63+I*18,649,.59),{.66,.35,9.6},Nickel);
        }
        Body.Disc(Pin(476,645,.87),6.,2.,Seal);
        Body.Disc(Pin(476,645,1.94),4.8,.51,Nickel);
        Body.Disc(Pin(476,645,2.71),3.7,1.4,Allied);
        Body.Rod(Pin(476,645,3.3),Pin(476,645,7),2.4,Seal);
        FVector Start=Pin(476,645,6.9);
        for (int J=1;J<=12;++J)
        {
            const double T=J/12.;
            const FVector End=Pin(476+153*T*T,645+470*T,7+2*FMath::Sin(T*UE_DOUBLE_PI));
            Body.Rod(Start,End,1.4,Seal);
            Start=End;
        }
        Body.Rod(Start,Start+FVector(35,0,-12),1.43,Seal);
    }
    Pose(0,false,false,false,0);
}

void FVideoInstrument::Pose(double Dt,bool Second,bool Power,bool Broken,double Level)
{
    using namespace VideoParts;
    if (!G) return;
    auto Move=[&](FLabParts& Parts,FVector At,FRotator Rot)
    {
        Parts.Move(Frame.TransformPosition(At),(Frame.GetRotation()*Rot.Quaternion()).Rotator());
    };
    const auto Approach=[&](double Start,double End,double Rate)
    {
        return Dt<=0?End:FMath::FInterpConstantTo(Start,End,Dt,Rate);
    };
    Value=Approach(Value,Level,4.6);
    Select=Approach(Select,Second?1.:0.,9.);
    Swing=Approach(Swing,Power?1.:0.,7.);
    Move(Needle,Pin(815,307),{0,0,-52+104*Value});
    Move(Lever,Pin(811,594),{32.-64.*Swing,0,0});
    if (!Remote)
    {
        Move(Keys[0],Pin(175,662,-1.7*(1.-Select)),{});
        Move(Keys[1],Pin(442,662,-1.7*Select),{});
    }
    const int State=Broken?0:Power || (Remote && Level>.01)?2:1;
    if (State!=Light)
    {
        Light=State;
        Pilot->GetStaticMeshComponent()->SetMaterial(0,G->Asset<UMaterialInterface>(
            State==2?TEXT("/Game/Factory/M_Status"):State==1?TEXT("/Game/Factory/M_Filament"):TEXT("/Game/Factory/M_Stop")));
    }
}

void FVideoInstrument::Print(FLabCanvas& C,UTexture* Picture) const
{
    using namespace VideoParts;
    C.Rect(0,0,1024,800,Remote?Allied:FLinearColor(.115f,.135f,.116f));
    C.Rect(36,59,576,432,Seal);
    if (Picture)
    {
        C.Image(Picture,36,59,576,432);
        for (int I=0;I<72;++I)
            C.Rect(36,59+I*6,576,1.4,{0,.016f,.007f,.32f});
    }
    C.Rect(650,90,330,262,Cream);
    for (int I=0;I<=20;++I)
    {
        const double A=FMath::DegreesToRadians(-52.+5.2*I);
        FVector2D P(FMath::Sin(A),-FMath::Cos(A));
        const FVector2D Base(815,307);
        auto A0=Base+P*(I%5?144.:134.), A1=Base+P*157.;
        C.Line(A0.X,A0.Y,A1.X,A1.Y,I%5?2.8:5.2,I>=17?Signal:Ink);
    }
    PrintAt(C,Remote?TEXT("R04 / LINK"):TEXT("EXPOSURE"),815,51,5.1,Cream);
    PrintAt(C,TEXT("0"),692,267,3.4,Ink);
    PrintAt(C,TEXT("100"),923,267,3.1,Ink);
    PrintAt(C,Remote?TEXT("POWER"):TEXT("LIVE"),867,427,5.5,Cream);
    PrintAt(C,Remote?TEXT("CONTROL"):TEXT("POWER"),812,753,4.7,Cream);
    PrintAt(C,Remote?TEXT("R04    FIELD UNIT"):TEXT("VIDEO   /   CCTV"),324,20,3.6,Cream);
    if (!Remote)
    {
        PrintAt(C,TEXT("01  BENCH"),175,553,4.4,Cream);
        PrintAt(C,TEXT("02  DOCK"),442,553,4.4,Cream);
    }
}
