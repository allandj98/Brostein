#pragma once
#include "OsloStations.h"

// A repeatable lighting and motion check. Match the five shots in the
// mobile preview, but let the game advance the bike on its own road.
namespace DrivShowcase
{
struct Shot
{
    double Station, Speed, Rpm, Watts;
    int Frames;
    bool Downhill, SideCamera;
};
inline constexpr Shot Shots[] = {
    {24., 8., 88., 265., 75, false, false},
    {38., 9., 93., 310., 84, false, false},
    {Oslo::Gate+342., 5.9, 84., 390., 78, false, false},
    {Oslo::Gate+739., 5.4, 83., 415., 78, false, false},
    {Oslo::Gate+1450.,6.1,90.,430.,72,false,false},
    {Oslo::Plain, 9.3, 95., 340., 75, false, false},
    {Oslo::Turn, 11., 86., 190., 90, true, false},
    {Oslo::Return, 8.8, 87., 275., 75, false, false},
    {32.,8.,85.,260.,72,false,false},
    {Oslo::Circle-58.,7.,82.,235.,108,false,false},
    {Oslo::Circle-42.,6.,78.,233.,96,false,false},
    {Oslo::School-68.,5.4,90.,415.,84,false,false},
    {Oslo::Turn+657.,9.,81.,98.,75,true,false},
    {Oslo::Return+160.,9.,81.,268.,75,false,false}
};
constexpr int Count=sizeof(Shots)/sizeof(Shot);

struct Timeline
{
    int Index=0;
    double Elapsed=0.;
    bool Starting=true;
    template<class Begin, class Move>
    void Advance(double Left, Begin Cut, Move Ride)
    {
        while (Left>1.e-9)
        {
            const Shot& Clip=Shots[Index];
            if (Starting) { Cut(Clip); Starting=false; }
            constexpr double CoastAt=32./30.;
            const double End=Clip.Frames/30.;
            const bool Coast=Clip.Downhill && Elapsed>=CoastAt-1.e-9;
            const double Stop=Clip.Downhill && !Coast ? CoastAt : End;
            double Dt=Left<1./60. ? Left : 1./60.;
            if (Dt>Stop-Elapsed) Dt=Stop-Elapsed;
            Ride(Dt,Coast ? 0. : Clip.Rpm,Coast ? 0. : Clip.Watts);
            Elapsed+=Dt;
            Left-=Dt;
            if (Elapsed>=End-1.e-9)
            {
                Index=(Index+1)%Count;
                Elapsed=0.;
                Starting=true;
            }
        }
    }
};
}

