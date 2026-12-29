#pragma once
#include "DrivValley.h"

// Routes share the original mesh stations. Only the ridden lines change.
// Ring station zero is Gressbanen, eastbound through the two main tunnels.
struct FOsloTour
{
    bool Active=false, Special=false;
    double Climb()const{return Special?40232.:4938.;}
    double Finish()const{return Special?56096.:36074.;}
    double Stop()const{return Special?54792.:14868.;}
    double Peak()const{return Special?21326.:36074.;}
    double RingAt(double S,bool Back)const
    {
        if(Special){
            if(S<16720. || S>40232.)return -1.e5;
            return S<Peak()?S-2420.:40232.-S;
        }
        return (Back || S>=17168.)?S-17168.:-1.e5;
    }
    bool InTraffic(double S,bool Back)const
    {
        const double D=RingAt(S,Back);
        return D>4660. && D<14000.;
    }
    const double* Views()const
    {
        static const double Three[]={120.,1190.,3220.,5020.,7550.,10620.,11190.,13200.,23532.,26985.,31534.,36018.};
        static const double Five[]={82.,1900.,3340.,6280.,7186.,15100.,16738.,21274.,33646.,42752.,46185.,56012.};
        return Special?Five:Three;
    }
    FDrivValley::Marker Target(double S,bool Back)const
    {
        using Mark=FDrivValley::Marker;
        if(Back){
            if(!Special){
                if(S>31528.)return {31528.,TEXT("MUSELUNDEN")};
                if(S>22188.)return {22188.,TEXT("SMESTAD")};
                if(S>17168.)return {17168.,TEXT("GRESSBANEN")};
            }
            return {Stop(),TEXT("ANKERVEIEN")};
        }
        static const Mark Three[]={
            {1304.,TEXT("OLAF BULLS VEI")},{4938.,TEXT("GRESSBANEN")},{10950.,TEXT("TRYVANNSTÅRNET")},
            {17168.,TEXT("GRESSBANEN")},{22188.,TEXT("RING 3")},{27142.,TEXT("ULLEVAAL STADION")},
            {30050.,TEXT("STORO")},{31528.,TEXT("MUSELUNDEN")},{33186.,TEXT("GREFSENKOLLVEIEN")}};
        static const Mark Five[]={
            {1540.,TEXT("KONGSVEIEN")},{3476.,TEXT("SPORTSPLASSEN")},{5538.,TEXT("OSLO HOSPITAL")},
            {7248.,TEXT("EKEBERGSLETTA")},{10630.,TEXT("RYEN")},{15142.,TEXT("CARL BERNERS PLASS")},
            {16780.,TEXT("MUSELUNDEN")},{21326.,TEXT("GREFSENKOLLEN")},{25872.,TEXT("MUSELUNDEN")},
            {30258.,TEXT("ULLEVAAL STADION")},{35212.,TEXT("SMESTAD")},{40232.,TEXT("GRESSBANEN")},
            {46244.,TEXT("TRYVANNSTÅRNET")},{52462.,TEXT("GRESSBANEN")},{54792.,TEXT("ANKERVEIEN")}};
        if(Special){for(auto M:Five)if(S<M.Station)return M;}
        else{for(auto M:Three)if(S<M.Station)return M;}
        return {Finish(),Special?TEXT("OLAF BULLS VEI"):TEXT("GREFSENKOLLEN")};
    }
    TArray<FVector> CrossCity;
    FDrivValley West, East, South;
    int Current=-1;
    bool Build(USceneComponent* Root,UProceduralMeshComponent* Land,UProceduralMeshComponent* Autumn,
               const TArray<FVector>& Line,TArray<FVector>& Return,TArray<FTransform>& Stands);
    void Update(double S,bool Back,double Seconds,const FVector& Rider);
};
