#pragma once

#include "OsloStations.h"
// Time only Kongsveien on each circuit.
struct FDrivSegment
{
    static constexpr double StartGate = Oslo::Gate;
    static constexpr double FinishGate = Oslo::Summit;
    static double Remaining(double Station) { return FMath::Clamp(FinishGate-Station,0.,FinishGate-StartGate); }
    double Elapsed = 0.;
    double Joules = 0.;
    bool bRunning = false;
    bool bFinished = false;

    void Advance(double From, double To, double Delta, double Watts)
    {
        if (To < From || Delta <= 0.) return;
        double Counted = Delta;
        if (!bRunning)
        {
            if (From > StartGate || To <= StartGate) return;
            Elapsed = Joules = 0.;
            bRunning = true;
            bFinished = false;
            Counted -= Delta * (StartGate - From) / (To - From);
        }
        if (To >= FinishGate && To > From)
        {
            Counted -= Delta * (To - FinishGate) / (To - From);
            bRunning = false;
            bFinished = true;
        }
        Elapsed += Counted;
        Joules += Watts * Counted;
    }
};
