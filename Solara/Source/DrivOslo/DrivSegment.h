#pragma once

// Gressbanen to Tryvann, 2264963. These are stations on the map centreline.
// Elapsed time is simulated ride time, excluding pauses and photo mode.
struct FDrivSegment
{
    static constexpr double StartGate = 18.;
    static constexpr double FinishGate = 5558.;
    // Same distance alignment as Route/segment_profile.py. Game stations
    // are spaced along the road, while the segment uses GPS distances.
    static double Remaining(double Station)
    {
        static constexpr double Marks[][2] = {
            {18.,0.},{785.,770.},{1443.,1430.},{1686.,1680.},
            {2204.,2200.},{3040.,3040.},{3866.,3870.},{4116.,4120.},
            {4262.,4260.},{4580.,4580.},{4858.,4860.},{5140.,5140.},
            {5558.,5561.2}
        };
        if (Station <= StartGate) return 5561.2;
        double S=StartGate, D=0.;
        for (const auto& Mark : Marks)
        {
            if (Station <= Mark[0])
                return 5561.2-(D+(Station-S)*(Mark[1]-D)/(Mark[0]-S));
            S=Mark[0];
            D=Mark[1];
        }
        return 0.;
    }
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
