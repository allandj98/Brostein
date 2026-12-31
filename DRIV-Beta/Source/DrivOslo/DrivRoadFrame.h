#pragma once

#include "CoreMinimal.h"
#include "DrivJunctions.h"
#include "Try50DTM.inl"
#include "Try50Summit.h"
#include <cmath>
#include "Try50Water.h"

// Station and signed road offsets are metres. The route and returned world
// positions are centimetres. Positive offsets are on the uphill rider's right.
struct FDrivRoadFrame
{
    static constexpr double RoadEdge=3.35;
    static constexpr double Reach=292.;
    static constexpr double JumpStation=2760.;
    static constexpr double LakeLength=109.;
    static constexpr double LakeWidth=44.;
    static constexpr int32 Before=18;
    static constexpr int32 After=224;
    static constexpr double Profile[]={0.,.91,1.66,2.43,RoadEdge,3.68,4.25,
        5.75,8.6,12.,17.,24.,36.,58.,94.,156.,Reach};
    static constexpr int32 Half=UE_ARRAY_COUNT(Profile)-1;

    const TArray<FVector>& Path;
    const double Start,Length;

    struct FStation
    {
        FVector Centre,Right;
        double Width[2]={Reach,Reach};
        double EdgeLift[2]={0.,0.};
    };
    TArray<FStation> Rows;
    FVector LakeCentre=FVector::ZeroVector, LakeAlong=FVector::ForwardVector, LakeAcross=FVector::RightVector;
    bool bHasLake=false;

    static FVector Flat(const FVector& V)
    {
        return FVector(V.X,V.Y,0.).GetSafeNormal();
    }

    static bool IsUsable(const TArray<FVector>& Route)
    {
        if (Route.Num()<2 || Route.Num()>3000) return false;
        for (int32 I=0; I<Route.Num(); ++I)
        {
            if (Route[I].ContainsNaN()) return false;
            if (I && FVector::DistSquared2D(Route[I],Route[I-1])<1.) return false;
            if (I>1 && FVector::DistSquared2D(Route[I],Route[I-2])<1.) return false;
        }
        return true;
    }

    explicit FDrivRoadFrame(const TArray<FVector>& Route,double StartDistance=0.)
        : Path(Route),Start(StartDistance),Length((Route.Num()-1)*2.)
    {
        Rows.Reserve(Path.Num()+Before+After);
        for (int32 I=-Before; I<Path.Num()+After; ++I)
        {
            const double S=2.*I;
            FStation Row;
            Row.Centre=Centre(S);
            Row.Right=FVector::CrossProduct(FVector::UpVector,Flat(Centre(S+2.)-Centre(S-2.)));
            Rows.Add(Row);
        }
        // Bound each strip by the bisectors to the other samples. For a point
        // C+t*Right equidistant from C and C+V, t=dot(V,V)/(2*dot(V,Right)).
        // This also limits the inside of a hairpin to its local bend radius.
        // The climb has around 3000 rows and this runs only at level load.
        for (FStation& A : Rows)
        {
            for (const FStation& B : Rows)
            {
                const FVector V=B.Centre-A.Centre;
                const double XY=V.X*V.X+V.Y*V.Y;
                if (XY>4.e4*Reach*Reach || XY<1.) continue;
                const double Dot=V.X*A.Right.X+V.Y*A.Right.Y;
                const int32 J=Dot>0. ? 1 : 0;
                if (XY>=200.*A.Width[J]*std::abs(Dot)) continue;
                A.Width[J]=FMath::Max(4.26,XY/(200.*std::abs(Dot)));
                A.EdgeLift[J]=FMath::Clamp(.5*V.Z,-26.*A.Width[J],26.*A.Width[J]);
            }
        }
        // A sampled bend can have unequal chord lengths. Its two adjacent
        // normals may cross a little before either bisector. Stop both strips
        // just short of their intersection so the last triangles do not flip.
        const auto Limit=[](FStation& Row,double T)
        {
            const int32 J=T>0. ? 1 : 0;
            Row.Width[J]=FMath::Clamp(.00999*std::abs(T),4.26,Row.Width[J]);
        };
        for (int32 I=1; I<Rows.Num(); ++I)
        {
            FStation& A=Rows[I-1];
            FStation& B=Rows[I];
            const FVector V=B.Centre-A.Centre;
            const double Det=A.Right.X*B.Right.Y-A.Right.Y*B.Right.X;
            if (std::abs(Det)<1.e-9) continue;
            Limit(A,(V.X*B.Right.Y-V.Y*B.Right.X)/Det);
            Limit(B,(V.X*A.Right.Y-V.Y*A.Right.X)/Det);
        }
        bHasLake=Start<=5000. && Start+Length>=5260.;
        if (bHasLake)
        {
            // Water altitude follows the existing road locally. At S5000
            // that road is lower than Kartverket terrain at the same XY.
            LakeCentre=Path[0]+FVector(Try50Water::X0,Try50Water::Y0,0.)*100.;
            LakeCentre.Z=Centre(5000.-Start).Z-125.;
        }
    }

    static double Smooth(double X)
    {
        const double T=FMath::Clamp(X,0.,1.);
        return T*T*(3.-2.*T);
    }

    static FVector AccessCentre(const TArray<FVector>& Route,double Extra)
    {
        const FVector Dir=Flat(Route.Last()-Route[Route.Num()-2]);
        // Blend the final surveyed tangent into a northbound access lane.
        // The riding lanes and their paving are supplied separately.
        const double Ramp=Smooth((Extra-24.)/366.);
        const FVector North=FVector::ForwardVector;
        return Route.Last()+North*(100.*Extra)+(Dir-North)*(2000.*(1.-std::exp(-Extra/20.)))+
            FVector(0.,-1930.*Ramp,1230.*Ramp);
    }

    FVector Centre(double S) const
    {
        if (S<0.) return Path[0]+Flat(Path[1]-Path[0])*(100.*S);
        if (S>=Length) return AccessCentre(Path,S-Length);
        const int32 I=FMath::Min(int32(S*.5),Path.Num()-2);
        return Path[I]+(Path[I+1]-Path[I])*(S*.5-I);
    }

    int32 RowAt(double S) const
    {
        return FMath::Clamp(FMath::FloorToInt32(S*.5)+Before,0,Rows.Num()-2);
    }

    FVector Right(double S) const
    {
        const int32 I=RowAt(S);
        const double T=FMath::Clamp(.5*S+Before-I,0.,1.);
        return (Rows[I].Right*(1.-T)+Rows[I+1].Right*T).GetSafeNormal();
    }

    FVector ForwardAt(double S) const
    {
        return FVector::CrossProduct(Right(S),FVector::UpVector);
    }

    // Same 4 m posts govern the beam sweep and vegetation setbacks.
    bool RailSpan(double S) const
    {
        const double D=S+Start;
        return ((D>=4300. && D<4340.) || (D>=4608. && D<4688.)) && S<Length-120. &&
            std::abs(S+Start-4750.)>=17. && FDrivJunctions::Clearance(S+Start+2.,-1.)>3.;
    }

    bool NearRail(double S) const
    {
        const double Post=4.*std::floor((S+Start)*.25)-Start;
        return RailSpan(Post) || RailSpan(Post-4.) || RailSpan(Post+4.);
    }

    static bool InRockCut(double D,double Side)
    {
        return Side<0. ? D>=4820. && D<=4902. : D>=4844. && D<=4932.;
    }

    static bool Clearing(double D,double Side)
    {
        if (D>=2798. && D<=2922. && std::abs(Side)<12.) return true;
        if (D>=3350. && D<=3400. && std::abs(Side)<12.) return true;
        if (D>=4735. && D<=4765.) return true;
        if (Side<0.) return (D>=2315. && D<=3130. && std::abs(Side)<(D>2500. && D<2800.?160.:105.));
        if(D>=4240. && D<=4530. && std::abs(Side)<(D<4300. || D>4485.?20.:9.))return true;
        return (D>=2060. && D<=2435.) || (D>=2990. && D<=3280.) ||
               (D>=5000. && D<=5260.);
    }

    // Legacy vegetation masks use 1 for the shore and 1.14 for the
    // adjacent verge. The signed distance comes from all four OSM rings.
    double LakeRadiusSquared(const FVector& P) const
    {
        const FVector V=(P-LakeCentre)*.01;
        return 1.+.05*Try50Water::Shore(V.X,V.Y);
    }

    bool Fits(double S,double Side,double Radius) const
    {
        const int32 I=RowAt(S), J=Side>0. ? 1 : 0;
        const double Abs=std::abs(Side);
        if (Abs-Radius<RoadEdge) return false;
        if (Abs+Radius>FMath::Min(Rows[I].Width[J],Rows[I+1].Width[J])) return false;
        // A house or a large crown can reach around a bend toward another
        // branch even when its centre lies on the correct strip.
        if (Radius<1.) return true;
        const FVector P=Centre(S)+Right(S)*(100.*Side);
        const double Clearance=100.*(RoadEdge+Radius+.18);
        for (const FStation& Row : Rows)
            if (FVector::DistSquared2D(P,Row.Centre)<Clearance*Clearance) return false;
        return true;
    }

    // Keep the pavement and shoulder at their true widths. Compress the
    // outer grass bands smoothly where returning road sections meet.
    // Approximate pavement edge derived from NVDB type 99 line spacing.
    // The crown and both wheel tracks remain independent of the edge profile.
    static double TryWidth(double D){
        return 3.35+.975*Smooth((D-4578.)/62.)-1.137*Smooth((D-4874.)/107.)
            +.31*Smooth((D-5090.)/32.)-.30*Smooth((D-5186.)/50.)+.162*Smooth((D-5532.)/53.);
    }
    double Offset(int32 I,double Side) const
    {
        const double Limit=Rows[I].Width[Side>0. ? 1 : 0];
        const double From=FMath::Max(4.25,Limit*.6);
        const double D50=2.*(I-Before)+Start;
        if(D50>=4578. && D50<5586. && Length>=5500. && std::abs(Side)>2.43){
            const double V=std::abs(Side),Sign=Side>0.?1.:-1.;
            const double Stretch=FMath::Min(TryWidth(D50)-RoadEdge,(Limit-4.25)*.71);
            Side+=Sign*Stretch*Smooth((V-2.43)/.92)*(1.-Smooth((V-4.25)/4.35));
        }
        const double A=std::abs(Side);
        if (A<=From || Limit>=Reach) return Side;
        const double Cap=Limit-From, Delta=A-From;
        const double Mapped=From+Delta*Cap/(Cap+Delta*(Reach-Limit)/(Reach-From));
        return Side>0. ? Mapped : -Mapped;
    }

    // Distant points hundreds of metres apart along the road can be
    // neighbours on opposite sides of a switchback. Use a single world-space
    // elevation there instead of the height of whichever row wins a tie.
    // Sample every 20 m. Inverse-cube weights on squared distance give a
    // smooth local average with no per-vertex heap allocation.
    double Hinterland(const FVector& P) const
    {
        double Weight=0., Elevation=0., Nearest=1.e12;
        for (int32 K=0;K<Rows.Num();K+=10)
        {
            const FVector& Q=Rows[K].Centre;
            const double D2=FVector::DistSquared2D(P,Q)*.0001;
            if (D2>640000.) continue;
            Nearest=FMath::Min(Nearest,D2);
            const double W=10000./(D2+1024.);
            const double Kernel=W*W*W;
            Weight+=Kernel;
            Elevation+=Kernel*Q.Z;
        }
        if (Weight<=0.) return P.Z;
        const double Roll=235.*std::sin(.00039*P.X+.00023*P.Y)
                         +165.*std::cos(.00065*P.Y-.00017*P.X);
        return Elevation/Weight+Roll-2000.*Smooth((std::sqrt(Nearest)-105.)/180.);
    }

    FVector Grid(int32 I,double Side) const
    {
        const FStation& Row=Rows[I];
        const double S=2.*(I-Before), D=Start+S;
        const double A=std::abs(Side);
        FVector P=Row.Centre+Row.Right*(100.*Side);
        // Grade the full arrival area, including the west parking circuit.
        // A small undercut keeps the terrain below the separate asphalt mesh.
        if(S>Length && Length>=5500.)
        {
            const double X=(P.X-Path.Last().X)*.01;
            const double Height=200.*Smooth(X/93.)+1030.*Smooth((X-235.)/137.);
            P.Z=Path.Last().Z+Height-5.-18.*Smooth(X/5.)-2600.*Smooth((A-165.)/121.);
            P.Z+=100.*Try50SummitRelief(X,(P.Y-Path.Last().Y)*.01);
            return P;
        }
        const double Edge50=Length>=5500.?TryWidth(D):RoadEdge;
        if (A<=Edge50)
        {
            P.Z-=2.8*FMath::Min(1.,A*A/(RoadEdge*RoadEdge));
            return P;
        }
        const double Verge=Smooth((A-Edge50)/1.05);
        const double Summit=Smooth((S-Length+340.)/310.);
        const double Rise=.126+.087*std::sin(D*.023+Side*.052)
            +.064*std::sin(D*.057-Side*.073)+(Side>0.?.027:-.036);
        const double Relief=.62*std::sin(D*.17+Side*.24)+1.06*std::cos(D*.083-Side*.16);
        const double Urban=.39+.61*Smooth((D-1900.)/560.);
        // Local verge gradients should not continue for hundreds of metres.
        // Blend the distant hillside into a lower, gently varying ridge.
        const double FarField=Smooth((A-25.)/54.);
        const double Ridge=5.8+2.9*std::sin(.009*D+.006*Side)+2.*std::cos(.015*D);
        const double Bank=(Rise*(A-RoadEdge)*Verge+Relief*Smooth((A-3.)/17.))*(1.-FarField)+Ridge*FarField;
        const double Embankment=100.*Urban*(1.-Summit*.93)*Bank-2.8-Verge*(9.+3.*std::cos(D*.60));
        const int32 J=Side>0. ? 1 : 0;
        const double W=Row.Width[J];
        const double Blend=W>=Reach ? 0. : Smooth((A-4.25)/(W-4.25));
        P.Z+=Embankment*(1.-Blend)+Row.EdgeLift[J]*Blend;
        // Leave road, shoulders, gardens and the inner forest untouched.
        if (A>85.) P.Z+=(Hinterland(P)-P.Z)*Smooth((A-85.)/65.);
        if (Side>0. && D>2040. && D<2470.)
        {
            // The restaurant sits on the green space between two legs of
            // the switchback. Keep the uphill leg and its pavement clear.
            const double Lawn=Smooth((D-2040.)/40.)*Smooth((2470.-D)/45.)*Smooth((A-5.75)/10.);
            const double Terrace=Centre(2340.-Start).Z-80.;
            P.Z+=(Terrace-P.Z)*Lawn;
        }
        if (Side>0. && D>3060. && D<3260.)
        {
            const double Slope=Smooth((D-3060.)/58.)*Smooth((3260.-D)/62.)*Smooth((A-15.)/44.);
            P.Z+=(Row.Centre.Z-28.*(A-15.)-P.Z)*Slope;
        }
        if (Side>0. && D>=0. && D<=3460. && A<=5.75)
            P.Z=Row.Centre.Z-2.8;
        if (Side<0. && D>2360. && D<2980.)
        {
            // The bank facing the grandstand is a landscaped slope. On the
            // coarse outer grid, sharp changes in crossfall cast triangular
            // shadows at grazing angles. Retain the surveyed road edge, the
            // distant skyline and the separate, level arena pad.
            const double Meadow=Smooth((D-2440.)/80.)*Smooth((2770.-D)/90.)*
                Smooth((A-4.25)/6.)*Smooth((74.-A)/31.);
            if (Meadow>0.)
            {
                const double Knoll=Smooth((A-4.25)/29.);
                const double Z=Row.Centre.Z-12.+Knoll*(247.+35.*std::sin(.042*D+.058*A))
                    +16.*std::sin(.093*D-.106*A)*Smooth((A-5.)/10.);
                P.Z+=(Z-P.Z)*Meadow;
            }
            // Flatten the ski arena pad under the in-run, bowl and stands.
            const double Pad=Smooth((D-2360.)/120.)*Smooth((2980.-D)/130.)*Smooth((A-25.)/65.);
            P.Z+=(Row.Centre.Z-110.-P.Z)*Pad;
        }
        // Road mesh, kerbs, fences, and tree roots use this same interpolation.
        // The DEM is a ground model: never replace the riding line at bridges.
        if(Length>=5500. && D>=1850. && D<=5550. && A>4.25){
            const FVector Q=(P-Path[0])*.01, C=(Row.Centre-Path[0])*.01;
            const double H=Try50DTM(Q.X,Q.Y), Hc=Try50DTM(C.X,C.Y);
            if(H>-9000. && Hc>-9000.){
                const double Keep=Smooth((D-1850.)/170.)*Smooth((5550.-D)/100.);
                const double Y=(Side>0. && D<3460.) || (Side<0. && D>2450. && D<2920.)?5.75:4.25;
                const double Blend50=Keep*Smooth((A-Y)/(D>3100.?6.7:9.))*Smooth((Reach-A)/72.);
                const double E=100.*H+Path[0].Z+100.*(C.Z-Hc)*(1.-Smooth((A-11.)/22.));
                P.Z+=Blend50*(E-P.Z);
            }
            if(Side<0. && D>=2452. && D<=2918. && A<=5.75)P.Z=Row.Centre.Z-2.8;
        }
        // NVDB PV13070 S114-S117: the service apron at the foot of the
        // Holmenkollen bowl stays near 324 m ASL as Holmenkollveien climbs.
        // Use the same graded mesh for the forecourt, kerbs, cars and verge.
        // Path[0] is the Gressbanen datum (139.5 m) on all shared climbs.
        if(Length>=5500. && Side< -5.75 && D>2644. && D<2810. && A<59.)
        {
            const double Rim=Smooth((D-2704.)/19.)*Smooth((2770.-D)/14.);
            const double Lot=Smooth((D-2644.)/16.)*Smooth((2810.-D)/26.)*
                Smooth((A-5.75)/6.25)*Smooth((59.-A)/(23.+12.*Rim));
            const double Level=Path[0].Z+18295.+155.*Smooth((D-2665.)/23.);
            P.Z+=(Level-P.Z)*Lot;
        }
        // PV13070 S138 leaves the road in the gap between the two bridges.
        // The road in the training profile is higher than the measured road.
        // Ease down to 329.5 m ASL beyond the footprint of the paved walk.
        if(Length>=5500. && Side< -5.75 && D>2840. && D<2880. && A<65.)
        {
            const double Spur=2851.+.31*FMath::Max(0.,A-18.);
            const double Wedge=Smooth((13.-std::abs(D-Spur))/9.)*Smooth((65.-A)/13.);
            const double EdgeZ=Row.Centre.Z-2.8;
            const double GradeZ=EdgeZ+(Path[0].Z+19000.-EdgeZ)*Smooth((A-5.75)/24.);
            P.Z+=(GradeZ-P.Z)*Wedge;
        }
        if (bHasLake && D>=4780. && D<=5580. && Side>5.75)
        {
            const FVector Q=(P-LakeCentre)*.01;
            const double ShoreMetres=Try50Water::Shore(Q.X,Q.Y);
            if (ShoreMetres<24.)
            {
                const double BlendBank=Smooth((A-5.75)/5.5)*Smooth((24.-ShoreMetres)/17.);
                const double ShoreHeight=LakeCentre.Z+FMath::Clamp(14.*(ShoreMetres-2.),-210.,155.);
                P.Z+=(ShoreHeight-P.Z)*BlendBank;
            }
        }
        if (S>Length-20.)
        {
            // A level junction lets the parking approach turn off to the left.
            const double Paved=Smooth((S-Length+20.)/25.)*Smooth((Length+86.-S)/30.);
            P.Z+=(Row.Centre.Z-2.8-P.Z)*Paved;
        }
        // Grade the verge in the same grid used by the clipped access roads
        // and roots. The full carriageway and the pavement retain their
        // original profile. Ease out before a neighbouring switchback.
        if (A>Edge50+.33 && A<65. && !(Side>0. && D<3460. && A<=5.75))
        {
            const double T=A-RoadEdge;
            for (const auto& Arm:FDrivJunctions::Turns)
            {
                if (Arm.Sign*Side<=0. || T>=Arm.Depth+12. || std::abs(D-Arm.Station)>56.) continue;
                const double Lateral=std::abs(D-Arm.Middle(T))*(1.+Arm.Fan*T);
                const double Weight=Smooth((Arm.HalfWidth+10.+.26*T-Lateral)/7.)*
                    Smooth((Arm.Depth+12.-T)/18.)*Smooth((W-A)/8.);
                if (Weight<=0.) continue;
                const double BlendIn=Smooth((T-(Side>0. && D<3460. ? 2.4 : .33))/8.);
                const double Z=Centre(Arm.Station-Start).Z-2.8+100.*Arm.Grade*T-
                    1.65*FMath::Min(Lateral,Arm.HalfWidth);
                const double Target=Row.Centre.Z-2.8+(Z-Row.Centre.Z+2.8)*BlendIn;
                P.Z+=(Target-P.Z)*Weight;
            }
        }
        // Kongeveien / chapel parking (OSM W102854098 and W81147225).
        // Keep the low entrance tied to the modelled road, then give the
        // parking rows a slight 0.9% climb and 0.5% crossfall. The lane at
        // the rear crosses the 36-58 m grid strip at its southern end.
        if(Length>=5500. && Side< -4.25 && D>2914. && D<3020. && A<91.)
        {
            const double Rear=Smooth((D-2946.)/18.);
            const double Apron=Smooth((D-2914.)/13.)*Smooth((3020.-D)/26.)*
                Smooth((A-4.25)/4.35)*Smooth((91.-A)/(33.+22.*Rear));
            const double LotZ=Path[0].Z+19545.+95.*Smooth((D-2926.)/14.)+
                .90*FMath::Max(0.,D-2940.)+.50*(A-10.);
            P.Z+=(LotZ-P.Z)*Apron;
        }
        return P;
    }

    // Interpolate the actual two triangles of the mesh. Use the same diagonal
    // on either side of the centre so leaves and roots stay on the ground.
    FVector Ground(double S,double Side) const
    {
        const int32 I=RowAt(S);
        const double U=FMath::Clamp(.5*S+Before-I,0.,1.);
        const double Sign=Side<0. ? -1. : 1.;
        const double A=std::abs(Side);
        int32 J=1;
        while (J<Half && A>(1.-U)*Offset(I,Profile[J]*Sign)*Sign+
                              U*Offset(I+1,Profile[J]*Sign)*Sign) ++J;
        const double L=Sign>0. ? Profile[J-1] : -Profile[J];
        const double R=Sign>0. ? Profile[J] : -Profile[J-1];
        const double L0=Offset(I,L), R0=Offset(I,R);
        const double L1=Offset(I+1,L), R1=Offset(I+1,R);
        const double Cross=FMath::Clamp(Side,L0*(1.-U)+L1*U,R0*(1.-U)+R1*U);
        const double Diag=L0*(1.-U)+R1*U;
        const FVector P=Grid(I,L0), Q=Grid(I+1,R1);
        if (Cross<Diag)
        {
            const double V=(Diag-Cross)/FMath::Max(1.e-9,R1-L1);
            return P*(1.-U)+Grid(I+1,L1)*V+Q*(U-V);
        }
        const double V=(Cross-Diag)/FMath::Max(1.e-9,R0-L0);
        return P*(1.-U-V)+Grid(I,R0)*V+Q*U;
    }
};
