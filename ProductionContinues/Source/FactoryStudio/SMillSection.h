#pragma once
#include "MillSession.h"
#include "Widgets/SLeafWidget.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"

// A true X/Z slice across the centre of the selection. Never changes the plan.
class SMillSection final : public SLeafWidget
{
    TSharedPtr<FMillSession> Data;
public:
    SLATE_BEGIN_ARGS(SMillSection) {}
        SLATE_ARGUMENT(TSharedPtr<FMillSession>,Session)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Data=Args._Session;
        SetToolTipText(FText::FromString(TEXT("Vertical slice through the selection. Choose a room to move the cut.")));
    }
    FVector2D ComputeDesiredSize(float) const override {return {140,94};}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Base,const FWidgetStyle&,bool) const override
    {
        using V=FVector2f;
        const V Size(G.GetLocalSize());
        const FLinearColor Line(FColor(145,201,204)),Active(FColor(255,192,109));
        auto Box=[&](V A,V B,FLinearColor C,int32 Layer=0)
        {
            FSlateDrawElement::MakeBox(Out,Base+Layer,G.ToPaintGeometry(B-A,FSlateLayoutTransform(A)),
                FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),ESlateDrawEffect::None,C);
        };
        Box({0,0},Size,FLinearColor(FColor(14,24,31)));
        const auto& P=Data->Plan;
        const auto* At=Data->Current();
        if(!At)At=P.Items.FindByPredicate([](const auto& I){return I.IsRoom();});
        if(!At)return Base;
        int32 Y=At->Y+At->D/2, L=At->X,R=At->Right()+1,Lo=P.Floors[0],Hi=P.Floors.Last()+240;
        auto Visible=[&](const FMillItem& I){return I.Y<=Y&&Y<I.Bottom();};
        for(auto& I:P.Items)if(Visible(I)&&I.IsRoom())
        {
            L=FMath::Min(L,I.X);R=FMath::Max(R,I.Right());Hi=FMath::Max(Hi,I.Top());
        }
        auto X=[&](int32 A){return 6+(Size.X-38)*(A-L)/(R-L);};
        auto Z=[&](int32 A){return Size.Y-6-(Size.Y-12)*(A-Lo)/(Hi-Lo);};
        Box({5,Z(FMath::Min(Hi,Data->Z+Data->Rise()))},{Size.X-29,Z(Data->Z)},Line.CopyWithNewOpacity(.17f),1);
        for(auto& I:P.Items)if(Visible(I)&&(I.IsRoom()||I.bMounted||I.Kind==TEXT("Deck")))
        {
            const float X1=FMath::Clamp(X(I.X),3.f,Size.X-28),X2=FMath::Clamp(X(I.Right()),3.f,Size.X-28);
            const float A=Z(I.BaseZ()),B=Z(I.Top());
            auto C=I.Id==Data->Selected?Active:Line;
            if(I.bMounted)
            {
                Box({X1,B},{X2,A},C.CopyWithNewOpacity(.33f),3);
                Box({X1,B},{X2,B+1},C,3);
            }
            Box({X1,A-1},{X2,A+1},C,2);
            if(!I.IsRoom())continue;
            Box({X1,B},{X1+1,A},C,2);Box({X2-1,B},{X2,A},C,2);Box({X1,B},{X2,B+1},C,2);
        }
        float Prev=Size.Y+20;
        for(int32 I=0;I<P.Floors.Num();++I)
        {
            const int32 F=P.Floors[I],N=I-P.Floors.IndexOfByKey(0);
            if(Prev-Z(F)<12)continue;
            Prev=Z(F);
            FString T=N==0?TEXT("G"):FString::Printf(TEXT("%s%d"),N<0?TEXT("B"):TEXT("L"),FMath::Abs(N));
            FSlateDrawElement::MakeText(Out,Base+3,G.ToPaintGeometry(V(24,12),FSlateLayoutTransform(V(Size.X-24,Z(F)-7))),
                T,FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),8),ESlateDrawEffect::None,F==Data->Z?Active:Line);
        }
        return Base+3;
    }
};
