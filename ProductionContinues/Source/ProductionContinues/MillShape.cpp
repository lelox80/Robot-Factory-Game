#include "MillShape.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Algo/Reverse.h"

namespace MillShape
{
using P=FIntPoint;
static int64 Cross(P A,P B,P C)
{
    return int64(B.X-A.X)*(C.Y-A.Y)-int64(B.Y-A.Y)*(C.X-A.X);
}
static bool On(P A,P B,P Q)
{
    return Cross(A,B,Q)==0&&Q.X>=FMath::Min(A.X,B.X)&&Q.X<=FMath::Max(A.X,B.X)
        &&Q.Y>=FMath::Min(A.Y,B.Y)&&Q.Y<=FMath::Max(A.Y,B.Y);
}
static bool Crosses(P A,P B,P C,P D)
{
    return (Cross(A,B,C)>0)!=(Cross(A,B,D)>0)&&(Cross(C,D,A)>0)!=(Cross(C,D,B)>0)
        &&Cross(A,B,C)&&Cross(A,B,D)&&Cross(C,D,A)&&Cross(C,D,B);
}
double Area(const FMillItem& I)
{
    int64 Sum=0;
    for(int N=0;N<I.Sides();++N)Sum+=Cross({0,0},I.Corner(N),I.Corner(N+1));
    return Sum*.5;
}
bool Contains(const FMillItem& I,double X,double Y)
{
    if(X<I.X||Y<I.Y||X>I.Right()||Y>I.Bottom())return false;
    if(!I.Polygon())return true;
    bool In=false;
    for(int N=0;N<I.Sides();++N)
    {
        const auto A=I.Corner(N),B=I.Corner(N+1);
        if(FMath::Abs((X-A.X)*(B.Y-A.Y)-(Y-A.Y)*(B.X-A.X))<.0001&&
            (X-A.X)*(X-B.X)<=0&&(Y-A.Y)*(Y-B.Y)<=0)return true;
        if((A.Y>Y)!=(B.Y>Y)&&X<(B.X-A.X)*(Y-A.Y)/(B.Y-A.Y)+A.X)In=!In;
    }
    return In;
}
bool Encloses(const FMillItem& R,const FMillItem& I)
{
    if(I.X<R.X||I.Y<R.Y||I.Right()>R.Right()||I.Bottom()>R.Bottom())return false;
    if(!R.Polygon())return true;
    for(int N=0;N<I.Sides();++N)
    {
        const auto A=I.Corner(N),B=I.Corner(N+1);
        if(!Contains(R,A.X,A.Y)||!Contains(R,(A.X+B.X)*.5,(A.Y+B.Y)*.5))return false;
        for(int M=0;M<R.Sides();++M)
            if(Crosses(A,B,R.Corner(M),R.Corner(M+1)))return false;
    }
    return true;
}
TArray<FIntVector> Triangles(const FMillItem& R)
{
    TArray<FIntVector> Out;
    TArray<int> Indices;
    for(int N=0;N<R.Sides();++N)Indices.Add(N);
    while(Indices.Num()>2)
    {
        const int Count=Indices.Num();
        for(int N=0;N<Count;++N)
        {
            const int A=Indices[(N+Count-1)%Count],B=Indices[N],C=Indices[(N+1)%Count];
            const auto L=R.Corner(A),M=R.Corner(B),H=R.Corner(C);
            if(Cross(L,M,H)<=0)continue;
            bool Clear=true;
            for(int K:Indices)if(K!=A&&K!=B&&K!=C)
            {
                const auto Q=R.Corner(K);
                if(Cross(L,M,Q)>=0&&Cross(M,H,Q)>=0&&Cross(H,L,Q)>=0){Clear=false;break;}
            }
            if(!Clear)continue;
            Out.Emplace(A,B,C);Indices.RemoveAt(N);break;
        }
        if(Indices.Num()==Count)return {};
    }
    return Out;
}
bool Intersects(const FMillItem& A,const FMillItem& B)
{
    if(A.Right()<=B.X||B.Right()<=A.X||A.Bottom()<=B.Y||B.Bottom()<=A.Y)return false;
    if(!A.Polygon()&&!B.Polygon())return true;
    const auto TA=Triangles(A),TB=Triangles(B);
    // Convex pairs sharing only a wall have a separating edge with zero gap.
    auto Separated=[](const P* U,const P* V)
    {
        for(int K=0;K<3;++K)
        {
            auto L=U[K],R=U[(K+1)%3];
            if(Cross(L,R,V[0])<=0&&Cross(L,R,V[1])<=0&&Cross(L,R,V[2])<=0)return true;
        }
        return false;
    };
    for(auto T:TA)for(auto S:TB)
    {
        const P U[]={A.Corner(T.X),A.Corner(T.Y),A.Corner(T.Z)},V[]={B.Corner(S.X),B.Corner(S.Y),B.Corner(S.Z)};
        if(!Separated(U,V)&&!Separated(V,U))return true;
    }
    return false;
}
bool Valid(const FMillItem& I)
{
    if(!I.Polygon()||I.Sides()<3||I.Sides()>128)return false;
    FIntRect Bounds(50000,50000,0,0);
    for(auto Q:I.Outline)
    {
        if(Q.X<0||Q.Y<0||Q.X>I.W||Q.Y>I.D)return false;
        Bounds.Min=Bounds.Min.ComponentMin(Q);Bounds.Max=Bounds.Max.ComponentMax(Q);
    }
    if(Bounds.Min!=P(0,0)||Bounds.Max!=P(I.W,I.D)||Area(I)<20000)return false;
    const int Count=I.Sides();
    for(int N=0;N<Count;++N)
    {
        const auto A=I.Corner(N),B=I.Corner(N+1);
        if(FMath::Abs(B.X-A.X)+FMath::Abs(B.Y-A.Y)<25||!Cross(A,B,I.Corner(N+2)))return false;
        for(int K=N+2;K<Count;++K)
        {
            if(N==0&&K==Count-1)continue;
            auto C=I.Corner(K),D=I.Corner(K+1);
            if(Crosses(A,B,C,D)||On(A,B,C)||On(A,B,D)||On(C,D,A)||On(C,D,B))return false;
        }
    }
    return Triangles(I).Num()==Count-2;
}
bool Set(FMillItem& I,TArray<P> World,FString& Reason)
{
    if(World.Num()>1&&World.Last()==World[0])World.Pop();
    for(int N=World.Num()-1;N>=0&&World.Num()>2;--N)
    {
        const int K=World.Num();
        if(On(World[(N+K-1)%K],World[(N+1)%K],World[N]))World.RemoveAt(N);
    }
    P Low(500000,500000),High(-500000,-500000);
    for(auto Q:World){Low=Low.ComponentMin(Q);High=High.ComponentMax(Q);}
    I.X=Low.X;I.Y=Low.Y;I.W=High.X-Low.X;I.D=High.Y-Low.Y;
    I.Kind=TEXT("Room");
    for(auto& Q:World)Q-=Low;
    I.Outline=MoveTemp(World);
    if(Area(I)<0)Algo::Reverse(I.Outline);
    if(!Valid(I))
    {
        Reason=TEXT("Use 3–128 distinct corners. Do not cross edges or double back.");return false;
    }
    return true;
}
FVector2D Label(const FMillItem& R)
{
    const FVector2D Center(R.X+R.W*.5,R.Y+R.D*.5);
    if(!R.Polygon()||Contains(R,Center.X,Center.Y))return Center;
    FVector2D Best=Center;int64 Weight=0;
    for(const auto T:Triangles(R))
    {
        const auto A=R.Corner(T.X),B=R.Corner(T.Y),C=R.Corner(T.Z);
        if(Cross(A,B,C)>Weight){Weight=Cross(A,B,C);Best=FVector2D(A+B+C)/3.;}
    }
    return Best;
}
bool Rectangles(const FMillItem& I,TArray<FIntRect>& Parts)
{
    if(!I.Polygon()){Parts.Emplace(I.X,I.Y,I.Right(),I.Bottom());return true;}
    TArray<int> Rows;
    for(int N=0;N<I.Sides();++N)
    {
        auto A=I.Corner(N),B=I.Corner(N+1);
        if(A.X!=B.X&&A.Y!=B.Y)return false;
        Rows.AddUnique(A.Y);
    }
    Rows.Sort();
    for(int K=1;K<Rows.Num();++K)
    {
        TArray<int> Xs;
        I.Walls([&](bool V,int X,int Lo,int Hi,int){if(V&&Lo<=Rows[K-1]&&Hi>=Rows[K])Xs.Add(X);});
        Xs.Sort();
        for(int M=1;M<Xs.Num();M+=2)Parts.Emplace(Xs[M-1],Rows[K-1],Xs[M],Rows[K]);
    }
    return true;
}
}

// For diagonal outlines, clip the triangulation to the same panels used by
// rectangular rooms. Removing slabs for stairs, decks and ducts remains exact.
void AMillBuilding::PolygonSlab(const FMillItem& I,int32 Z,const TArray<FIntRect>& Parts,UStaticMesh* Tile)
{
    using V=FVector2D;
    TArray<FVector> Vertices,Normals;
    TArray<int32> Indices;
    TArray<V> UV;
    auto Clip=[](TArray<V>& Poly,int Axis,double Limit,bool Above)
    {
        if(Poly.IsEmpty())return;
        TArray<V> Next;
        V Last=Poly.Last();
        for(const auto& P:Poly)
        {
            const bool In=Above?P[Axis]>=Limit:P[Axis]<=Limit;
            const bool Was=Above?Last[Axis]>=Limit:Last[Axis]<=Limit;
            if(In!=Was)Next.Add(Last+(P-Last)*((Limit-Last[Axis])/(P[Axis]-Last[Axis])));
            if(In)Next.Add(P);
            Last=P;
        }
        Poly=MoveTemp(Next);
    };
    for(auto T:MillShape::Triangles(I))
    {
        const TArray<V> Triangle={V(I.Corner(T.X)),V(I.Corner(T.Y)),V(I.Corner(T.Z))};
        FBox2D Bounds(ForceInit);
        for(auto Pt:Triangle)Bounds+=Pt;
        for(auto R:Parts)
        {
            const int32 Right=FMath::Min(R.Max.X,int32(Bounds.Max.X)),Bottom=FMath::Min(R.Max.Y,int32(Bounds.Max.Y));
            for(int32 X=FMath::Max(R.Min.X,int32(Bounds.Min.X));X<Right;X+=200)
            for(int32 Y=FMath::Max(R.Min.Y,int32(Bounds.Min.Y));Y<Bottom;Y+=200)
            {
                auto Poly=Triangle;
                Clip(Poly,0,X,true); Clip(Poly,0,FMath::Min(X+200,Right),false);
                Clip(Poly,1,Y,true); Clip(Poly,1,FMath::Min(Y+200,Bottom),false);
                if(Poly.Num()<3)continue;
                for(int Face:{1,-1})
                {
                    const int Base=Vertices.Num();
                    for(auto Pt:Poly)
                    {
                        Vertices.Emplace(Pt.X,Pt.Y,Face==1?Z:Z-20);
                        Normals.Emplace(0,0,Face);
                        UV.Emplace((6.015+.97*(Pt.X-X)/200.)/8.,(3.015+.97*(Pt.Y-Y)/200.)/8.);
                    }
                    for(int N=2;N<Poly.Num();++N)
                    {
                        if(FMath::Abs(V::CrossProduct(Poly[N]-Poly[0],Poly[N-1]-Poly[0]))<.001)continue;
                        Indices.Add(Base);
                        Indices.Add(Base+(Face==1?N:N-1));Indices.Add(Base+(Face==1?N-1:N));
                    }
                }
            }
        }
    }
    if(Indices.IsEmpty())return;
    auto* Floor=Component<UProceduralMeshComponent>();
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->bUseComplexAsSimpleCollision=true;
    Floor->CreateMeshSection(0,Vertices,Indices,Normals,UV,TArray<FColor>{},TArray<FProcMeshTangent>{},true);
    if(Tile)Floor->SetMaterial(0,Tile->GetMaterial(0));
    Floor->RegisterComponent();
}
