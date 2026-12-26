#pragma once

#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"

// Local camera preferences. Drawing and dragging objects always use the original pointer.
struct FMillControls
{
    bool bInvertOrbitX=false,bInvertOrbitY=false;
    bool bInvertPanX=false,bInvertPanY=false;
    bool bInvertZoom=false;
    float OrbitSpeed=1.f,PanSpeed=1.f,ZoomSpeed=1.f;
    static constexpr float MinSpeed=.25f,MaxSpeed=2.f;

    FVector2f OrbitDelta(FVector2f D) const
    {
        return FVector2f(bInvertOrbitX?-D.X:D.X,bInvertOrbitY?-D.Y:D.Y)*OrbitSpeed;
    }
    FVector2f PanDelta(FVector2f D) const
    {
        return FVector2f(bInvertPanX?-D.X:D.X,bInvertPanY?-D.Y:D.Y)*PanSpeed;
    }
    float ZoomDelta(float D) const {return (bInvertZoom?-D:D)*ZoomSpeed;}

    void Load(const FConfigFile& Ini)
    {
        *this=FMillControls{};
        Ini.GetBool(Section,TEXT("InvertOrbitX"),bInvertOrbitX);
        Ini.GetBool(Section,TEXT("InvertOrbitY"),bInvertOrbitY);
        Ini.GetBool(Section,TEXT("InvertPanX"),bInvertPanX);
        Ini.GetBool(Section,TEXT("InvertPanY"),bInvertPanY);
        Ini.GetBool(Section,TEXT("InvertZoom"),bInvertZoom);
        auto Speed=[&Ini](const TCHAR* Key)
        {
            float Value;
            return Ini.GetFloat(Section,Key,Value)&&FMath::IsFinite(Value)&&FMath::IsWithinInclusive(Value,MinSpeed,MaxSpeed)
                ?Value:1.f;
        };
        OrbitSpeed=Speed(TEXT("OrbitSpeed"));
        PanSpeed=Speed(TEXT("PanSpeed"));
        ZoomSpeed=Speed(TEXT("ZoomSpeed"));
    }
    void Save(FConfigFile& Ini) const
    {
        Ini.SetBool(Section,TEXT("InvertOrbitX"),bInvertOrbitX);
        Ini.SetBool(Section,TEXT("InvertOrbitY"),bInvertOrbitY);
        Ini.SetBool(Section,TEXT("InvertPanX"),bInvertPanX);
        Ini.SetBool(Section,TEXT("InvertPanY"),bInvertPanY);
        Ini.SetBool(Section,TEXT("InvertZoom"),bInvertZoom);
        Ini.SetFloat(Section,TEXT("OrbitSpeed"),OrbitSpeed);
        Ini.SetFloat(Section,TEXT("PanSpeed"),PanSpeed);
        Ini.SetFloat(Section,TEXT("ZoomSpeed"),ZoomSpeed);
    }
private:
    static constexpr const TCHAR* Section=TEXT("FactoryBuilder.Camera3D");
};
