#pragma once
#include <cmath>

// The same three IDs are used by the garage, the mesh and the ride.
// Coefficients are game tuning values. No speed multipliers or added watts.
struct FDrivBikePhysics
{
    double Kg, AeroPct, PavedCrr, GravelCrr;

    static constexpr FDrivBikePhysics For(int KitBike)
    {
        return KitBike==1 ? FDrivBikePhysics{8.7, 0., .0055, .0075} :
               KitBike==2 ? FDrivBikePhysics{8., 20., .0045, .018} :
                            FDrivBikePhysics{8.,  0., .0040, .013};
    }

    constexpr double Rolling(bool Gravel) const { return Gravel ? GravelCrr : PavedCrr; }
    double Resistance(double TotalKg, double Slope, double Speed, bool Gravel) const
    {
        const double Load=TotalKg*9.80665*(Slope+Rolling(Gravel))/std::sqrt(1.+Slope*Slope);
        const double CdA=.34*(1.-AeroPct*.01);
        return Load+.5*1.21*CdA*Speed*Speed;
    }

    // Steady speed for the garage comparison, with the ride's drivetrain loss.
    double FlatKmh(double RiderKg, double Watts, bool Gravel) const
    {
        double Lo=0., Hi=24.;
        for (int i=0;i<24;++i)
        {
            const double V=(Lo+Hi)*.5;
            if (Resistance(RiderKg+Kg,0.,V,Gravel)*V < .972*Watts) Lo=V;
            else Hi=V;
        }
        return 3.6*Lo;
    }
};
