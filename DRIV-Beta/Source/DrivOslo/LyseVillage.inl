void Pine(FVector A,double H)
{
    const double W=H*(.125+.099*R()),Gap=Turn*R();
    B.Pole(A-Up*340.,A+Up*(H*.79),H*.026,H*.007,Paint(0x553c29),4);
    const FColor Base=Mix(Paint(0x153e35),Paint(0x507040),R());
    for(int32 L=0;L<4;++L)
    {
        const double Radius=W*(1.-.18*L);
        const FVector O=A+Up*(H*(.14+.173*L));
        const FVector Cap=O+Up*(H*(.55-.064*L));
        const int32 Id=B.Points.Num();
        for(int32 I=0;I<10;++I)
        {
            const FVector U=Radial(Gap+.6*L+Turn*I/10.);
            const FVector Offset=U*(Radius*((I%2?.62:.94)+.13*R()));
            const FVector Root=O+Offset-Up*(H*(.11*R()+(I%2?0.:.036)));
            B.Vertex(Root,(U+Up*.31).GetSafeNormal(),Shade(Base,.62+.25*R()+.073*L));
        }
        const int32 Tip=B.Vertex(Cap,Up,Shade(Base,1.04+.106*L));
        for(int32 I=0;I<10;++I)B.Face(Id+I,Id+(I+1)%10,Tip);
    }
}

void Flag(FVector A,FVector X)
{
    B.Pole(A-Up*280.,A+Up*930.,9.,4.,Paint(0xeae7d7),6,true);
    const FVector Y=FVector::CrossProduct(Up,X);
    const auto Fabric=[&](double U,double V)
    {
        return A+Up*(928.-V*10.-8.*std::sin(U*.17))+X*(10.*U)+Y*(.94*U*std::sin(.56*U+.05*V));
    };
    static constexpr double Cols[]={0.,2.,4.,6.,7.,9.,10.,12.,14.,16.,18.,20.,22.};
    static constexpr double Rows[]={0.,6.,7.,9.,10.,16.};
    for(int32 I=0;I<12;++I)
    for(int32 J=0;J<5;++J)
    {
        const FColor Color=Paint(I==4||J==2?0x0c2349:((I>=3&&I<=5)||(J>0&&J<4))?0xf4f3ec:0xcf1636);
        const FVector U=Fabric(Cols[I],Rows[J]),V=Fabric(Cols[I+1],Rows[J]);
        const FVector W=Fabric(Cols[I+1],Rows[J+1]),Z=Fabric(Cols[I],Rows[J+1]);
        B.Quad(U,V,W,Z,Color);B.Quad(Z,W,V,U,Color);
    }
}

void Cabin(const FVector& Origin,FVector X,bool Lodge)
{
    const FVector Y=FVector::CrossProduct(Up,X);
    const double L=Lodge?1120.:412.+250.*R(),W=Lodge?540.:290.+113.*R();
    const double H=Lodge?510.:279.+125.*R(),Peak=H+.56*W;
    const uint32 Wood[]={0xa53926,0x922b24,0xdfd6bc,0x694334,0xcc9742};
    const FColor Trim=Paint(0xe8e2d2), RoofColor=Paint(Lodge?0x293546:0x3c4245);
    const FColor Wall=Lodge?Paint(0x613b2c):Paint(Wood[Seed.RandRange(0,4)]);
    const auto Q=[&](double U,double V,double Z){return Origin+X*U+Y*V+Up*Z;};
    const auto Box=[&](double U,double V,double Z,double DX,double DY,double DZ,FColor C)
        {B.Box(Q(U,V,Z),FVector(DX,DY,DZ),C,X);};
    Box(0.,0.,-391.,2.*L-15.,2.*W-15.,864.,Paint(0x6b655d));
    Box(0.,0.,H*.5+20.,2.*L,2.*W,H-40.,Wall);
    Box(L*.53,-W*.18,Peak-50.,75.,66.,285.,Paint(0x60453c));
    for(int32 S:{-1,1})
    {
        B.Tri(Q(S*L,-S*W,H),Q(S*L,S*W,H),Q(S*L,0.,Peak),Wall);
        const FVector A=Q(-L-51.,0.,Peak),D=Q(L+51.,0.,Peak);
        const FVector C=Q(L+51.,S*(W+47.),H-26.),E=Q(-L-51.,S*(W+47.),H-26.);
        if(S>0)B.Quad(A,D,C,E,RoofColor);else B.Quad(E,C,D,A,RoofColor);
        Box(0.,S*(W+45.),H-32.,2.*L+104.,12.,16.,Trim);
        for(int32 T:{-1,1})
        {
            Box(L*T,S*W,H*.5+15.,19.,19.,H-20.,Trim);
            B.Pole(Q(T*(L+51.),0.,Peak),Q(T*(L+51.),S*(W+47.),H-26.),11.,11.,Trim,4);
        }
        int32 Count=Lodge?7:3;
        for(int32 I=0;I<Count;++I)
        {
            const double U=L*(I*2.+1.-Count)/Count;
            const double Z=H*.55;
            const double Frame=Lodge?252.:122.;
            Box(U,S*(W+3.),Z,Frame+23.,7.,H*.49+21.,Trim);
            Box(U,S*(W+8.),Z,Frame,6.,H*.49,Paint(I%2?0x365063:0x273c4b));
            Box(U,S*(W+12.),Z,6.,5.,H*.49,Trim);
            Box(U,S*(W+12.),Z+23.,Frame,5.,6.,Trim);
        }
    }
}

void Sign(int32 I,bool Reverse)
{
    if(I>=P.Num()||I<0)return;
    const double S=Reverse?-1.:1.;
    const FVector X=Axis(I)*S,Y=Across[I]*S,A=At(I,S*4.74,1.96);
    const FColor Ink=Paint(0x172329);
    for(int32 J:{-1,1})B.Pole(A+X*10.+Y*(J*78.)-Up*375.,A+X*10.+Y*(J*78.),6.,6.,Paint(0x717c81),5);
    B.Box(A,FVector(5.,258.,69.),Ink,X);
    B.Box(A-X*3.,FVector(1.5,252.,63.),Paint(0xffcc43),X);
    // Compact stroke lettering on the direction panels.
    const char* Word=Reverse?"LYSEBOTN":"SIRDAL";
    const int32 Count=Reverse?8:6;
    for(int32 J=0;J<Count;++J)
    {
        const auto Stroke=[&](double U,double V,double T,double W)
        {
            const FVector O=A-X*4.4+Y*(26.*(J-.5*(Count-1)));
            const FVector F=O+Y*U+Up*V,G=O+Y*T+Up*W;
            const FVector Side=FVector::CrossProduct(X,(G-F).GetSafeNormal())*2.34;
            const FVector Cap=(G-F).GetSafeNormal()*2.2;
            B.Quad(F-Cap+Side,G+Cap+Side,G+Cap-Side,F-Cap-Side,Ink);
        };
        const char Ch=Word[J];
        if(Ch=='L'||Ch=='E'||Ch=='B'||Ch=='O'||Ch=='N'||Ch=='R'||Ch=='D')Stroke(-8,-15,-8,15);
        if(Ch=='O'||Ch=='N')Stroke(8,-15,8,15);
        if(Ch=='O'||Ch=='B'||Ch=='E'||Ch=='S'||Ch=='R'||Ch=='D'||Ch=='T')Stroke(-8,15,8,15);
        if(Ch=='S'||Ch=='B'||Ch=='E'||Ch=='R'||Ch=='A')Stroke(-7,0,7,0);
        if(Ch=='L'||Ch=='E'||Ch=='B'||Ch=='S'||Ch=='D'||Ch=='O')Stroke(-8,-15,8,-15);
        if(Ch=='T'||Ch=='I')Stroke(0,-15,0,15);
        if(Ch=='B'||Ch=='D'||Ch=='R')Stroke(8,0,8,15);
        if(Ch=='B'||Ch=='D'||Ch=='S')Stroke(8,-15,8,0);
        if(Ch=='S')Stroke(-8,0,-8,15);
        if(Ch=='R')Stroke(0,0,8,-15);
        if(Ch=='N')Stroke(-8,15,8,-15);
        if(Ch=='A'){Stroke(-9,-15,0,15);Stroke(0,15,9,-15);}
        if(Ch=='Y'){Stroke(-8,15,0,0);Stroke(8,15,0,0);Stroke(0,0,0,-15);}
    }
}

void Harbour()
{
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector;
    const auto Q=[](double U,double V,double Z){return FVector(U*100.,V*100.,Z*100.);};
    const FColor Concrete=Paint(0x8a8f8d), Slate=Paint(0x333d43), Ivory=Paint(0xdedfd4);
    B.Box(Q(-67.,-8.,-1.75),FVector(11700.,1590.,652.),Concrete);
    B.Box(Q(-67.,-8.,1.48),FVector(11700.,1600.,19.),Slate);
    for(int32 I=0;I<11;++I)
    {
        const double U=-122.+8.*I;
        B.Box(Q(U,-16.1,.62),FVector(87.,56.,234.),Paint(0x242831));
        B.Pole(Q(U,-15.,1.6),Q(U,-15.,2.1),18.,18.,Paint(0x493d38),8,true);
        B.Box(Q(U,-15.,2.1),FVector(59.,28.,9.),Paint(0xd19543));
        if(I%3==0)
        {
            B.Pole(Q(U,-1.,1.56),Q(U,-1.,8.5),10.,5.,Slate,6);
            B.Box(Q(U,-1.41,8.55),FVector(32.,118.,14.),Ivory);
        }
    }
    // Short double-ended fjord ferry with a walk-around deck, continuous
    // bridge glazing, twin funnels, guard rails and a white mast.
    const FVector Mid=Q(-101.,-23.,0.);
    const auto Block=[&](double U,double V,double Z,double L,double W,double H,FColor Tint)
    {
        B.Box(Mid+Q(U,V,Z),Q(L,W,H),Tint);
    };
    Block(0.,0.,.13,49.,11.,2.53,Paint(0x19344a));
    Block(0.,0.,1.25,50.,11.48,.42,Paint(0xc24e32));
    Block(0.,0.,1.71,50.,11.58,.59,Ivory);
    Block(2.,0.,3.7,27.,9.66,3.4,Ivory);
    Block(2.,0.,5.48,28.,11.3,.42,Ivory);
    Block(5.,0.,6.3,12.,9.3,1.41,Ivory);
    Block(5.,0.,7.55,12.,9.4,1.35,Paint(0x1a3a50));
    Block(5.,0.,8.35,13.2,10.1,.4,Ivory);
    for(int32 S:{-1,1})
    {
        for(int32 I=-5;I<=5;++I)
        {
            Block(2.+I*2.39,4.85*S,4.,1.99,.08,1.38,Paint(0x244960));
            Block(5.+I*1.14,4.74*S,7.55,.089,.1,1.35,Ivory);
        }
        for(int32 I=-15;I<=15;++I)Block(I*1.58,5.66*S,2.53,.065,.065,1.12,Ivory);
        Block(0.,5.66*S,3.09,48.,.073,.073,Ivory);
        Block(-6.,S*3.2,7.,2.85,1.43,3.,Paint(0xa83224));
        Block(-6.,S*3.2,8.5,2.85,1.43,.77,Slate);
    }
    B.Pole(Mid+X*570.+Up*850.,Mid+X*570.+Up*1380.,14.,6.,Ivory,6);
    B.Pole(Mid+X*570.+Up*1170.-Y*183.,Mid+X*570.+Up*1170.+Y*183.,7.,7.,Ivory,5);
    Flag(Q(-35.,-1.7,1.61),Y);
}

void Village(int32 First,int32 End)
{
    if(First==0){Sign(14,false);Harbour();}
    if(End==P.Num()-1)Sign(End-17,true);
    for(int32 I=First;I<End;++I)
    {
        if(Tunnel(I))continue;
        Verge(I);
        const bool Hamlet=I<215||I>P.Num()-265;
        if(I==7||I==39||I==3740||I==3765||I==P.Num()-12)Flag(At(I,-5.28,-.32),Axis(I));
        if((Hamlet&&I%19==6)||I==3750||(!Hamlet&&I>4210&&I%277==0))
        {
            const double S=I==3750?-1.:I%2?-1.:1.;
            FVector A=At(I,S*(13.+4.*R()));
            const FNear N=Near(A.X*.01,A.Y*.01);
            if(N.D2>122.)
            {
                A.Z=FMath::Clamp(Height(A.X*.01,A.Y*.01,N)*100.,A.Z-179.,A.Z+150.);
                Cabin(A,Axis(I),I==3750);
            }
        }
        if(I%3==1 && (P[I].Z<648.||Hamlet||I>P.Num()-920))
        {
            for(int32 J=0;J<(Hamlet?2:4);++J)
            {
                const double S=R()>.5?-1.:1.;
                FVector A=At(I,S*(7.+77.*R()*R()))*.01;
                FNear N;
                if(!Node(A,N)||A.Z<.6||A.Z>750.)continue;
                const double H=467.+877.*R();
                const double Limit=FMath::Min(H*.46,(std::sqrt(N.D2)-3.95)*94.);
                const int32 Model=(A.Z<480.&&R()<.4)?2:Seed.RandRange(0,1);
                if(!Trees[Model].Place(A*100.,H,Limit,Turn*R(),.081))Pine(A*100.,H);
            }
        }
        if(!(I%5))
        {
            const double S=R()>.5?-1.:1., Size=22.+R()*83.;
            const FVector A=At(I,S*(3.87+.011*Size),-.26);
            if(Near(A.X*.01,A.Y*.01).D2>FMath::Square(3.26+.012*Size)&&
               !Rocks[I%2].Place(A,Size*.78,Size,R()*Turn,.17))
                DrivStone(B,A,Size,Size*.76,R()*Turn,6,Paint(0x808078,.74+.48*R()));
        }
        const double S=R()>.5?-1.:1.;
        const FVector A=At(I,S*(3.82+.53*R()),-.20);
        const FColor Tint=Mix(Paint(0x526838),Paint(0xcdb458),R());
        for(int32 J=0;J<4;++J)
        {
            const FVector Blade=Radial(R()*Turn);
            const FVector Tip=A+Blade*(8.+9.*R())+Up*(14.+38.*R());
            B.Tri(A-Blade*8.,A+Blade*8.,Tip,Tint);
        }
    }
}
