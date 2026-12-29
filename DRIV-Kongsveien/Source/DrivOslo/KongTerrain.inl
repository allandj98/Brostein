// The 5 m ground mesh is lowered under the carriageway. Tie each verge
// to the actual two triangles in that grid, including the steep descent.
struct FCityTerrain
{
    TArray<float> Z;
    TArray<int32> C;
    double Height(const FVector& P,FColor& Surface) const
    {
        const double X=FMath::Clamp((65000.-P.X)/500.,0.,740.);
        const double Y=FMath::Clamp((54000.+P.Y)/500.,0.,600.);
        const int32 I=FMath::Min(int32(X),739),J=FMath::Min(int32(Y),599),A=601*I+J;
        const double U=X-I,V=Y-J;
        Surface=Paint(C[A+(U>.5?601:0)+(V>.5?1:0)]);
        return 100.*(Z[A]*(1.-FMath::Max(U,V))+Z[A+602]*FMath::Min(U,V)+
                     (U>V?Z[A+601]:Z[A+1])*std::abs(U-V));
    }

    void Apron(FBatch& G,FDrivLots& Lots,FVector A,FVector B,FVector U,FVector V,
               double S,int32 Sign,bool Walk,bool Plant) const
    {
        const FVector Along=B-A;
        if(Along.SizeSquared2D()<6400. || FVector::DotProduct(Along,B+V*300.-A-U*300.)<3000.)return;
        const int32 Base=G.Points.Num();
        FVector Roots[2];
        bool Meadow=true;
        for(int32 K=0;K<2;++K){
            const FVector Start=K?B:A,Across=K?V:U;
            const double T=S+2.*K;
            const double Light=.51+.23*std::cos(.076*T+Sign)+.16*std::sin(T*.53)+.095*std::sin(1.78*T);
            FVector End=Start+Across*(307.+44.*std::sin(T*.31));
            FColor Earth;
            End.Z=Height(End,Earth)-5.;
            const bool Green=Earth.G>Earth.R+7;
            Meadow&=Green;
            FVector Lip=Start+Across*(Walk?47.:68.);
            Lip.Z-=Walk?9.:4.;
            FVector Slope=Lip+(End-Lip)*.43;
            FColor Mid;
            Slope.Z=FMath::Max(Height(Slope,Mid)+1.,Slope.Z+6.*Light);
            Roots[K]=Lip;
            const FColor Grass=Mix(Paint(0x465d32),Paint(0x98a750),Light);
            const FColor Apron=Green?Grass:Mix(Earth,Paint(0x938a7c),.31);
            const FColor Shoulder=Green?Mix(Paint(0x71614a),Grass,.29):Shade(Apron,.83);
            const FVector N=FVector::CrossProduct(Along,Slope-Start).GetSafeNormal()*Sign;
            G.Vertex(Start,Up,Shade(Shoulder,.74));
            G.Vertex(Lip,(Up+N).GetSafeNormal(),Shade(Apron,.83));
            G.Vertex(Slope,N,Mix(Apron,Mid,.22));
            G.Vertex(End,Up,Earth);
        }
        const int32 L=Base+(Sign<0?4:0),R=Base+(Sign<0?0:4);
        for(int32 J=0;J<3;++J){
            G.Face(L+J,R+J,R+J+1);G.Face(L+J,R+J+1,L+J+1);
        }
        if(!Meadow || !Plant || S<1550. || S>7330. || (S>2190. && S<2320.))return;
        const FVector P=(Roots[0]+Roots[1])*.5;
        Lots.Verge.push_back({P.X,P.Y,P.Z,std::atan2(Along.Y,Along.X),S,Walk});
    }
};
