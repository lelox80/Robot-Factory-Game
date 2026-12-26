#include "FactoryBuilder.h"
#include "MillPlan.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/StaticMesh.h"

AFactoryAssembly::AFactoryAssembly()
{
    auto* Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    SetRootComponent(Pivot);
    Pivot->SetMobility(EComponentMobility::Static);
}

void AFactoryAssembly::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Batches.Reset();
    Build();
    for (auto& Pair : Batches)
        Pair.Value->RegisterComponent();
    Batches.Reset();
}

UStaticMesh* AFactoryAssembly::Kit(const TCHAR* Name)
{
    // The Builder variants have the Weathered UV layout. Leave placed assemblies
    // and unmapped pieces (e.g. the person marker) on the original atlas.
    if (IsA<AMillBuilding>() && FCString::Strcmp(Name,TEXT("Person")) != 0)
    {
        const FString Variant = FString::Printf(TEXT("/Game/Kits/MillWear/MW_%s.MW_%s"),Name,Name);
        if (auto* Worn = LoadObject<UStaticMesh>(nullptr,*Variant,nullptr,LOAD_Quiet | LOAD_NoWarn))
            return Worn;
        if (FCString::Strcmp(Name,TEXT("UpperWall"))==0 || FCString::Strcmp(Name,TEXT("LowerWall"))==0)
            return Kit(TEXT("Wall"));
    }
    const FString Path = FString::Printf(TEXT("/Game/Kits/Architecture01/%s.%s"),Name,Name);
    return LoadObject<UStaticMesh>(nullptr,*Path);
}

void AFactoryAssembly::Block(FVector Center,FVector Dimensions,float Yaw)
{
    if (Dimensions.GetMin() <= 0.) return;
    auto* C = Component<UBoxComponent>();
    C->SetRelativeLocationAndRotation(Center, FRotator(0,Yaw,0));
    C->InitBoxExtent(Dimensions*.5);
    C->SetCollisionProfileName(TEXT("BlockAll"));
    C->SetCanEverAffectNavigation(true);
    C->SetVisibility(false);
    C->RegisterComponent();
}

void AFactoryAssembly::Part(const TCHAR* Name,FVector Center,FVector Dimensions,float Yaw,bool Solid)
{
    Mesh(Kit(Name),Center,Dimensions,Yaw,Solid);
}

void AFactoryAssembly::Mesh(UStaticMesh* Source,FVector Center,FVector Dimensions,float Yaw,bool Solid,float Pitch)
{
    if (!Source || Dimensions.GetMin()<=0.) return;
    auto*& Batch = Batches.FindOrAdd(Source);
    if (!Batch)
    {
        Batch = Component<UInstancedStaticMeshComponent>();
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetStaticMesh(Source);
    }
    const FBox Bounds = Source->GetBoundingBox();
    const FVector Scale = Dimensions / Bounds.GetSize().ComponentMax(FVector(.01));
    // Vary the fixed concrete cracks between square slabs without splitting batches.
    static const FName Concrete(TEXT("MW_Floor"));
    float VisualYaw = Yaw;
    if (Source->GetFName()==Concrete && Dimensions.X==Dimensions.Y && IsA<AMillBuilding>())
        VisualYaw += 90.f * (GetTypeHash(Center) & 3u);
    const FQuat Rotation = FRotator(Pitch,VisualYaw,0).Quaternion();
    Batch->AddInstance(FTransform(Rotation,Center - Rotation.RotateVector(Bounds.GetCenter()*Scale),Scale));
    if (Solid) Block(Center,Dimensions,Yaw);
}

void AFactoryRoom::Build()
{
    Size.X = FMath::Clamp(FMath::GridSnap(Size.X,50.),400.,6000.);
    Size.Y = FMath::Clamp(FMath::GridSnap(Size.Y,50.),400.,6000.);
    Size.Z = FMath::Clamp(FMath::GridSnap(Size.Z,10.),300.,2400.);
    auto Plane = [this](double Z){
        auto* Tile = Kit(TEXT("Floor"));
        for(double X=0; X<Size.X; X+=200)
            for(double Y=0; Y<Size.Y; Y+=200)
            {
                const double W=FMath::Min(200.,Size.X-X), D=FMath::Min(200.,Size.Y-Y);
                Mesh(Tile,{X+W/2,Y+D/2,Z},{W,D,20},0,false);
            }
        Block({Size.X/2,Size.Y/2,Z},{Size.X,Size.Y,20});
    };
    Plane(-10);
    if(bCeiling) Plane(Size.Z+10);
    Side(North,NorthOffset,true,Size.X-10);
    Side(South,SouthOffset,true,10);
    Side(East,EastOffset,false,Size.Y-10);
    Side(West,WestOffset,false,10);
    if(bLight)
    {
        auto* Light = Component<UPointLightComponent>();
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocation({Size.X/2,Size.Y/2,FMath::Min(Size.Z-40,550.)});
        Light->SetCastShadows(false);
        Light->bUseInverseSquaredFalloff=false;
        Light->SetLightFalloffExponent(2);
        Light->SetAttenuationRadius(FMath::Max(850.,Size.Size2D()));
        Light->SetIntensity(2.f);
        Light->SetLightColor(FLinearColor(1.f,.96f,.86f));
        Light->RegisterComponent();
    }
}

void AFactoryRoom::Side(EFactorySide Type,float& Offset,bool AlongY,double Fixed)
{
    if(Type==EFactorySide::Open) return;
    const double L=AlongY ? Size.Y : Size.X;
    const float Yaw=AlongY ? 90 : 0;
    auto At=[&](double A,double Z){return AlongY ? FVector(Fixed,A,Z) : FVector(A,Fixed,Z);};
    auto* Tile=Kit(TEXT("Wall"));
    auto Fill=[&](double Start,double End,double Bottom,double Top){
        if(End-Start<.01 || Top-Bottom<.01) return;
        Block(At((Start+End)/2,(Top+Bottom)/2),{End-Start,20,Top-Bottom},Yaw);
        const int32 Rows=FMath::Max(1,FMath::RoundToInt((Top-Bottom)/300));
        const double H=(Top-Bottom)/Rows;
        for(int32 I=0; I<Rows; ++I)
            for(double X=Start; X<End; X+=200)
            {
                double W=FMath::Min(200.,End-X);
                Mesh(Tile,At(X+W/2,Bottom+(I+.5)*H),{W,20,H},Yaw,false);
            }
    };
    // Each connected room owns only its inner half of a shared wall.
    const double Start=!AlongY && South!=EFactorySide::Open ? 20 : 0;
    const double End=L-(!AlongY && North!=EFactorySide::Open ? 20 : 0);
    if(Type==EFactorySide::Wall){Fill(Start,End,0,Size.Z);return;}
    const bool Gate=Type==EFactorySide::Gate;
    const bool Window=Type==EFactorySide::Window;
    const double W=Gate ? 320 : 160;
    const double H=Gate ? FMath::Min(350.,Size.Z-20.) : Window ? 220 : 240;
    const double C=FMath::Clamp(L/2+Offset,Start+W/2+20,End-W/2-20);
    Offset=C-L/2;
    const double A=C-W/2, B=C+W/2;
    Fill(Start,A-20,0,Size.Z);
    Fill(B+20,End,0,Size.Z);
    Fill(A-20,B+20,H+20,Size.Z);
    if(Window) Fill(A,B,0,100);
    for(double X : {A-10,B+10})
        Part(TEXT("Frame"),At(X,H/2),{20,20,H},Yaw);
    Part(TEXT("Beam"),At(C,H+10),{W+40,20,20},Yaw);
}

void AFactoryStair::Build()
{
    StepCount=FMath::Clamp(StepCount,1,80);
    Width=FMath::Clamp(Width,100.f,600.f);
    Rise=FMath::Clamp(Rise,10.f,22.f);
    Tread=FMath::Clamp(Tread,25.f,60.f);
    auto* Step=Kit(TEXT("Step"));
    for(int32 I=0; I<StepCount; ++I)
        Mesh(Step,{(I+.5)*Tread,0,(I+.5)*Rise},{Tread,Width,Rise},0,true);
    const double Run=StepCount*Tread, Height=StepCount*Rise;
    if(bLanding) Part(TEXT("Deck"),{Run+100,0,Height-10},{200,Width,20});
    if(!bRails) return;
    for(double Y : {-Width/2.+5,Width/2.-5})
    {
        const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Height,Run));
        for(double H : {0.,55.,105.})
            Mesh(Kit(TEXT("Beam")),{Run/2,Y,Height/2+H},{FMath::Sqrt(Run*Run+Height*Height),8,8},0,false,Angle);
        for(int32 I=0;I<=StepCount;I++)
        {
            if(I%3==0 || I==StepCount) Part(TEXT("Frame"),{I*Tread,Y,I*Rise+52.5},{8,8,105},0,false);
            if(I<StepCount) Block({(I+.5)*Tread,Y,(I+.5)*Rise+50},{Tread,10,120});
        }
        if(bLanding) Part(TEXT("Rail"),{Run+100,Y,Height+55},{200,10,110});
    }
}

AFactoryWalkway::AFactoryWalkway()
{
    Path=CreateDefaultSubobject<USplineComponent>(TEXT("Path"));
    Path->SetupAttachment(GetRootComponent());
    Path->SetMobility(EComponentMobility::Static);
    Path->SetSplinePoints({FVector::ZeroVector,FVector(600,0,0)},ESplineCoordinateSpace::Local);
    Path->SetSplinePointType(0,ESplinePointType::Linear);
    Path->SetSplinePointType(1,ESplinePointType::Linear);
    Path->bInputSplinePointsToConstructionScript=true;
}

void AFactoryWalkway::Build()
{
    Width=FMath::Clamp(Width,100.f,600.f);
    const double Half=Width*.5;
    TArray<FVector> P;
    for(int32 I=0;I<Path->GetNumberOfSplinePoints();I++)
    {
        FVector V=Path->GetLocationAtSplinePoint(I,ESplineCoordinateSpace::Local);
        V.Z=0;
        Path->SetLocationAtSplinePoint(I,V,ESplineCoordinateSpace::Local,false);
        Path->SetSplinePointType(I,ESplinePointType::Linear,false);
        if(P.IsEmpty() || FVector::DistSquared(P.Last(),V)>1.) P.Add(V);
    }
    Path->UpdateSpline();
    if(P.Num()<2) return;
    const bool Loop=Path->IsClosedLoop() && P.Num()>=3;
    if(Loop && !P.Last().Equals(P[0],1.)) P.Add(P[0]);
    const int32 N=P.Num()-1;
    auto Direction=[&](int32 I){const int32 K=(I+N)%N; return (P[K+1]-P[K]).GetSafeNormal();};
    auto Miter=[&](int32 I){
        if(!Loop && (I==0 || I==N)) return 0.;
        const FVector A=Direction(I-1), B=Direction(I);
        return FMath::Clamp((A^B).Z/FMath::Max(.01,1.+(A|B)),-1.,1.);
    };
    for(int32 I=0;I<N;I++)
    {
        const FVector Forward=Direction(I),Right=FVector::UpVector^Forward;
        const double Length=FVector::Dist(P[I],P[I+1]);
        const float Yaw=Forward.Rotation().Yaw;
        const double A=Miter(I),B=Miter(I+1);
        auto Row=[&](const TCHAR* Name,double Start,double End,double Y,double Z,double D,double H){
            if(End<=Start+1.) return;
            auto* Tile=Kit(Name);
            for(double X=Start;X<End;X+=200)
            {
                const double W=FMath::Min(200.,End-X);
                Mesh(Tile,P[I]+Forward*(X+W/2)+Right*Y+FVector(0,0,Z),{W,D,H},Yaw,false);
            }
            Block(P[I]+Forward*((Start+End)/2)+Right*Y+FVector(0,0,Z),{End-Start,D,H},Yaw);
        };
        // At square corners only the incoming deck owns the overlap.
        const double Start=FMath::Min(Length-.1,Half*FMath::Abs(A));
        // A shallow bend leaves a wedge between two rectangular pieces. A recessed
        // joint plate closes it without coplanar faces. Square corners need no plate.
        if (Start>1 && (FMath::Abs(A)<.9999 || (Direction(I-1)|Forward)<-.001))
            Row(TEXT("Deck"),-Start,Start,0,-10.2,Width,20);
        Row(TEXT("Deck"),Start,Length+Half*FMath::Abs(B),0,-10,Width,20);
        for(double Y : {5-Half,Half-5})
        {
            if(Y<0 ? bLeftRail : bRightRail)
                Row(TEXT("Rail"),Y*A,Length-Y*B,Y,55,10,110);
            if(SupportHeight>20)
                for(double D=0;D<Length;D+=400)
                    Part(TEXT("Column"),P[I]+Forward*D+Right*(Y*.84)+FVector(0,0,-10-SupportHeight/2),
                        {22,22,SupportHeight-20},Yaw);
        }
    }
}

static FString NewRequestId()
{
    return TEXT("P-")+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
}

#if WITH_EDITOR
void AFactoryPlaceholder::PostEditImport()
{
    Super::PostEditImport();
    AssetId.Empty();
}
void AFactoryPlaceholder::PostDuplicate(EDuplicateMode::Type Mode)
{
    Super::PostDuplicate(Mode);
    if(Mode==EDuplicateMode::Normal) AssetId=NewRequestId();
}
#endif

void AFactoryPlaceholder::Build()
{
    if(AssetId.IsEmpty()) AssetId=NewRequestId();
    Size=Size.ComponentMax(FVector(5)).ComponentMin(FVector(10000));
    const TCHAR* Name=TEXT("Panel");
    switch(Kind){
        case EFactoryProxyKind::Machine: Name=TEXT("Machine"); break;
        case EFactoryProxyKind::Crate: Name=TEXT("Crate"); break;
        case EFactoryProxyKind::Tank: Name=TEXT("Tank"); break;
        case EFactoryProxyKind::Person: Name=TEXT("Person"); break;
        default: break;
    }
    const FVector Extent=Replacement && !bFitToSize ? Replacement->GetBoundingBox().GetSize() : Size;
    Mesh(Replacement ? Replacement.Get() : Kit(Name),{0,0,Extent.Z*.5},Extent,0,bSolid);
#if WITH_EDITORONLY_DATA
    auto* Arrow=Component<UArrowComponent>();
    Arrow->SetIsVisualizationComponent(true);
    Arrow->SetRelativeLocation({Extent.X*.5+4,0,Extent.Z*.5});
    Arrow->SetHiddenInGame(true);
    Arrow->ArrowColor=FColor(255,176,35);
    Arrow->RegisterComponent();
#endif
}
