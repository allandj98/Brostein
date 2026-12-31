// Local two-sided footway beside the arena. Constructed from the road mesh in cm.
static void Try50Verge(FWorld& W){
    if(W.Length<5500.)return;
    FBatch& B=W.Batch;
    for(double D=2460.;D<2912.;D+=2.){
        const double S=D-W.Start;
        const auto Edge=[&](double T,double Y,double H){
            const double F=FMath::Min(Ease((T+W.Start-2460.)/6.),Ease((2912.-T-W.Start)/6.));
            // Flush kerbs at the two actual access roads on the arena side.
            const double D0=T+W.Start;
            const double Cut=FMath::Min(Ease((std::abs(D0-2666.)-5.)/2.),Ease((std::abs(D0-2851.)-4.)/2.));
            return W.Ground(T,-Y)+Up*(1.6+H*F*(H<0.?1.:Cut));
        };
        const double K=GroundPatch(.35*D,.08*D);
        const FColor Face=Paint(0x85827a,.88+.17*K),Top=Paint(0xb8b9b2,.91+.14*K);
        const FVector A=Edge(S,3.38,-5.),P=Edge(S,3.38,11.),Q=Edge(S,3.56,12.),R=Edge(S,5.59,11.),E=Edge(S,5.59,-6.);
        const FVector F=Edge(S+2.,3.38,-5.),T=Edge(S+2.,3.38,11.),U=Edge(S+2.,3.56,12.),V=Edge(S+2.,5.59,11.),G=Edge(S+2.,5.59,-6.);
        B.Quad(A,P,T,F,Face); B.Quad(P,Q,U,T,Top);
        B.Quad(Q,R,V,U,Paint(0x656564,.966+.075*K)); B.Quad(R,E,G,V,Face);
        B.Quad(P+Up*.24,Q+Up*.24,Q+Up*.24+W.ForwardAt(S)*1.9,P+Up*.24+W.ForwardAt(S)*1.9,Shade(Face,.39));
        if(int(D)%36==0 && (D<2800. || D>2920.)){
            const FVector X=W.ForwardAt(S),Y=W.Right(S);
            const FVector Seat=W.Ground(S,-3.185)+Up*.89;
            B.Box(Seat,FVector(54.,30.,.6),Paint(0x333638),X);
            for(int J=-4;J<=4;++J)B.Box(Seat+X*(5.43*J)+Up*.56,FVector(1.7,29.,.72),Paint(0x64625b),X);
            B.Box(Seat+Y*13.+Up*.7,FVector(53.,1.6,.8),Face,X);
        }
    }
    for(int32 K=-3;K<=3;++K){
        const double Y=.91*K;
        const double T=2129.-W.Start;
        B.Quad(W.Ground(T,Y-.236)+Up*.83,W.Ground(T+3.8,Y-.236)+Up*.83,
               W.Ground(T+3.8,Y+.236)+Up*.83,W.Ground(T,Y+.236)+Up*.83,Paint(0xe1dfd2,.946+.036*std::sin(2.*K)));
    }

    // Inferred from 10 m DEM drops, not a measured asset inventory.
    for(const auto& Span:{FVector2D(2964.,3088.),FVector2D(3220.,3286.),
                          FVector2D(3326.,3350.),FVector2D(3400.,3456.),
                          FVector2D(3468.,3684.),FVector2D(3752.,4142.)}){
        const double Y=Span.X<3460.?5.93:4.04;
        auto Place=[&](double D){
            return W.Ground(D-W.Start,Y)+Up*(79.*Ease(FMath::Min(D-Span.X,Span.Y-D)/7.)-8.);
        };
        for(double D=Span.X;D<Span.Y;D+=2.){
            if(FDrivJunctions::Clearance(D+1.,1.)<2.)continue;
            const FVector N=W.Right(D-W.Start),M=W.Right(D+2.-W.Start);
            const FVector X=W.ForwardAt(D-W.Start),P=Place(D),Q=Place(D+2.);
            constexpr double Fold[]={3.,-3.,-4.,1.,-4.,-3.,3.};
            for(int J=0;J<6;++J){
                const FVector Z=Up*(5.*J-15.);
                const FVector A=P+N*Fold[J]+Z, C=Q+M*Fold[J]+Z;
                const FVector E=P+N*Fold[J+1]+Z+Up*5.,F=Q+M*Fold[J+1]+Z+Up*5.;
                B.Quad(A,C,F,E,Paint(0x9c9e99,.82+.12*(J%3)));
                B.Quad(A,E,F,C,Paint(0x818581));
            }
            if(int(D-Span.X)%4==0){
                B.Box(P+N*6.-Up*46.,FVector(11.,8.,110.),Paint(0x747973),X);
                B.Pole(P-N*4.,P-N*6.,2.4,1.9,Paint(0x484a46),6,true);
                if(int(D-Span.X)%16==8){
                    B.Box(P+Up*19.,FVector(4.,10.,16.),Paint(0x353636),X);
                    B.Box(P+Up*21.-X*2.2,FVector(1.,7.,7.),Paint(0xe4e0ce),X);
                }
            }
        }
    }

}
