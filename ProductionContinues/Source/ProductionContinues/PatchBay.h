#pragma once

#include "LabSurface.h"

// One passive, isolated patch panel per machine. The host supplies the signal interlock.
class FPatchBay
{
  public:
    void Setup(FFactoryGame& G, FLabSurface& Panel, FVector Center, FRotator Facing);
    void Reset();
    void Update(const FLabInput& Input, bool ClosePressed=false);
    void Draw(FLabCanvas& C) const;
    const TCHAR* Help(const FLabInput& Input) const;
    bool Open() const { return Unlatched && Travel >= 1.; }
    bool Closed() const { return !Unlatched && Travel <= 0.; }
    bool Opening() const { return Unlatched && !Open(); }
    bool Closing() const { return !Unlatched && !Closed(); }
    bool Solved() const { return Connected() == Count; }
    bool Failed() const { return FaultTime > 0; }
    bool Holding() const { return Held != INDEX_NONE; }
    int Connected() const;
    FVector2D Socket(bool Right, int Index) const;
    double SocketDepth() const { return 6.5; }
    FVector2D ClosePoint() const { return {512,720}; }
    double CloseDepth() const { return 4.5; }
    int Destination(int Left) const;
    int Link(int Left) const;
#if !UE_BUILD_SHIPPING
    void PrepareTest();
#endif

  private:
    static constexpr int Count = 3;
    // IDs 0..2 are the plug holders, 3..5 the active receptacles.
    int Links[Count] = {INDEX_NONE, INDEX_NONE, INDEX_NONE};
    int Held = INDEX_NONE;
    int Hot = INDEX_NONE;
    int FaultLeft = INDEX_NONE;
    int FaultRight = INDEX_NONE;
    int Inserting = INDEX_NONE;
    double InsertionTime = 0;
    double FaultTime = 0;
    bool Unlatched = false;
    double Travel = 0;
    FVector2D Cursor = FVector2D::ZeroVector;

    FTransform Frame = FTransform::Identity;
    FLabParts Shell, Doors[2], Latch, Pull, Plugs[Count], Cables[Count], Lamps;
    AStaticMeshActor* Shields[2]={};
    bool Installed = false;
    int PilotState = INDEX_NONE;
    FVector LastTip[Count]{};
    void PoseDoors();
    void PoseLeads();
    void SettleLeads();
    bool OnPull(const FLabInput& Input) const;
    int Occupant(int Id) const;
    int Hit(FVector2D Point) const;
};
