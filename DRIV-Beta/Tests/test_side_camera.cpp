#include "../Source/DrivOslo/DrivSideCamera.h"
#include "../Source/DrivOslo/DrivMotion.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <iterator>
#include <fstream>
#include <iostream>
#include <vector>

namespace
{
constexpr double Pi=3.141592653589793, Hz=60.;
struct Point
{
    double X=0.,Y=0.,Z=0.;
    Point operator+(Point W) const {return {X+W.X,Y+W.Y,Z+W.Z};}
    Point operator-(Point W) const {return {X-W.X,Y-W.Y,Z-W.Z};}
    Point operator*(double T) const {return {X*T,Y*T,Z*T};}
    double dot(Point W) const {return X*W.X+Y*W.Y+Z*W.Z;}
    double length() const {return std::sqrt(dot(*this));}
    double flat() const {return std::hypot(X,Y);}
    Point unit() const {return *this*(1./length());}
    Point right() const {return Point{-Y,X,0.}.unit();}
    Point up() const {return (Point{0.,0.,1.}-*this*Z).unit();}
};

struct Slice
{
    Point Lo{500.,500.,500.},Hi{-500.,-500.,-500.};
    void add(FDrivMotion::FPoint P)
    {
        Lo={std::min<double>(Lo.X,P.X),std::min<double>(Lo.Y,P.Y),std::min<double>(Lo.Z,P.Z)};
        Hi={std::max<double>(Hi.X,P.X),std::max<double>(Hi.Y,P.Y),std::max<double>(Hi.Z,P.Z)};
    }
};

// Conservatively bound each 10 cm slice of the actual rider and bicycle,
// including intermediate standing poses, wheel rotation and front steering.
std::vector<Point> model()
{
    std::ifstream In("Content/DrivData/rider.drv",std::ios::binary);
    std::vector<unsigned char> Bytes(std::istreambuf_iterator<char>(In),{});
    FDrivMotion Clip;
    if(!Clip.Open(Bytes.data(),Bytes.size())) throw std::runtime_error("invalid rider.drv");
    std::array<Slice,60> Bounds;
    for(int J=0;J<5;++J)
        for(int I=0;I<64;++I)
            Clip.Evaluate(I/64.,I*.09,float(J*.25),float((I%3-1)*.14),
                [&](unsigned Index,const FDrivMotion::FPoint& V){
                    const int Part=Index<Clip.Rear ? 0 : (Index<Clip.Front ? 1 : 2);
                    Bounds.at(Part*20+int(V.Z*.1)).add(V);
                });
    std::vector<Point> Parts;
    for(const Slice& B:Bounds)
    {
        if(B.Hi.Z<B.Lo.Z) continue;
        for(double X:{B.Lo.X,B.Hi.X})
            for(double Y:{B.Lo.Y,B.Hi.Y})
                for(double Z:{B.Lo.Z,B.Hi.Z})Parts.push_back({X,Y,Z});
    }
    if(Parts.empty()) throw std::runtime_error("rider bounds empty");
    return Parts;
}

struct Sweep
{
    double Margin=1.,Clearance=1.e9,PeakYaw=0.,PeakPitch=0.,PeakRate=0.,RMS=0.;
    double MinSpeed=100.,MaxSpeed=0.,Occupancy=0.;
    int Frames=0;
};

Sweep Run(bool Old,const std::vector<Point>& Route,const std::vector<Point>& Parts)
{
    Sweep Test;
    const int Last=int(Route.size())-1;
    for(int Dir:{1,-1})
    {
        std::vector<Point> Lane;
        for(int I=0;I<=Last;++I)
        {
            const Point Along=Route[std::min(I+1,Last)]-Route[std::max(I-1,0)];
            Lane.push_back(Route[I]+Along.right()*(152.*Dir)-Point{0.,0.,2.8*std::pow(1.52/3.35,2.)});
        }
        const auto At=[&](double S)
        {
            const int I=std::clamp(int(std::floor(.5*S)),0,Last-1);
            return Lane[I]+(Lane[I+1]-Lane[I])*(.5*S-I);
        };
        const auto Visual=[&](double S){return DrivPath::Smooth(At,S);};
        double PrevYaw=0.,PrevPitch=0.,PrevY=0.,PrevP=0.;
        Point PrevRig;
        for(int I=0;I<=20*Last;++I)
        {
            const double S=Dir>0?I*.1:Last*2.-I*.1;
            const double Half=.514*Dir/std::clamp((At(S+1.)-At(S-1.)).length()*.005,.7,1.3);
            Point Base=Visual(S),Front=Visual(S+Half),Rear=Visual(S-Half);
            Front.Z=At(S+Half).Z; Rear.Z=At(S-Half).Z;
            Base.Z=.5*(Front.Z+Rear.Z)-.095;
            const Point Bike=(Front-Rear).unit();
            const auto View=Old ? DrivCamera::View<Point>{
                Base-Bike.right()*357.-Bike*(132.+54.*std::sin(.36*I/Hz))+Point{0.,0.,121.},
                Base+Bike*24.+Point{0.,0.,86.},64.} : DrivSideCamera::Evaluate(At,S,Dir<0);
            const Point Forward=(View.Aim-View.Rig).unit(),Right=Forward.right(),Up=Forward.up();
            const double Width=2.*std::tan(View.Fov*Pi/360.),Height=Width*9./16.;
            if(!(std::abs(Forward.Z)<Forward.flat()*Height*.5)) throw std::runtime_error("horizon outside 16:9");
            // Road clearance via distance to the closest local centreline
            // segment (including the continuation past the endpoints).
            double Distance=1.e9;
            for(int J=std::max(0,int(S*.5)-3);J<=std::min(Last-1,int(S*.5)+3);++J)
            {
                Point A=View.Rig-Route[J],B=Route[J+1]-Route[J];
                A.Z=0.;B.Z=0.;
                const double T=std::clamp(A.dot(B)/B.dot(B),J==0?-1.:0.,J==Last-1?2.:1.);
                Distance=std::min(Distance,(A-B*T).flat());
            }
            Test.Clearance=std::min(Test.Clearance,335.-Distance);
            // Relative screen height of a fixed 162 cm vertical reference.
            const auto Y=[&](Point P){return P.dot(Up)/(P.dot(Forward)*Height);};
            Test.Occupancy+=Y(Base-View.Rig+Point{0.,0.,162.})-Y(Base-View.Rig);
            // Check the combined animation bounds every route metre.
            if(I%10==0)
            {
                for(int Roll=-35;Roll<=35;Roll+=5)
                {
                    const double C=std::cos(Roll*Pi/180.),R=std::sin(Roll*Pi/180.);
                    const Point Side=Bike.right()*C-Bike.up()*R,Vertical=Bike.up()*C+Bike.right()*R;
                    for(Point V:Parts)
                    {
                        const Point Ray=Base-View.Rig+Bike*V.X+Side*V.Y+Vertical*V.Z;
                        const double Depth=Ray.dot(Forward);
                        if(!(Depth>100.)) throw std::runtime_error("model too close to camera");
                        Test.Margin=std::min(Test.Margin,.5-std::max(std::abs(Ray.dot(Right))/Width,
                                              std::abs(Ray.dot(Up))/Height)/Depth);
                    }
                }
            }

            const double Yaw=std::atan2(Forward.Y,Forward.X),Pitch=std::asin(Forward.Z);
            const double YawRate=std::remainder(Yaw-PrevYaw,2.*Pi)*180./Pi*Hz;
            const double PitchRate=(Pitch-PrevPitch)*180./Pi*Hz;
            if(I>0)
            {
                const double Speed=(View.Rig-PrevRig).flat()/10.;
                Test.MinSpeed=std::min(Test.MinSpeed,Speed);
                Test.MaxSpeed=std::max(Test.MaxSpeed,Speed);
                Test.PeakRate=std::max(Test.PeakRate,std::abs(YawRate));
            }
            if(I>1)
            {
                const double AY=std::abs(YawRate-PrevY)*Hz,AP=std::abs(PitchRate-PrevP)*Hz;
                Test.PeakYaw=std::max(Test.PeakYaw,AY);
                Test.PeakPitch=std::max(Test.PeakPitch,AP);
                Test.RMS+=AY*AY;
            }
            PrevYaw=Yaw;PrevPitch=Pitch;PrevY=YawRate;PrevP=PitchRate;PrevRig=View.Rig;
            ++Test.Frames;
        }
    }
    Test.Occupancy/=Test.Frames;
    Test.RMS=std::sqrt(Test.RMS/(Test.Frames-4));
    std::cout<<(Old?"previous":"current")<<" side camera: "<<Test.Frames<<" steps, ground speed / route speed "
        <<Test.MinSpeed<<".."<<Test.MaxSpeed<<", clearance cm "<<Test.Clearance
        <<", peak yaw deg/s "<<Test.PeakRate<<", peak yaw/pitch acceleration deg/s2 "<<Test.PeakYaw
        <<"/"<<Test.PeakPitch<<", yaw acceleration rms "<<Test.RMS
        <<", screen margin "<<Test.Margin<<", 162cm height "<<Test.Occupancy<<std::endl;
    return Test;
}
}

int main()
{
    std::ifstream File("Content/DrivData/tryvann.csv");
    std::vector<Point> Route;
    Point P; char Sep;
    while(File>>P.X>>Sep>>P.Y>>Sep>>P.Z)Route.push_back(P*100.);
    if(Route.size()!=2796) throw std::runtime_error("missing route");
    const auto Parts=model();
    const Sweep Old=Run(true,Route,Parts),Now=Run(false,Route,Parts);
    if(!(Now.Margin>.05 && Now.Clearance>110. && Now.MinSpeed>.75 && Now.MaxSpeed<1.25))
        throw std::runtime_error("framing, road clearance or camera speed outside bounds");
    if(!(Now.PeakYaw<.5*Old.PeakYaw && Now.PeakPitch<1.e-4 && Now.RMS<.5*Old.RMS))
        throw std::runtime_error("camera movement too abrupt");
    if(!(Now.Occupancy>Old.Occupancy+.10))
        throw std::runtime_error("rider too small");
}
