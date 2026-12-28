#pragma once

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
    {2189.2, 5.2, 93., 480., 156, false, false},
    {2892.,  4.4, 83., 493.,  84, false, true },
    {2576.,  5.8, 94., 430., 106, false, false},
    {4736., 5.25, 91., 485., 168, false, false},
    {3870., 12.6, 97., 190., 140, true,  false}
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
