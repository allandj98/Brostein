#include "../Source/DrivOslo/DrivCockpit.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <iterator>

struct Vec { double X,Y,Z; };
using Vectors=std::vector<Vec>;
double Dist(Vec A,Vec B) { return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z); }
Vec Rotate(Vec V,float A,double Pivot)
{
    const double C=std::cos(double(A)), S=std::sin(double(A));
    return {Pivot+C*(V.X-Pivot)-S*V.Y,S*(V.X-Pivot)+C*V.Y,V.Z};
}
void Test(bool Lite)
{
    const char* Path=Lite?"Content/DrivData/peloton.drv":"Content/DrivData/rider.drv";
    std::ifstream F(Path,std::ios::binary);
    assert(F);
    std::vector<unsigned char> Data((std::istreambuf_iterator<char>(F)),{});
    FDrivMotion Clip;
    assert(Clip.Open(Data.data(),Data.size()));
    FDrivCockpit Skin;
    assert(Skin.Bind(Clip));
    Vectors P(Clip.Shirt),N(Clip.Shirt);
    double MaxSlip=0,MaxChange=0,MaxMove=0,MaxNormal=0,MaxStep=0;
    Vec Previous[2]{};
    int Poses=0;
    for (float Rise:{0.f,.42f,1.f}) for (int K=0;K<24;++K)
    for (int Step=-4;Step<=4;++Step)
    {
        const float Angle=Step*.035f;
        ++Poses;
        Clip.Evaluate((K+.35)/24.,K*.752,Rise,Angle,[&](unsigned I,const auto& V)
        {
            if (I<Clip.Shirt) { P[I]={V.X,V.Y,V.Z}; N[I]={V.NX,V.NY,V.NZ}; }
        });
        const auto Base=P, Norm=N;
        Skin.Steer(Angle,P,N);
        auto Fixed=[&](unsigned I){ assert(!Dist(P[I],Base[I]) && !Dist(N[I],Norm[I])); };
        auto Rigid=[&](unsigned Begin,unsigned End,double X)
        {
            for (unsigned I=Begin;I<End;++I)
            {
                unsigned J=Clip.Index(I);
                assert(Dist(P[J],Rotate(Base[J],Angle,X))<.00001);
                assert(Dist(N[J],Rotate(Norm[J],Angle,0.))<.00001);
            }
        };
        for (unsigned I=0;I<Clip.Shirt;++I)
        {
            if (!Angle || I<Clip.Front) Fixed(I);
            assert(std::isfinite(P[I].X+P[I].Y+P[I].Z+N[I].X+N[I].Y+N[I].Z));
            MaxNormal=std::max(MaxNormal,std::abs(Dist(N[I],{})-1.));
        }
        Rigid(Lite?10260:39996,Lite?11994:46476,36.8);
        for (unsigned I=Lite?11994:46476;I<(Lite?26196:102054);++I) Fixed(Clip.Index(I));
        for (int Side=0;Side<2;++Side)
        {
            const int Fork=Lite?(Side?9240:8628):(Side?37578:36282);
            const int Cap=Lite?(Side?9456:8844):(Side?38100:36804);
            Rigid(Cap,Cap+(Lite?90:270),51.4);
            for (int J=0;J<(Lite?7:14);++J)
            {
                Rigid(Fork+6*J,Fork+6*J+1,51.4);
                const int Crown=Fork+6*J+(Lite?84:168)+2;
                Rigid(Crown,Crown+1,43.3);
            }
            const int Glove=Lite?(Side?29700:27168):(Side?116448:105510);
            const int Hood=Lite?(Side?11778:11016):(Side?44652:42504);
            const int Arm=Lite?(Side?28728:26196):(Side?112992:102054);
            const int Nring=Lite?9:18, Rows=Lite?18:32;
            Rigid(Glove-(Lite?3:4)*6*Nring,Glove+(Lite?300:2202),36.8);
            unsigned A=Clip.Index(Glove),B=Clip.Index(Hood);
            MaxSlip=std::max(MaxSlip,std::abs(Dist(Base[A],Base[B])-Dist(P[A],P[B])));
            MaxMove=std::max(MaxMove,Dist(Base[A],P[A]));
            auto Center=[&](const Vectors& V,int R)
            {
                Vec C{};
                for (int J=0;J<Nring;++J)
                {
                    const auto Q=V[Clip.Index(Arm+6*(J+Nring*std::min(R,Rows-1))+(R==Rows?2:0))];
                    C.X+=Q.X/Nring; C.Y+=Q.Y/Nring; C.Z+=Q.Z/Nring;
                }
                return C;
            };
            const int Shoulder=Lite?2:4,Elbow=Lite?11:21;
            for (int J=0;J<Nring;++J) Fixed(Clip.Index(Arm+6*(Shoulder*Nring+J)));
            const Vec Current=Center(P,Elbow);
            if (Step>-4) MaxStep=std::max(MaxStep,Dist(Previous[Side],Current));
            Previous[Side]=Current;
            for (int R:{Shoulder,Rows})
                MaxChange=std::max(MaxChange,std::abs(Dist(Center(P,R),Center(P,Elbow))-
                    Dist(Center(Base,R),Center(Base,Elbow))));
        }
    }
    std::cout<<Path<<" "<<Poses<<" poses, max glove travel "<<MaxMove
             <<" cm, grip distance error "<<MaxSlip<<" cm, limb length change "
             <<MaxChange<<" cm, max elbow step per 0.035 rad "<<MaxStep<<" cm, normal error "<<MaxNormal<<std::endl;
    assert(MaxSlip<.00001 && MaxMove>3. && MaxNormal<.00001 && MaxChange<.00001 && MaxStep<1.5);
    // Valid DRV2 with identical counts but different triangle ordering.
    auto* Faces=Data.data()+(Clip.Faces-Data.data());
    for (int J=0;J<4;++J) std::swap(Faces[J],Faces[J+4]);
    assert(Clip.Open(Data.data(),Data.size()));
    assert(!Skin.Bind(Clip));
    const auto Base=P, Norm=N;
    Skin.Steer(.14f,P,N);
    for (unsigned I=0;I<Clip.Shirt;++I) assert(!Dist(Base[I],P[I]) && !Dist(Norm[I],N[I]));
}
int main() { Test(false); Test(true); }
