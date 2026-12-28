static void OsloRoad(const TArray<FVector>& Path, FBatch& B,UProceduralMeshComponent* Mesh,UMaterialInterface* Mat,bool bGravel)
{
    using namespace Oslo;
    const FColor White=Paint(0xe4e3d7),Edge=Paint(0xbab6ad),Zinc=Paint(0x899499),Iron=Paint(0x37414a);
    const FVector Nisse(-62581.8,95674.8,1330.);
    B.Pole(Nisse-Up*625.,Nisse,921.,921.,Edge,64,true);
    B.Pole(Nisse+Up,Nisse+Up*13.,882.,881.,Paint(0x719049),64,true);
    B.Pole(Nisse+Up*10.,Nisse+Up*42.,233.,218.,Paint(0x41444a),48,true);
    B.Pole(Nisse+Up*41.,Nisse+Up*49.,219.,219.,Paint(0xbcb6ac),48,true);
    for(int32 K=0;K<72;++K)
    {
        const FVector X=Radial(K*Turn/72.),Y=Radial((K+1)*Turn/72.);
        B.Quad(Nisse+X*905.-Up*49.,Nisse+X*1890.-Up*49.,Nisse+Y*1890.-Up*49.,Nisse+Y*905.-Up*49.,Paint(0x48494e));
        B.Quad(Nisse+X*1890.-Up*49.,Nisse+X*2300.-Up*115.,Nisse+Y*2300.-Up*115.,Nisse+Y*1890.-Up*49.,Paint(0x48494e));
        B.Box(Nisse+X*900.,FVector(38.,77.,17.),Edge,X);
        if(K%3==0)B.Pole(Nisse+X*694.+Up*10.,Nisse+X*694.+Up*53.,90.,68.,Paint(K%2?0x647731:0x4e6d36),8,true);
    }
    TArray<FVector> Across;
    for(int32 K=0;K<Path.Num();++K)
    {
        const FVector U=Path[K+1<Path.Num()?K+1:1]-Path[K?K-1:Path.Num()-2];
        Across.Add(FVector::CrossProduct(Up,U).GetSafeNormal());
    }
    const auto Point=[&](int32 I,double Offset,double Lift=0.)
    {
        return Path[I]+Across[I]*Offset+Up*(Lift-2.8*FMath::Square(Offset/335.));
    };
    FRandomStream Rng(1781);
    for(int32 I=0;I<Path.Num()-1;++I)
    {
        const double S=I*2.;
        const bool Shared=S>=7484. && S<7936.;
        if(Shared)continue;
        const bool LoopSide=FVector::Dist2D(Path[I],Nisse)<3000.;
        const bool Red=S>=Circle+11. && S<School+4.;
        const bool Upper=(S>=2384. && S<3602.) || (S>=3704. && S<3872.);
        const bool Bridge=S>=Circle+65. && S<School-14.;
        const bool Ridge=Bridge || (S>School+82. && S<Summit+55.);
        const bool Mid=S>Top && S<Plain-220.;
        const bool Plaza=S<315.;
        const bool ReturnCity=S>Return-375.;
        const bool Tight=FVector::Dist(Across[I],Across[I+1])>.275;
        const double Left=Red?-268.:Upper?-390.:Mid?-265.:-335.;
        const double Right=Red?252.:Upper?475.:Mid?265.:(S>School && S<3874.)?408.:335.;
        auto Strip=[&](double A,double Z,double B0,double H0,FColor C)
        {
            B.Quad(Point(I,A,Z),Point(I+1,A,Z),Point(I+1,B0,H0),Point(I,B0,H0),C);
        };
        const double Vary=.975+.024*std::sin(.029*S)+.009*Rng.FRand();
        FColor Tar=Paint(Red?0x464751:0x45474b,Vary); Tar.A=250;
        FColor Cycle=Paint(Red?0x963e38:0x92433b,Vary); Cycle.A=250;
        if(bGravel)
        {
            Tar=Paint(0xad9272,Vary+.023*std::sin(1.73*S));
            Tar.A=250;
            Cycle=Tar;
        }
        const double Band=Red?52.:Upper?305.:Right;
        Strip(Left,0.,0.,0.,Tar);
        Strip(0.,0.,Band,0.,Tar);
        if(LoopSide || Tight)
        {
            Strip(Left-88.,-67.,Left,.1,Tar);
            Strip(Right,0.,Right+88.,-67.,Tar);
        }
        if(Red || Upper)
        {
            Strip(Band,0.,Right,0.,Cycle);
            if(!bGravel)Strip(Band-6.,1.4,Band+6.,1.4,White);
        }
        if(!bGravel && Red && S>Circle+32. && S<School-11. && I%39==9)
        {
            const FVector Axis=(Path[I+1]-Path[I-1])*.0025;
            for(int32 K:{-1,1})
            {
                const FVector O=Point(I,K==1?152.:-110.,2.8);
                auto Ink=[&](double X,double Y,double X1,double Y1,double W=7.)
                {
                    const FVector A=O+(Axis*X+Across[I]*Y)*K,C=O+(Axis*X1+Across[I]*Y1)*K;
                    const FVector T=FVector::CrossProduct(Up,C-A).GetSafeNormal()*(W*.5);
                    B.Quad(A-T,C-T,C+T,A+T,White);
                };
                for(int32 J=0;J<18;++J)
                {
                    const double A=Turn*J/18.,C=Turn*(J+1)/18.;
                    for(double Y:{-33.,33.})Ink(-21.+31.*std::cos(A),Y+17.*std::sin(A),-21.+31.*std::cos(C),Y+17.*std::sin(C),5.6);
                }
                Ink(-21.,-33.,-21.,0.);Ink(-21.,0.,24.,-13.);Ink(24.,-13.,-21.,-33.);
                Ink(24.,-13.,26.,21.); Ink(-21.,33.,43.,18.);Ink(43.,18.,43.,31.);
                Ink(24.,-13.,39.,-17.); Ink(39.,-25.,39.,-10.);
                if(K<0)for(double X:{96.,133.})
                {
                    Ink(X-21.,-53.,X,0.,11.);Ink(X,0.,X-21.,53.,11.);
                }
            }
        }
        if(!bGravel && !LoopSide && !Mid && !Plaza && !Tight)
        {
            if(!Red && I%6<3)Strip(-5.,1.4,5.,1.4,Paint(0xeac24e));
            if(!Red && !Upper)Strip(Right-37.,1.5,Right-27.,1.5,White);
            Strip(Left+17.,1.6,Left+27.,1.6,White);
        }
        if(!LoopSide && !Tight)
        {
            for(int32 Sign=-1;Sign<=1;Sign+=2)
            {
                const double R=Sign==1?Right:Left;
                const bool Walk=(!Upper && !Mid && !Ridge) || (Red && Sign==1);
                const double W=Walk?(Red?210.:Plaza?145.:184.):47.;
                const double TopZ=Walk?16.:1.;
                Strip(R,-62.,R,TopZ,Paint(0x888584));
                Strip(R,TopZ,R+Sign*19.,TopZ+1.,Edge);
                Strip(R+Sign*19.,TopZ+1.,R+Sign*W,TopZ+6.,Paint(Walk?Plaza?0xb7b4a8:0x999694:0x646362,.98+.04*Rng.FRand()));
                Strip(R+Sign*W,TopZ+6.,R+Sign*W,-260.,Paint(0x827d74));
                if(Walk && I%2==1)
                {
                    const FVector P=Point(I,R+Sign*19.,TopZ+2.);
                    const FVector Q=Point(I,R+Sign*W,TopZ+7.);
                    B.Pole(P,Q,.66,.66,Paint(0x716f6a),3);
                }
            }
        }
        if(Ridge && !Tight)
        {
            const double Y=Red?457.:Right+36.;
            const FVector A=Point(I,Y,0.),C=Point(I+1,Y,0.);
            const double H=Red?139.:93.;
            B.Pole(A-Up*10.,A+Up*H,5.3,4.4,Iron,5);
            for(double Level:{H,H-37.,H-68.})B.Pole(A+Up*Level,C+Up*Level,3.5,3.5,Zinc,5);
            if(Red)
            {
                for(int32 K=1;K<6;++K)
                {
                    FVector M=A+(C-A)*(K/6.);
                    B.Pole(M+Up*16.,M+Up*H,1.8,1.8,Iron,4);
                }
            }
            if(I%12==1)B.Box(A+Up*(H-15.),FVector(11,11,17),White);
            if(Red && I%10==2)
            {
                const FVector Marker=Point(I,Left-17.,0.);
                B.Pole(Marker,Marker+Up*68.,5.,4.,White,6);
                B.Pole(Marker+Up*67.,Marker+Up*103.,4.,4.,Paint(0xe6b421),6,true);
                B.Pole(Marker+Up*83.,Marker+Up*91.,4.25,4.25,Iron,6);
            }
        }
        if (I%16==3 && !LoopSide && !Plaza && !Tight && !Mid)
        {
            const int32 Side=Red?1:(I%32==3?-1:1);
            const double EdgeY=Side>0?Right:Left;
            const double Shift=Red?421.:EdgeY+Side*(Upper?34.:83.);
            const FVector P=Point(I,Shift,-8.), In=-Side*Across[I];
            const FVector Q=P+Up*702.;
            B.Pole(P-Up*82.,P+Up*60.,13.,11.,Iron,7);
            B.Pole(P+Up*45.,Q,8.4,4.1,Iron,7);
            B.Pole(Q,Q+In*126.+Up*42.,4.4,3.,Zinc,6);
            B.Box(Q+In*143.+Up*42.,FVector(87.,31.,11.),Iron,In);
            B.Box(Q+In*143.+Up*35.,FVector(76.,26.,4.),White,In);
        }
        if(!Tight && (I%111==36 || S==Gate || S==Summit) && !LoopSide)
        {
            const FVector U=(Path[I+1]-Path[I]).GetSafeNormal2D();
            if (S==Gate || S==Summit)
            {
                for(int32 K=0;K<20;++K)
                {
                    const FVector Q=Point(I,Left+(K+.5)*(Right-Left)/20.,2.5);
                    B.Box(Q,FVector(23.,(Right-Left)/20.,.65),K%2?White:Iron,U);
                }
            }
            else if((S<Circle || S>Top) && !Mid && !Ridge)
            {
                for(int32 K=-5;K<=5;++K)B.Box(Point(I,K*54.,1.6),FVector(185.,29.,.8),White,U);
            }
        }
        if (ReturnCity && I%9==4)
        {
            const FVector P=Point(I,-423.,-23.);
            B.Box(P+Up*47.,FVector(64.,61.,97.),Paint(0x465766));
            B.Box(P+Up*97.,FVector(69.,65.,7.),Paint(0x252f35));
        }
        if(B.Points.Num()>85000)CommitCity(B,Mesh,Mat,0,true);
    }
    CommitCity(B,Mesh,Mat,0,true);
}
