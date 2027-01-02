#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace DrivFlanders {
// Metres. Index road segments once per course, including distant stations
// which pass the same plot on the return leg. Never scan the loop per tree.
class RoadClearance {
    struct Segment { double X,Y,Z,Radius; int Index; };
    int Count=0;
    std::unordered_map<std::uint64_t,std::vector<Segment>> Cells;
    static int Cell(double V){return int(std::floor(V/24.));}
    static std::uint64_t Key(int X,int Y){
        return (std::uint64_t(std::uint32_t(X))<<32)|std::uint32_t(Y);
    }
public:
    void Add(double X,double Y,double Z,double X1,double Y1,double Z1,double Width){
        // Enclose both road cross sections and the triangles between them.
        const double R=Width+.5*std::hypot(X1-X,Y1-Y);
        const Segment S{.5*(X+X1),.5*(Y+Y1),.5*(Z+Z1),R,Count++};
        for(int I=Cell(S.X-R);I<=Cell(S.X+R);++I)
            for(int J=Cell(S.Y-R);J<=Cell(S.Y+R);++J)
                Cells[Key(I,J)].push_back(S);
    }
    bool Clear(double X,double Y,double Z,double Depth,double HalfSpan,double NX=1.,double NY=0.,int Local=-1)const{
        const double Extent=std::hypot(Depth,HalfSpan);
        for(int I=Cell(X-Extent);I<=Cell(X+Extent);++I)
            for(int J=Cell(Y-Extent);J<=Cell(Y+Extent);++J){
                const auto It=Cells.find(Key(I,J));
                if(It==Cells.end())continue;
                for(const auto& S:It->second){
                    if(std::abs(S.Z-Z)>9.)continue;
                    // Barriers are intentionally at the edge of their own
                    // lane. Only compare them to other passes of the loop.
                    if(Local>=0){
                        const int Gap=std::abs(S.Index-Local);
                        if(std::min(Gap,Count-Gap)<=10)continue;
                    }
                    const double U=S.X-X,V=S.Y-Y;
                    const double A=std::max(0.,std::abs(U*NX+V*NY)-Depth);
                    const double B=std::max(0.,std::abs(V*NX-U*NY)-HalfSpan);
                    if(A*A+B*B<=S.Radius*S.Radius)return false;
                }
            }
        return true;
    }
};
}
