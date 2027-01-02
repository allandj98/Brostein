#include "../Source/DrivOslo/DrivRoadClearance.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <string>

struct Point { double X,Y,Z; };

int main(){
    using DrivFlanders::RoadClearance;
    RoadClearance Grid;
    Grid.Add(-25.,0.,0.,-23.,0.,0.,2.);
    assert(!Grid.Clear(-24.,-2.,0.,.1,.1));
    assert(!Grid.Clear(-24.,5.,0.,3.,.1,0.,1.));
    assert(Grid.Clear(-24.,5.,0.,3.,.1));
    assert(Grid.Clear(-24.,0.,15.,1.,1.));

    std::ifstream Input("Content/DrivData/rvvblue.csv");
    std::vector<Point> Road;
    std::string Line;
    while(std::getline(Input,Line)){
        std::replace(Line.begin(),Line.end(),',',' ');
        std::istringstream Row(Line);
        Point P{};
        if(Row>>P.X>>P.Y>>P.Z)Road.push_back(P);
    }
    assert(Road.size()==40201);
    auto add=[&](int Start,int End,double Width){
        for(int I=Start/2;I<End/2;++I){
            const auto A=Road[I],B=Road[I+1];
            Grid.Add(A.X,A.Y,A.Z,B.X,B.Y,B.Z,Width);
        }
    };
    // North shopfronts by the Markt and the last turn back into town.
    const double X=.5*(Road[8].X+Road[9].X),Y=.5*(Road[8].Y+Road[9].Y);
    auto shop=[&](int J){
        return Grid.Clear(X-39.-8.11*J,Y+31.+1.75*J,Road[8].Z-.34,4.03+1.5,4.68+1.5);
    };
    add(154,170,3.45);
    assert(!shop(8));
    assert(shop(5));
    add(80266,80288,3.45);
    assert(!shop(5));
    assert(shop(0));

    // A tree 22 m off one leg lands on the other leg 304 m earlier.
    const int I=65298/2;
    const auto P=Road[I];
    const double DX=Road[I+1].X-Road[I-1].X,DY=Road[I+1].Y-Road[I-1].Y;
    const double Length=std::hypot(DX,DY);
    const int Side=1;
    const double D=15.+(I*3+Side+13)%17;
    auto tree=[&]{
        return Grid.Clear(P.X-Side*D*DY/Length,P.Y+Side*D*DX/Length,P.Z-1.,2.,2.);
    };
    add(65240,65340,2.32);
    assert(tree());
    add(64980,65010,3.66);
    assert(!tree());
}
