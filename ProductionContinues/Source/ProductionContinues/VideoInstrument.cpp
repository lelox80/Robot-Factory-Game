#include "VideoInstrument.h"
#include "CRTMonitor.h"
#include "FactoryGame.h"

namespace VideoParts
{
const FLinearColor Seal(.012f,.018f,.016f),Ink(.019f,.035f,.032f), Cream(.78f,.69f,.5f);
const FLinearColor Allied(.082f,.112f,.086f), Nickel(.45f,.46f,.40f), Signal(.65f,.235f,.055f);
constexpr double KeyY[]={-23.,-9.4}, PowerY=24., KeyZ=-23.75;
const FVector Meter(-6.,6.,-26.8);
FVector Pin(double X,double Y,double Out=0) { return {-Out,(X-512)/16.,(400-Y)/16.}; }
void PrintAt(FLabCanvas& C,const FString& Title,double X,double Y,double Size,FLinearColor Color)
{
    C.Text(Title,X-(Title.Len()*6-1)*Size*.5,Y,Size,Color);
}
}

FVector2D FVideoInstrument::Target(EControl Key) const
{
    if (!Remote)
    {
        using namespace VideoParts;
        const double Y=Key==EControl::Lever?PowerY:KeyY[int(Key==EControl::Next)];
        return {512.+16.*Y,400.-16.*KeyZ};
    }
    if (Key==EControl::Lever) return {811,594};
    return {Key==EControl::Bench?175.:442.,662};
}

double FVideoInstrument::Depth(EControl Key) const
{
    if (Remote) return Key==EControl::Lever?6.6:3.2;
    return Key==EControl::Lever?11.8:12.45;
}

FVideoInstrument::EControl FVideoInstrument::Hit(const FLabInput& Input) const
{
    if (!Input.Hover) return EControl::None;
    for (EControl Key : {EControl::Lever,Remote?EControl::Bench:EControl::Previous,Remote?EControl::Dock:EControl::Next})
    {
        const FVector2D Delta=(Input.AtDepth(Depth(Key))-Target(Key)).GetAbs();
        if (!Remote)
        {
            if (Delta.X<=98 && Delta.Y<=(Key==EControl::Lever?83:69)) return Key;
            continue;
        }
        if (Key==EControl::Lever)
        {
            if (Delta.X<=103 && Delta.Y<=115) return Key;
        }
        else if (Delta.X<=100 && Delta.Y<=65) return Key;
    }
    return EControl::None;
}

void FVideoInstrument::Setup(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing,bool IsRemote)
{
    using namespace VideoParts;
    G=&Game;
    Frame=FTransform(Facing,Center);
    Remote=IsRemote;
    if (!Remote)
    {
        CameraDeck(Game,Plate,Center,Facing);
        Pose(0,false,false,false,0);
        return;
    }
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
    if (Remote)
    {
        Move(Needle,Pin(815,307),{0,0,-52+104*Value});
        Move(Lever,Pin(811,594),{32.-64.*Swing,0,0});
        Move(Keys[0],Pin(175,662,-1.7*(1.-Select)),{});
        Move(Keys[1],Pin(442,662,-1.7*Select),{});
    }
    else
    {
        DockPicture=Second;
        Move(Needle,Meter,{0,0,-54.+108.*Value});
        Move(Lever,{-6.,PowerY,KeyZ},{29.-58.*Swing,0,0});
        for (int I=0;I<2;++I)
        {
            KeyTime[I]=FMath::Max(0.,KeyTime[I]-Dt);
            const double Travel=1.65*Factory::Smooth(KeyTime[I],0.,.135);
            Move(Keys[I],{-10.25+Travel,KeyY[I],KeyZ-.68*Travel},{-22,0,0});
        }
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
    if (!Remote) { CameraPrint(C,Picture); return; }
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
    PrintAt(C,Remote?TEXT("UPLINK"):TEXT("EXPOSURE"),815,51,5.1,Cream);
    PrintAt(C,TEXT("0"),692,267,3.4,Ink);
    PrintAt(C,TEXT("100"),923,267,3.1,Ink);
    PrintAt(C,Remote?TEXT("POWER"):TEXT("LIVE"),867,427,5.5,Cream);
    PrintAt(C,Remote?TEXT("CONTROL"):TEXT("POWER"),812,753,4.7,Cream);
    PrintAt(C,Remote?TEXT("TELEOPERATION"):TEXT("VIDEO   /   CCTV"),324,20,3.6,Cream);
    PrintAt(C,Remote?TEXT("TYPE A"):TEXT("01  BENCH"),175,551,4.4,Cream);
    PrintAt(C,Remote?TEXT("R04"):TEXT("02  DOCK"),442,551,4.4,Cream);
}

void FVideoInstrument::PressChannel(EControl Key)
{
    KeyTime[int(Key==EControl::Next)]=.22;
}

void FVideoInstrument::ReleaseKeys()
{
    KeyTime[0]=KeyTime[1]=0;
}

#if !UE_BUILD_SHIPPING
double FVideoInstrument::KeyDepth(int Index) const
{
    return -Frame.InverseTransformPosition(Keys[Index].Location()).X;
}
#endif

void FVideoInstrument::CameraDeck(FFactoryGame& Game,FLabSurface& Plate,FVector Center,FRotator Facing)
{
    using namespace VideoParts;
    CRTMonitor::Install(Game,Plate,Center,Facing);
    FLabParts Body;
    Body.Init(Game,Center,Facing);
    // Narrow instrument cabinet beneath the stack. Its lip carries the projecting keybed.
    Body.Box({24,0,-86},{43,63,109},Allied);
    Body.Box({24,0,-140},{45,65,10},Seal);
    Body.Box({17,0,-32.1},{57,74,4.9},Seal);
    Body.Box({17,0,-31.6},{58,75,1.3},Nickel);
    for (double S:{-1.,1.})
    {
        Body.Box({1.9,S*15.3,-82},{2.5,29.3,91.},Nickel);
        Body.Box({.6,S*15.3,-82},{.7,27.,89.},Allied);
        Body.Box({-.4,S*5.,-58},{2.8,3.,16},Seal);
        for (int I=0;I<6;++I) Body.Box({.1,S*15.3,-99.-I*3.2},{.8,21.,1.4},Seal);
    }
    Body.Box({-8.4,-16.2,-27.9},{6.4,29.,2.1},Nickel);
    Body.Box({-9.7,-16.2,-28.6},{6.1,29.7,.98},Seal);
    for (int I=0;I<2;++I)
    {
        const double Y=KeyY[I], Direction=I?1.:-1.;
        Body.Box({-7.5,Y,KeyZ},{3.6,13.3,8.2},Seal,{-22,0,0});
        Body.Box({-7.7,Y+Direction*6.79,KeyZ},{5.6,1.2,8.27},Nickel,{-22,0,0});
        FLabParts& Cap=Keys[I];
        Cap.Init(Game,Center,Facing);
        const FLinearColor Top=I?Signal:Cream;
        Cap.Box({1.18,0,0},{3.7,11.67,6.52},Allied);
        Cap.Box({.03,0,0},{3.2,11.36,6.4},Top);
        Cap.Box({-1.89,0,0},{.83,10.43,5.63},Top);
        Cap.Box({-2.37,0,0},{.21,6.,.76},Ink);
        for (double S:{-1.,1.})
        {
            Cap.Box({-2.38,Direction*1.72,S*.91},{.23,3.3,.77},Ink,{0,0,Direction*S*38.});
            for (int J=0;J<3;++J)
                Cap.Box({-2.31,S*(3.92+.44*J),0},{.23,.19,3.4},Nickel);
        }
    }
    for (double S:{-1.,1.})
    {
        Body.Box({-6.46,6.+S*6.97,-23.53},{1.21,.57,8.66},Seal);
        Body.Box({-6.46,6.,-23.53+4.08*S},{1.21,14.4,.51},Seal);
        Body.Box({-8.1,PowerY+6.03*S,KeyZ},{4.32,.82,10.32},Nickel);
        Body.Box({-6.3,PowerY,KeyZ+4.86*S},{.7,12.,.61},Allied);
    }
    Body.Disc(Meter-FVector(.82,0,0),.78,1.7,Seal);
    Body.Disc(Meter-FVector(1.69,0,0),.43,.31,Nickel);
    Needle.Init(Game,Center,Facing);
    Needle.Box({-.72,0,2.77},{.19,.25,5.76},Signal);
    Body.Box({-6.55,PowerY,KeyZ},{1.43,5.47,8.74},Seal);
    Body.Disc({-7.6,PowerY,KeyZ},2.07,1.53,Nickel);
    Body.Disc({-8.1,PowerY,KeyZ},1.63,.93,Seal);
    Lever.Init(Game,Center,Facing);
    Lever.Rod({-1.2,0,0},{-6.4,0,0},.69,Nickel);
    Lever.Rod({-6.3,-4.19,0},{-6.3,4.19,0},1.33,Cream);
    for (double S:{-1.,1.}) Lever.Rod({-6.3,S*3.46,0},{-6.3,S*3.91,0},1.4,Seal);
    Body.Box({-6.51,15.48,KeyZ},{1.1,3.39,5.8},Seal);
    Pilot=Lab::Box(Game,Frame.TransformPosition({-7.27,15.48,KeyZ}),{.72,2.12,4.18},Facing,TEXT("/Game/Factory/M_Stop"));
}

void FVideoInstrument::CameraPrint(FLabCanvas& C,UTexture* Picture) const
{
    using namespace VideoParts;
    CRTMonitor::Picture(C,Picture);
    if (Picture)
    {
        C.Rect(196,66,265,44,{0,.013f,.02f,.76f});
        C.Text(DockPicture?TEXT("02  DOCK"):TEXT("01  BENCH"),211,88,4.3,{.82f,.91f,.72f});
    }
    CRTMonitor::Glaze(C);
    CRTMonitor::Legend(C,TEXT("PREV"),KeyY[0],-18.,4.1);
    CRTMonitor::Legend(C,TEXT("NEXT"),KeyY[1],-18.,4.1);
    CRTMonitor::Legend(C,TEXT("EXPOSURE"),6.,-18.,3.82);
    CRTMonitor::Legend(C,TEXT("POWER"),PowerY,-18.,4.);
    C.Rect(496,653,224,132,Cream);
    for (int I=0;I<=16;++I)
    {
        const double A=FMath::DegreesToRadians(-54.+6.75*I);
        const FVector2D P(FMath::Sin(A),-FMath::Cos(A)), Base(608,772.8);
        const auto A0=Base+P*(I%4?87.:78.), A1=Base+P*100.;
        C.Line(A0.X,A0.Y,A1.X,A1.Y,I%4?2.9:5.,I>=13?Signal:Ink);
    }
    PrintAt(C,TEXT("0"),533,750,3.,Ink);
    PrintAt(C,TEXT("100"),673,750,2.67,Ink);
}
