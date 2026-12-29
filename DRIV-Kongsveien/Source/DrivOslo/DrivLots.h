#pragma once
#include <vector>
#include <cmath>

// Route-space footprints. All distances in metres, positive side uphill
// right. Built once from actual accepted buildings, never at tick time.
struct FDrivLots
{
    struct Entry { double Station, Offset, HalfWidth, HalfDepth; bool Garage; };
    std::vector<Entry> Sites;
    // Surveyed roots on the terrain apron. Coordinates are in world cm.
    struct VergeRoot { double X,Y,Z,Heading,Station; bool Meadow; };
    std::vector<VergeRoot> Verge;

    void Add(double Station,double Offset,double HalfWidth,double HalfDepth,bool Garage)
    {
        Sites.push_back({Station,Offset,HalfWidth,HalfDepth,Garage});
    }

    bool Occupied(double Station,double Offset,double Margin=0.) const
    {
        if (Station>2050. || std::abs(Offset)>34.) return false;
        for (const auto& Site:Sites)
        {
            if (Site.Offset*Offset<=0.) continue;
            const double X=std::abs(Station-Site.Station);
            if (X>Site.HalfWidth+Margin+.35) continue;
            const double Y=std::abs(Offset), Centre=std::abs(Site.Offset);
            if (std::abs(Y-Centre)<=Site.HalfDepth+Margin+.55) return true;
            // Include the projecting porch, steps and walk to the street.
            const double Access=Site.Garage?2.28:(Y>Centre-Site.HalfDepth-2.1?1.35:.92);
            if (X<Access+Margin && Y<Centre+Margin) return true;
        }
        return false;
    }

    // Height of the street edge in cm. Keep the walking line level.
    double Kerb(double Station) const
    {
        if (Station<2050.)
            for (const auto& Site:Sites)
                if (Site.Garage && Site.Offset>0.)
                {
                    const double X=std::abs(Site.Station-Station);
                    if (X<4.5) return X<2.5?2.:2.+4.5*(X-2.5);
                }
        return 11.;
    }
};
