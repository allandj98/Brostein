#pragma once
#include "ProceduralMeshComponent.h"

// Local coordinates in centimetres. Shared by roadside figures and the vehicles.
namespace DrivStreetArt
{
using V=FVector;
using C=FColor;
struct Shape
{
    TArray<V> P,N;
    TArray<C> Paint;
    TArray<int32> Id;
    void Quad(V A,V B,V D,V E,V Out,C Col)
    {
        V Normal=V::CrossProduct(D-A,B-A).GetSafeNormal();
        if(V::DotProduct(Normal,Out)<0.) { Swap(B,E); Normal=-Normal; }
        const int32 I=P.Num();
        for(V Q:{A,B,D,E}) { P.Add(Q); N.Add(Normal); Paint.Add(Col); }
        for(int32 K:{0,1,2,0,2,3}) Id.Add(K+I);
    }
    void Tube(V A,V B,double R,double S,C Col,int32 Sides=12)
    {
        const V Axis=(B-A).GetSafeNormal();
        V U,W;
        Axis.FindBestAxisVectors(U,W);
        V Prev=U;
        for(int32 J=1;J<=Sides;++J)
        {
            const double T=UE_TWO_PI*J/Sides;
            const V Next=U*std::cos(T)+W*std::sin(T);
            Quad(A+Prev*R,B+Prev*S,B+Next*S,A+Next*R,Prev+Next,Col);
            Quad(A+Prev*R,A+Next*R,A,A,-Axis,Col);
            Quad(B+Prev*S,B+Next*S,B,B, Axis,Col);
            Prev=Next;
        }
    }
    void Oval(V Mid,V Size,C Col,int32 Sides=14)
    {
        auto Point=[&](double A,double B)
        {
            return Mid+V(std::cos(A)*std::cos(B)*Size.X,
                         std::cos(A)*std::sin(B)*Size.Y,std::sin(A)*Size.Z);
        };
        for(int32 I=0;I<8;++I)
        for(int32 J=0;J<Sides;++J)
        {
            const double A=UE_PI*(I*.125-.5),B=UE_TWO_PI*J/Sides;
            const double X=A+UE_PI/8.,Y=B+UE_TWO_PI/Sides;
            const V U=Point(A,B),W=Point(X,B),Q=Point(X,Y),R=Point(A,Y);
            const int32 Start=P.Num();
            Quad(U,W,Q,R,(U+W+Q+R)*.25-Mid,Col);
            for(int32 K=Start;K<Start+4;++K)
            {
                const V D=P[K]-Mid;
                N[K]=V(D.X/(Size.X*Size.X),D.Y/(Size.Y*Size.Y),D.Z/(Size.Z*Size.Z)).GetSafeNormal();
            }
        }
    }
    void Submit(UProceduralMeshComponent* M,int32 Part=0)
    {
        M->CreateMeshSection(Part,P,Id,N,{},Paint,{},false);
    }
};
}
