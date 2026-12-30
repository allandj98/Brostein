#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
class USceneComponent;
class UPointLightComponent;

// Stations in riding order. Both intermediate U-turns are on the continuous
// outbound path. Only the summit switches to the return lane.
struct FDrivValley
{
    double Skanse=0., Camp=0., Foot=0., Top=0., Return=0., Climb=0.;
    static constexpr double Access=5590., SummitLength=422., Finish=Access+SummitLength;
    static constexpr double DescentScale=627.475/SummitLength;
    static bool ExtendToTower(USceneComponent* Land,TArray<FVector>& Path,TArray<FVector>& Up,TArray<FVector>& Down);
    static bool Panorama(USceneComponent* Root,const TArray<FVector>& Path,bool Relative,bool HasTower,bool Race);
    bool Network=false; int32 KongStart=-1,KongSize=0;
    bool North=false,Ring=false,Through=false,Westbound=false,Dawn=false,Enebakk=false;
    static double RaceStation(int32 K,double Length){
        const double Stops[]={5920.,21500.,38100.,55500.,61975.,Length-1035.};
        return Stops[FMath::Clamp(K,0,5)];
    }
    static const double* DawnPhotos(){
        static constexpr double Views[]={30.,710.,1660.,5460.,7420.,11830.,14360.,18198.,19960.,23060.,28830.,35465.};
        return Views;
    }
    struct Marker {double Station;const TCHAR* Caption;};
    Marker Target(double S) const
    {
        if(Enebakk){
            // After Klemetsrud the remaining distance counts down to the
            // actual finish. Earlier labels guide the rider between towns.
            static constexpr Marker Villages[]={
                {2248.,TEXT("BØLER")},{4940.,TEXT("HELLERUD")},{7014.,TEXT("HAUGERUD")},{10390.,TEXT("FURUSET")},
                {12708.,TEXT("LØRENSKOG")},{15560.,TEXT("TRIADEN")},{20578.,TEXT("RÆLINGEN")},
                {25500.,TEXT("MARIKOLLEN")},{37568.,TEXT("ENEBAKK")},{39142.,TEXT("FLATEBY")},
                {48450.,TEXT("KIRKEBYGDA")},{56856.,TEXT("YTRE ENEBAKK")},{62836.,TEXT("DURUD")},
                {64736.,TEXT("NORDRE FOLLO")},{69450.,TEXT("KROKHOL")},{72486.,TEXT("OSLO")}};
            for(const Marker& M:Villages)if(S<M.Station)return M;
            return {Skanse,TEXT("SKULLERUD")};
        }
        if(Dawn){
            static constexpr Marker Destinations[]={{752.,TEXT("KONGSHAVN")},{1936.,TEXT("SPORTSPLASSEN")},
                {3296.,TEXT("HOLTET")},
                {5648.,TEXT("SÆTER")},
                {7506.,TEXT("HAUKETO")},
                {10194.,TEXT("PRINSDAL")},
                {11886.,TEXT("KOLBOTN")},
                {14400.,TEXT("GJERSJØEN")},
                {15762.,TEXT("R. AMUNDSENS VEI")},
                {18208.,TEXT("SVARTSKOG")},
                {20000.,TEXT("BEKKENSTEN")},
                {23108.,TEXT("INGIERSTRAND BAD")},
                {24298.,TEXT("BESTEMORSTRANDA")},
                {26394.,TEXT("HVERVENBUKTA")},
                {28310.,TEXT("LJAN")},
                {28884.,TEXT("SOLVEIEN")},
                {32798.,TEXT("KONGSVEIEN")},
            };
            for(const Marker& M:Destinations)if(S<M.Station)return M;
            return {Skanse,TEXT("DILDONISSEN")};
        }
        if(Ring){
            static const Marker Destinations[]={{1678.,TEXT("SØRKEDALSVEIEN")},{3082.,TEXT("HUSEBYBAKKEN")},
                {5020.,TEXT("RING 3")},{6478.,TEXT("SMESTADTUNNELEN")},{6972.,TEXT("TUNNELUTGANG")},
                {9974.,TEXT("ULLEVAAL STADION")},{10320.,TEXT("TÅSENTUNNELEN")},{11642.,TEXT("NYDALEN")},
                {12596.,TEXT("FRYSJAVEIEN")},{13598.,TEXT("KJELSÅSVEIEN")}};
            for(const Marker& M:Destinations)if(S<M.Station)return M;
        }else{
            static const Marker Destinations[]={{1018.,TEXT("BREKKE")},{4300.,TEXT("HAMMEREN")},
                {5606.,TEXT("MARIDALEN SKOLE")},{8476.,TEXT("SKAR")},{12022.,TEXT("MARIDALEN KIRKE")},
                {12582.,TEXT("KIRKERUINENE")},{13366.,TEXT("HAMMEREN")},{16666.,TEXT("BREKKE")}};
            for(const Marker& M:Destinations)if(S<M.Station)return M;
        }
        return {Skanse,TEXT("TEKNISK MUSEUM")};
    }
    double Next(double S) const
    {
        if(North)return Target(S).Station;
        return S<Skanse?Skanse:S<Camp?Camp:S<Foot?Foot:S<Top?Top:
               S<Return?Return:S<Climb?Climb:Climb+Finish;
    }
    const TCHAR* Name(double S) const
    {
        if(North)return Target(S).Caption;
        return S<Skanse?TEXT("SKANSEBAKKEN"):S<Camp?TEXT("BOGSTAD CAMPING"):
            S<Foot?TEXT("OLAF BULLS VEI"):S<Top?TEXT("VOKSEN SKOG"):
            S<Return?TEXT("ANKERVEIEN"):S<Climb?TEXT("GRESSBANEN"):TEXT("TRYVANN");
    }
    bool Load(const FString& Filename,const TArray<FVector>& Path);
    void Build(USceneComponent* Root,const TArray<FVector>& Path);
    void Update(double S,double Time,const FVector& Rider,const TArray<FVector>& Path);
    struct Vehicle {
        TWeakObjectPtr<UProceduralMeshComponent> Body,Trailer,Arm;
        double Shift=0.,PreviousGap=1.e6;
        int32 Style=0,Sport=0;
        bool TravelsWest=false;
    };
    TArray<Vehicle> Fleet;
    struct MetroUnit {
        TWeakObjectPtr<UProceduralMeshComponent> Cars[3];
        int Run=0;
        double Side=1.,Arrival=0.;
    };
    TArray<MetroUnit> Metro;
    // Station history belongs to this particular ride. Never carry a pass
    // across a teleport, a course switch or a reversal.
    double FleetTime=-1.,FleetStation=0.,SprayTime=-1000.;
    int32 SpraySeed=0,SprayVehicle=-1;
    FVector SprayOrigin=FVector::ZeroVector;
    bool FleetWest=false;
    TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
    int LampCell=-999;
    struct FProp
    {
        int32 Kind;
        FVector P;
        double Yaw,A,B,C;
        FString Label;
    };
    TArray<FProp> Props;
    struct FSpan
    {
        int32 Index;
        double Width;
        int32 Flags;
        double Left,Right;
    };
    TArray<TArray<FSpan>> Roads;
    // Compact read-only profile for roadside dressing after the main geometry is uploaded.
    struct FVergeProfile { float Width=0.f; int32 Flags=0; };
    TArray<FVergeProfile> VergeProfile;
    int32 RenderCars=4;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Fans;
    TArray<TWeakObjectPtr<USceneComponent>> Summit, Dinosaurs;
    TWeakObjectPtr<USceneComponent> ValleyRoot;
    bool bAtSummit=true;
};
