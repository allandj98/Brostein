#pragma once
#include <algorithm>
#include <cmath>

// Low-order lunar series, degrees from J2000. Position includes the observer's
// parallax, without refraction. See stjarnhimlen.se/comp/ppcomp.html (8–10).
namespace U3Moon {
constexpr double Rad=3.14159265358979323846/180.;
struct Sky { double Altitude, Bearing, Fraction, Radius; };
inline Sky Observe(double UnixSeconds,double Latitude,double Longitude){
    const double D=UnixSeconds/86400.-10957.5;
    const auto S=[](double X){return std::sin(X*Rad);};
    const auto C=[](double X){return std::cos(X*Rad);};
    const double L=218.31645+13.17639648*D, M=134.9634+13.06499295*D;
    const double F=93.2721+13.22935024*D, E=297.8502+12.19074912*D;
    const double G=357.5291+.98560028*D;
    const double Sun=280.46646+.98564736*D+1.9146*S(G)+.020*S(2*G);
    const double Lon=L+6.289*S(M)+1.274*S(2*E-M)+.658*S(2*E)+.214*S(2*M)
        -.186*S(G)-.114*S(2*F)+.059*S(2*E-2*M)+.057*S(2*E-G-M)
        +.053*S(2*E+M)+.046*S(2*E-G)+.041*S(M-G)-.035*S(E)-.031*S(M+G);
    const double Lat=5.128*S(F)+.281*S(M+F)+.278*S(M-F)+.173*S(2*E-F)
        +.055*S(2*E+F-M)+.046*S(2*E-F-M)+.033*S(2*E+F)+.017*S(2*M+F);
    const double Km=385001.-20905.*C(M)-3699.*C(2*E-M)-2956.*C(2*E)-570.*C(2*M);
    const double Tilt=23.43929-.000000356*D;
    const double X=C(Lat)*C(Lon), Y=C(Lat)*S(Lon)*C(Tilt)-S(Lat)*S(Tilt);
    const double Z=C(Lat)*S(Lon)*S(Tilt)+S(Lat)*C(Tilt);
    const double Sidereal=280.46061837+360.98564736629*D+Longitude;
    const double Meridian=X*C(Sidereal)+Y*S(Sidereal);
    const double East=Y*C(Sidereal)-X*S(Sidereal);
    const double North=Z*C(Latitude)-Meridian*S(Latitude);
    const double Up=Z*S(Latitude)+Meridian*C(Latitude)-6371./Km;
    const double Horizontal=std::hypot(East,North);
    const double Fraction=std::clamp((1.-C(Lat)*C(Lon-Sun))*.5,0.,1.);
    return {std::atan2(Up,Horizontal)/Rad,std::atan2(East,North)/Rad,
            Fraction,1737.4/(Km*std::hypot(Horizontal,Up))};
}
}
