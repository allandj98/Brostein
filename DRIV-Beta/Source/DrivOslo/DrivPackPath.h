#pragma once
#include "DrivRoadFrame.h"
#include "DrivPath.h"

// Continue the *visual* group along the existing service road past the
// timing gate. Never extrapolate the final 9.7% climbing grade into midair.
namespace DrivPackPath
{
    struct Pose { FVector Base, Axis; };
    template<class Read>
    inline Pose Place(const Read& Lane,const TArray<FVector>& Path,double S,double Offset)
    {
        const double End=(Path.Num()-1)*2.;
        auto Point=[&](double D)
        {
            if (D<=End) return Lane(D);
            const double Extra=D-End;
            auto Row=[&](double E)
            {
                if (E<=0.) return Lane(End);
                const FVector Across=FVector::CrossProduct(FVector::UpVector,
                    FDrivRoadFrame::AccessCentre(Path,E+2.)-FDrivRoadFrame::AccessCentre(Path,E-2.)).GetSafeNormal();
                constexpr double Crown=2.8*1.52*1.52/(FDrivRoadFrame::RoadEdge*FDrivRoadFrame::RoadEdge);
                return FDrivRoadFrame::AccessCentre(Path,E)+Across*152.-FVector::UpVector*Crown;
            };
            const double A=2.*std::floor(.5*Extra);
            return Row(A)*(1.-.5*(Extra-A))+Row(A+2.)*(.5*(Extra-A));
        };
        const FVector Axis=(DrivPath::Smooth(Point,S+1.25)-DrivPath::Smooth(Point,S-1.25)).GetSafeNormal();
        const FVector Cross=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
        const double Edge=FDrivRoadFrame::RoadEdge;
        const double Z=-2.8*Offset*(3.04+Offset)/(Edge*Edge);
        FVector Centre=DrivPath::Smooth(Point,S)+Cross*(100.*Offset);
        const double Half=.514/FMath::Clamp((Point(S+1.)-Point(S-1.)).Size()*.005,.70,1.30);
        const double Front=Point(S+Half).Z,Rear=Point(S-Half).Z;
        Centre.Z=.5*(Front+Rear)+Z-.095;
        const FVector Forward=FVector::CrossProduct(Cross,FVector::UpVector);
        return {Centre,(Forward*102.8+FVector::UpVector*(Front-Rear)).GetSafeNormal()};
    }

    // Mesh evaluation and transform updates share a single uphill placement.
    // Storing the two input coordinates also handles pause, group toggles and
    // the first pose after a photo tour, when Animate may not have run.
    struct Cache
    {
        Pose Value{};
        double Station=-1., Across=0.;
        template<class Read>
        const Pose& Get(const Read& Lane,const TArray<FVector>& Path,double S,double Offset)
        {
            if (Station!=S || Across!=Offset)
            {
                Value=Place(Lane,Path,S,Offset);
                Station=S;
                Across=Offset;
            }
            return Value;
        }
    };
}
