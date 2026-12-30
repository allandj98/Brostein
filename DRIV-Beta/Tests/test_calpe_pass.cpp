#include "../Source/DrivOslo/CalpePass.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iostream>
struct Course {
    std::vector<FVector> Points;
    explicit Course(const std::string& Name){
        std::ifstream Input("Content/DrivData/"+Name+".csv");
        std::string Row;
        while(std::getline(Input,Row)){
            std::istringstream Read(Row);
            char Comma;
            FVector Pt;
            Read>>Pt.X>>Comma>>Pt.Y>>Comma>>Pt.Z;
            assert(!Read.fail());
            Points.push_back(Pt);
        }
        assert(Points.size()>12000);
    }
    FVector At(double S)const{
        const double H=std::clamp(S*.5,0.,double(Points.size()-1));
        const int I=std::min(int(H),int(Points.size()-2));
        return Points[I]+(Points[I+1]-Points[I])*(H-I);
    }
    bool Clear(double S)const{
        for(double D=S-9.;D<S+19.;D+=4.){
            const FVector A=At(D)-At(D-5.),B=At(D+5.)-At(D);
            const double K=2.*(A.X*B.Y-A.Y*B.X)/std::max(1.,A.Size()*B.Size()*(A+B).Size());
            if(std::abs(K)>.080)return false;
        }
        return true;
    }
};
int main(){
    using Pass=FCalpePass;
    FCalpePass R(139);
    for(int I=0;I<50;++I){
        bool Seen[Pass::TeamCount+1]={};
        for(int J=0;J<Pass::TeamCount;++J){
            int Last=R.Last, Pick=R.Draw();
            assert(1<=Pick && Pick<=Pass::TeamCount && Pick!=Last && !Seen[Pick]);
            Seen[Pick]=true;
        }
    }
    R.Reset(0.,0.);
    assert(!R.Update(5.,1000.,30000.,8.,0.,[](bool){return true;}));
    assert(R.Due>1000.);
    for(int N=0;N<2100;++N)assert(!R.Update(5.+N,1000.+8*N,30000.,8.,0.,[](bool){return false;}));
    for(const auto* Name:{"calpecosta","calpevall","calperates","torrox-competa","torrox-frigiliana","torrox-gran-vuelta"}){
        const Course Route(Name);
        const double Length=2.*(Route.Points.size()-1);
        int Starts=0,Ends=0,Minimum=1000,Passes=0,Meetings=0;
        int Seen[Pass::TeamCount+1]={};
        double Latest=0.;
        for(int Seed=0;Seed<25;++Seed){
            FCalpePass E(Seed);
            int Count=0;
            const double Dt=.2;
            double D=0.,Clock=0.,LastGap=-1000.;
            while(D<Length){
                const double Slope=(Route.At(D+9.).Z-Route.At(D-9.).Z)*100./18.;
                const double Speed=std::min(Clock*1.12,std::clamp(8.8-.81*Slope,2.,19.));
                D+=Speed*Dt;
                Clock+=Dt;
                const bool Previous=E.Team!=0;
                bool Active=E.Update(Clock,D,Length,Speed,Slope,[&](bool Opposite){
                    // Intermittent car traffic, blocked for 9 of every 25 s.
                    return (D<100. || std::fmod(Clock,25.)>9.) && (Opposite || Route.Clear(D));
                });
                if(!Active){Ends+=Previous;continue;}
                if(!Previous){
                    ++Starts;++Count;++Seen[E.Team];
                    assert(E.Opposite?E.Ahead(0)>146.:E.Ahead(0)<-8.);
                    if(Count==1)assert(!E.Opposite);
                }
                if(Previous && LastGap<0. && E.Ahead(0)>=0.){
                    ++Passes;
                    if(Count==1){Latest=std::max(Latest,Clock);assert(Clock<18.);}
                }
                if(Previous && LastGap>0. && E.Ahead(0)<=0. && E.Opposite)++Meetings;
                LastGap=E.Ahead(0);
                const double Before=E.Leader;
                E.Update(Clock,D,Length,Speed,Slope,[](bool){return false;});
                assert(E.Leader==Before);
                for(int K=0;K<6;K+=2){
                    assert(std::abs(E.Ahead(K)-E.Ahead(K+1))<.27);
                    assert((E.Lane(K+1)-E.Lane(K))*E.Sign()>.98);
                    for(int J=K;J<=K+1;++J){
                        assert(std::abs(E.Lane(J))<2.);
                        assert(!E.Opposite || E.Lane(J)<-.75);
                        if(std::abs(E.Ahead(J))<2.)assert(E.Lane(J)<.30);
                    }
                    if(K>=2)assert((E.Ahead(K-2)-E.Ahead(K))*E.Sign()>2.48);
                }
            }
            Minimum=std::min(Minimum,Count);
        }
        assert(Minimum>=12 && Starts==Ends && Passes>=25 && Meetings>=25 && Latest>0.);
        for(int J=1;J<=Pass::TeamCount;++J)assert(Seen[J]>0);
        std::cout<<Name<<" runs=25 min="<<Minimum<<" passes="<<Passes<<" meetings="<<Meetings<<" latest first="<<Latest<<" s\n";
    }
}
