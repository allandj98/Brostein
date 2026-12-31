#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

// Independent of the ride model. No route, effort, or trainer state is persisted here.
namespace U3
{
struct Settings
{
    int32 Profile=2,Hour=5,Weather=0,TimeMode=2,Rate=0,Camera=0,Distance=100,Height=0,Fov=0;
    int32 Motion=1,SpeedFeel=0,Resolution=0,Fullscreen=0,Vsync=0,Cap=0,Screen=85;
    int32 Texture=2,Shadows=2,Plants=2,Range=2,Reflection=2,GI=2,AA=3,Blur=0,Air=2,Cars=2,Crowd=2;
    float Volume[9]={.85f,.84f,.6f,.75f,.62f,.7f,.72f,.8f,1.f};
    float Wet=0,Rain=0,Night=0,Shelter=0;
    bool Open=false;
    int32 Tab=0,Row=0,LocalMinutes=0;
    void Preset(int32 Index);
    void Apply(bool Display=false);
    void Input(TFunctionRef<bool(const FKey&)> Pressed);
    void Save();
    void Load();
    double Multiplier() const;
    FString RowName(int I) const;
    FString Value(int I) const;
    int Count() const;
};
Settings& Get();
}
