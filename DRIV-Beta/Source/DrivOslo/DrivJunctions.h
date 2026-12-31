#pragma once
#include <cmath>

// Scenery only. Station is measured on the OSM/BRouter alignment in
// Route/build_route.py (attribution and ODbL in Route/README.md). Its
// landmarks anchor the mouths. Local approaches, grades and exits are
// estimates for the model, not surveyed roads or additional ride routes.
struct FDrivJunctions
{
    enum class EKind { Street, Main, Parking, Trail };
    struct FTurn
    {
        double Station, Sign, Depth, HalfWidth, Sweep, Bend, Grade, Fan;
        EKind Kind;
        // Distance out from the main road edge. Fan accounts for expansion
        // of the station grid on the outside of a hairpin.
        double Middle(double T) const { return Station+T*(Sweep+Bend*T/Depth); }
        double Width(double T) const
        {
            const double R=Kind==EKind::Trail ? 2. : 4.;
            const double Q=T<R ? 1.-T/R : 0.;
            return (HalfWidth+R*Q*Q*Q)/(1.+Fan*T);
        }
        double Opening() const { return Kind==EKind::Trail ? 4. : 6.; }
    };
    static constexpr FTurn Turns[]={
        // Uphill right = +1. Horizontal distances in metres.
        { 570., 1.,39.,2.54,-.22, .46, .046,0.,   EKind::Street}, // Krags vei
        { 796.,-1.,47.,3.10,-.10,-.13,-.080,.038, EKind::Main},   // Ankerveien west
        {1374., 1.,40.,2.92,-.06, .06,-.043,.061, EKind::Main},   // Besserud, east arm
        {1502.,-1.,37.,2.58,-.07, .17, .038,.056, EKind::Street}, // Setra vei
        {2142.,-1.,32.,2.89,-.24,.13,.05,.018, EKind::Street},
        {2212.,-1.,38.,2.72,-.08, .11, .052,.064, EKind::Street}, // station side
        {2325., 1.,17.,2.37, .24,-.31,-.034,0.,   EKind::Parking},// restaurant forecourt
        {2423.,-1.,41.,2.96, .22, .34, .058,.009, EKind::Street}, // lower arena approach
        {2574., 1.,22.,2.45,-.07,.14,.025,.004,EKind::Parking},
        {2929.,-1.,36.,2.81,-.31,-.44,-.010,0.,   EKind::Street}, // return from arena
        {2933., 1.,29.,2.44, .27, .19,-.063,.006, EKind::Parking},// Midtstubakken
        {3698.,-1.,42.,3.1,.31,-.14,.021,.006,EKind::Main}, // Voksenkollveien
        {4233., 1.,33.,2.65, .16, .35,-.037,.008, EKind::Parking},// Frognerseteren
        {4518., 1.,35.,2.91,-.31,.20,-.03,.004,EKind::Parking},
        {4518.,-1.,36.,3.03, .42, .38,-.075,0.,   EKind::Main},   // Voksenkollveien
        {4916., 1.,29.,2.11,.25,.13,-.085,.001,EKind::Parking},
        {5345.,-1.,22.,2.37,-.11,-.14,.037,.003,EKind::Parking},
        {5457., 1.,30.,2.43,-.15,.24,-.04,.002,EKind::Street},
        {5218.,-1.,31.,1.58,-.42,-.25,-.062,.010, EKind::Trail}   // Tomm Murstadbakken
    };

    static bool Blocks(double D,double Side,double Radius=0.)
    {
        if(Side<0. && D>2550. && D<2770. && std::abs(Side)>26. && std::abs(Side)<150.)return true;
        if(D>=4578. && D<4978. && std::abs(Side)<4.55+Radius*.85)return true;
        if(D>=2458. && D<=2914. && Side<0. && std::abs(Side)<5.62+Radius)return true;
        if(((D>2798. && D<2922.) || (D>=3350. && D<=3400.)) && std::abs(Side)<12.+Radius)return true;
        const double Offset=std::abs(Side)-3.35;
        for (const auto& J:Turns)
        {
            if (Side*J.Sign<=0. || std::abs(D-J.Station)>48.+Radius || Offset>J.Depth+Radius+1.) continue;
            const double T=Offset<0. ? 0. : Offset;
            const double Near=T>Radius ? T-Radius : 0.;
            if (std::abs(D-J.Middle(T))<=J.Width(Near)+1.1+1.55*Radius) return true;
            if (Near<4. && std::abs(D-J.Station)<J.Opening()+1.5+Radius) return true;
        }
        return false;
    }
    // Signed distance to the nearest opening on one verge. The 2 m kerb
    // and edge-paint rows share exactly the same end stations.
    static double Clearance(double D,double Side)
    {
        double Min=1.e6;
        for (const auto& J:Turns)
            if (J.Sign*Side>0.)
            {
                const double Gap=std::abs(D-J.Station)-J.Opening();
                if (Gap<Min) Min=Gap;
            }
        return Min;
    }
};
