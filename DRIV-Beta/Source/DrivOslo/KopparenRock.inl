// Included in DrivScenery::Fosen. The cuts and talus are an interpretation
// of the local relief. All exposed edges are individually seated on the DEM.
namespace KopparenRock
{
struct FField
{
    const FScene& W;
    FBatch& B;
    FRandomStream Noise;
    const int32 Start;
    FVector Clear[8];
    double Keep[8]={760.,530.,1370.,650.,1210.,220.,220.,220.};

    explicit FField(const FScene& Scene)
        : W(Scene), B(Scene.Batch), Noise(483719), Start(B.Indices.Num())
    {
        Clear[0]=W.Ground(7502.,-34.4);
        Clear[1]=W.Ground(9474.,-22.85);
        Clear[2]=W.Ground(9402.,-50.7);
        Clear[3]=W.Ground(9494.,35.7);
        Clear[4]=Clear[3]-Radial(.2)*1050.+Radial(.2+Turn*.25)*210.;
        for(int32 I=0;I<3;++I) Clear[5+I]=Clear[3]+Radial(Turn*I/3.+.6)*2230.;
    }

    double Rand(){return Noise.FRand();}
    double Span(double Low,double High){return Low+(High-Low)*Rand();}
    bool Room(int32 Limit) const {return B.Indices.Num()-Start<3*(Limit-200) && B.Fits(200);}

    // Use a rotated footprint for long slabs, including on the neighbouring
    // leg of a hairpin. Path samples are two metres apart. The spare metre
    // between samples is accounted for even at a corner of the footprint.
    bool Free(const FVector& P,const FVector& X,double Length,double Depth) const
    {
        const double Bound=std::sqrt(Length*Length+Depth*Depth);
        for(int32 I=0;I<8;++I)
            if((Clear[I]-P).SizeSquared2D()<(Keep[I]+Bound)*(Keep[I]+Bound)) return false;
        if(Bound<135.)
            return W.Clearance(P)>.01*std::sqrt((Bound+203.)*(Bound+203.)+10000.);
        const FVector Y=FVector::CrossProduct(Up,X);
        const double Reach=(Bound+302.)*(Bound+302.);
        for(const FVector& A:W.Path)
        {
            const FVector V=A-P;
            if(V.SizeSquared2D()>Reach)continue;
            if(std::abs(FVector::DotProduct(V,X))<Length+302. &&
               std::abs(FVector::DotProduct(V,Y))<Depth+302.)return false;
        }
        return true;
    }

    static FColor Rock(FColor C,double Gain)
    {
        FColor Out=Shade(C,Gain);
        Out.A=8; // DrivLandscapeUV: fine mineral grain instead of soil scale
        return Out;
    }

    FColor Granite(const FVector& P)
    {
        const double Tone=GroundPatch(P.X*.00029,P.Y*.00029);
        const double Vein=GroundPatch(P.X*.0021,P.Y*.0021);
        const FColor Gneiss=Mix(Paint(0x737a80),Paint(0xc0b49e),Tone);
        return Shade(Mix(Gneiss,Paint(0x575960),Vein*Vein*.51),Span(.89,1.13));
    }

    // A colony grows inside the face's barycentric triangle. Its outline
    // remains exactly on the tilted plane, even on fractured vertical faces.
    void Crust(const FVector& A,const FVector& C,const FVector& D)
    {
        const FVector V=C-A,U=D-A,N=FVector::CrossProduct(V,U).GetSafeNormal();
        if(N.Z<.06)return;
        const FVector Centre=A+V*Span(.26,.35)+U*Span(.26,.35)+N*.46;
        const double Size=Span(.105,.205);
        const FColor Moss=Rand()<.22 ? Paint(0xb5a552) :
            Mix(Paint(0x85864b),Paint(0xabb49b),Rand());
        FVector Edge=Centre+V*Size;
        for(int32 J=1;J<=7;++J)
        {
            const double T=Turn*J/7.;
            const FVector Next=Centre+(V*std::cos(T)+U*std::sin(T))*(J==7 ? Size:Size*Span(.53,1.));
            B.Tri(Centre,Edge,Next,Shade(Moss,Span(.87,1.04)));
            Edge=Next;
        }
    }

    // Isolated fragments, from chips along the shoulder up to angular erratics.
    // Two differently sheared polygon rings leave a broken, slanting face.
    void Boulder(FVector P,double R,double Angle,bool Detail)
    {
        const FVector X=Radial(Angle),Y=FVector::CrossProduct(Up,X);
        const double D=R*Span(.48,.93);
        if(!Free(P,X,R,D))return;
        P=W.Surface(P);
        const int32 Count=Detail ? Noise.RandRange(6,9):Noise.RandRange(4,6);
        const double H=R*Span(.35,1.26), Dip=Span(-.26,.26), Taper=Span(.36,.76);
        const double Bias=Span(-.16,.16);
        const FColor Base=Granite(P);
        const FVector Peak=P+X*(R*Bias)+Y*(D*.12)+Up*H;
        FVector Toe[9],Rim[9],Cap[9];
        for(int32 J=0;J<Count;++J)
        {
            const double T=Turn*(J+Span(-.17,.17))/Count;
            const double A=std::cos(T)*Span(.78,1.),V=std::sin(T)*Span(.74,1.);
            const FVector Offset=X*(A*R)+Y*(V*D);
            Toe[J]=W.Surface(P+Offset)-Up*(R*.38+7.);
            Rim[J]=P+Offset*.96+Up*(H*(Span(.15,.48)+Dip*A));
            Cap[J]=P+Offset*Taper+X*(R*Bias)+Up*(H*(Span(.63,.84)+Dip*A));
        }
        for(int32 J=0;J<Count;++J)
        {
            const int32 K=(J+1)%Count;
            if(Detail)
            {
                B.Quad(Toe[J],Toe[K],Rim[K],Rim[J],Rock(Base,Span(.55,.76)));
                B.Tri(Rim[J],Rim[K],Cap[K],Rock(Base,Span(.70,.99)));
                B.Tri(Rim[J],Cap[K],Cap[J],Rock(Base,Span(.79,1.05)));
            }
            else B.Quad(Toe[J],Toe[K],Cap[K],Cap[J],Rock(Base,Span(.66,.93)));
            B.Tri(Cap[J],Cap[K],Peak,Rock(Base,Span(.91,1.12)));
            if(Detail && Rand()<.19)Crust(Cap[J],Cap[K],Peak);
        }
    }

    // Truncated corners and an inward step cut the ledge into stacked beds.
    // Adjacent slabs retain a common strike and dip but their fracture lines
    // and cap heights vary independently. The joint is a recess in the mesh.
    void Slab(FVector P,const FVector& X,double L,double D,double H,double Dip)
    {
        if(!Free(P,X,L,D))return;
        P=W.Surface(P);
        const FVector Y=FVector::CrossProduct(Up,X);
        const auto Slope=[&](const FVector& V)
        {
            const double Grade=(W.Surface(P+V).Z-W.Surface(P-V).Z)*.36;
            return FMath::Clamp(Grade,-H*.45,H*.45);
        };
        const double Sx=Slope(X*L)+Dip*H,Sy=Slope(Y*D)+Span(-.14,.14)*H;
        const double Shear=Span(-.09,.09), Cut=Span(.28,.58);
        const FColor Stone=Granite(P);
        const FColor Quartz=Mix(Stone,Paint(0xe7dcd0),Span(.42,.81));
        const bool Pale=Rand()<.38;
        constexpr double DX[8]={-.73,.69,1.,1.,.71,-.67,-1.,-1.};
        constexpr double DY[8]={-1.,-1.,-.66,.55,1.,1.,.61,-.59};
        FVector Foot[8],Lower[8],Seam[8],Upper[8],Shoulder[8],Top[8];
        for(int32 I=0;I<8;++I)
        {
            const double U=DX[I]*Span(.81,.99),V=DY[I]*Span(.77,.99);
            const FVector Offset=X*(L*U)+Y*(D*V);
            const double Incline=U*Sx+V*Sy;
            const FVector Bed=P+Up*Incline;
            const double Joint=(Cut+Span(-.07,.07))*H;
            Foot[I]=W.Surface(P+Offset)-Up*(H*.55+95.);
            Lower[I]=Bed+Offset+Up*Joint;
            Seam[I]=Bed+Offset*.939+Up*(Joint+H*.024);
            Upper[I]=Bed+Offset*.975+Up*(Joint+H*.056);
            Shoulder[I]=Bed+Offset*Span(.84,.97)+Up*(H*Span(.72,.84));
            Top[I]=Bed+Offset*Span(.68,.83)+X*(Shear*L)+Up*(H*Span(.87,.98));
        }
        const FVector Cap=P+X*(L*Shear)+Up*H;
        for(int32 I=0;I<8;++I)
        {
            const int32 J=(I+1)%8;
            B.Quad(Foot[I],Foot[J],Lower[J],Lower[I],Rock(Stone,Span(.62,.82)));
            B.Quad(Lower[I],Lower[J],Seam[J],Seam[I],Rock(Stone,.48));
            B.Quad(Seam[I],Seam[J],Upper[J],Upper[I],Rock(Pale ? Quartz:Stone,Pale?.94:.56));
            B.Tri(Upper[I],Upper[J],Shoulder[J],Rock(Stone,Span(.74,.92)));
            B.Tri(Upper[I],Shoulder[J],Shoulder[I],Rock(Stone,Span(.78,.99)));
            B.Quad(Shoulder[I],Shoulder[J],Top[J],Top[I],Rock(Stone,Span(.91,1.04)));
            B.Tri(Top[I],Top[J],Cap,Rock(Stone,Span(.93,1.08)));
            if(Rand()<.31)Crust(Top[I],Top[J],Cap);
            if(Rand()<.14)Crust(Upper[I],Upper[J],Shoulder[J]);
            if(Rand()<.18)
            {
                // A tapered radial fault running in from the edge of the cap.
                const FVector N=FVector::CrossProduct(Top[J]-Top[I],Cap-Top[I]).GetSafeNormal();
                const FVector P0=Top[I]*.58+Top[J]*.42+N*.54;
                const FVector P1=Top[I]*.52+Top[J]*.48+N*.54;
                B.Tri(P0,P1,Cap*.69+Top[I]*.31+N*.54,Shade(Stone,.48));
            }
        }
    }

void Outcrop(double S,double Side,double Distance,double Size)
    {
        const FVector Root=W.Ground(S,Side*Distance);
        const FVector Along=W.ForwardAt(S),Across=W.Right(S)*Side;
        const double Relief=(W.Surface(Root+Across*630.).Z-W.Surface(Root-Across*450.).Z)*.001;
        const bool Crag=Relief>.22 && S<9340.;
        // Long faults follow the local hillside. Flatter rock on the exposed
        // downhill edge keeps the fjord visible from the bike in both directions.
        const double Twist=Span(-.32,.32);
        const FVector Strike=Along*std::cos(Twist)+Across*std::sin(Twist);
        const double Height=Size*(Crag?Span(148.,320.):Span(42.,112.));
        const double Dip=Span(-.17,.17);
        const int32 Count=Noise.RandRange(2,5);
        double Chain=-(Count-1)*Size*171.;
        for(int32 I=0;I<Count;++I)
        {
            const double L=Size*Span(122.,292.), D=Size*Span(99.,212.);
            const FVector Block=Root+Strike*(Chain+L)+Across*Span(-65.,65.);
            const double Thrust=Height*Span(.64,1.18);
            Slab(Block,Strike,L,D,Thrust,Dip);
            if(Rand()<.38)
                Slab(Block-Across*D*.80+Strike*(L*.33),Strike,L*.7,D*.69,Thrust*.43,Dip);
            Chain+=L*2.+Span(-62.,30.);
        }
    }

    void Build()
    {
        const FVector Ahead=W.ForwardAt(9528.),Across=W.Right(9528.);
        for(int32 K=0;K<34;++K)
        {
            const double Angle=Span(-1.95,1.97);
            const FVector D=Ahead*std::cos(Angle)+Across*std::sin(Angle);
            const FVector Base=W.Path.Last()+D*Span(465.,920.);
            if((Base-(W.Path.Last()+Ahead*285.-Across*387.)).SizeSquared2D()<205.*205.)continue;
            Boulder(Base,Span(16.,77.),Angle+Span(-.65,.65),true);
        }
        // Scatter small outcrops along the exposed skyline after the turn.
        // Keep a saddle in the middle to leave the sea in view.
        for(int32 K=0;K<24;++K)
        {
            const double Side=K%2==0?1.:-1.;
            const FVector P=W.Path.Last()+Ahead*Span(880.,3100.)+Across*Side*Span(315.,1720.);
            const double Size=Span(54.,150.);
            for(int32 J=0;J<6;++J)
            {
                const FVector Centre=P+Ahead*Span(-210.,220.)+Across*Span(-125.,135.);
                Boulder(Centre,Size*Span(.21,1.03),Span(-.78,.19),true);
            }
        }
        // Individually placed exposed ledges at the last switchbacks and the
        // ridge between the radome and cairn. Offsets are in survey metres.
        struct FLedge {double Station,Side,Distance,Scale;};
        constexpr FLedge Ledges[]={
            {8084.,1.,9.,1.10},{8160.,-1.,12.,1.22},{8645.,-1.,14.,1.55},
            {8852.,-1.,12.,1.27},{8880.,-1.,8.,1.12},{8920.,1.,11.,1.30},
            {8990.,1.,15.,1.69},{9045.,1.,9.,1.42},{9102.,1.,12.,1.84},
            {9158.,1.,8.,1.32},{9210.,1.,16.,1.58},{9261.,1.,10.,1.39},
            {9308.,1.,8.,1.22},{9349.,-1.,9.,1.05},{9376.,-1.,19.,1.42},
            {9404.,-1.,29.,1.86},{9421.,-1.,11.,1.36},{9441.,-1.,8.,1.07},
            {9465.,-1.,10.,1.29},{9487.,-1.,7.,.89},{9508.,1.,9.,1.02},
            {9524.,-1.,13.,1.25}};
        for(const FLedge& Q:Ledges)Outcrop(Q.Station,Q.Side,Q.Distance,Q.Scale);
        for(int32 J=0;J<200 && Room(70000);++J)
        {
            const double S=J%5<3 ? Span(8850.,9528.):Span(7350.,8850.);
            const double D=Span(6.8,17.)+Rand()*Rand()*37.;
            const double Side=W.Ground(S,D).Z>W.Ground(S,-D).Z ? 1.:-1.;
            const bool Uphill=Rand()<.73;
            const double Size=Span(.58,1.37)*(D>18.?1.44:1.)*(Uphill ? 1.:.68);
            Outcrop(S,Uphill?Side:-Side,D,Size);
        }

        // Loose boulders fan out downslope. Groups share a colour family via
        // the world-space granite field, but have independent fracture axes.
        for(int32 J=0;J<430 && Room(137000);++J)
        {
            const double S=J%7<4 ? Span(8850.,9528.):Span(7350.,8850.);
            const double Side=Rand()<.5?1.:-1.;
            const double D=3.6+Rand()*Rand()*25.;
            const FVector Site=W.Ground(S,Side*D);
            const FVector T=W.ForwardAt(S),R=W.Right(S)*Side;
            const double Angle=std::atan2(T.Y,T.X)+Span(-.7,.7);
            const double Radius=Span(42.,132.)*(Site.Z<W.Centre(S).Z-68.?.72:1.);
            const int32 Count=Noise.RandRange(5,11);
            for(int32 I=0;I<Count;++I)
            {
                const double Spread=I==0?0.:Span(1.,4.)*Radius;
                const FVector P=Site+(T*Span(-1.3,1.3)+R*Span(-.7,.9))*Spread;
                const double Scale=I==0?1.:Span(.16,.77);
                Boulder(P,Radius*Scale,Angle+Span(-.77,.77),Scale*Radius>29.);
            }
        }

        // Fine scree in interrupted patches along both shoulders. Iterate in
        // an interleaved order so a budget cap cannot leave the summit bare.
        for(int32 J=0;J<540 && Room(185000);++J)
        {
            const double S=J%2 ? Span(8850.,9528.):Span(7350.,8850.);
            const double Side=Rand()<.5?1.:-1.;
            const FVector T=W.ForwardAt(S),R=W.Right(S)*Side;
            const FVector Origin=W.Ground(S,Side*Span(2.55,5.1));
            const int32 Count=Noise.RandRange(5,13);
            for(int32 I=0;I<Count && Room(185000);++I)
            {
                const double Size=5.+Rand()*Rand()*24.;
                const FVector P=Origin+T*Span(-172.,172.)+R*Span(-57.,90.);
                Boulder(P,Size,Turn*Rand(),false);
            }
        }
    }
};
}

static void BuildRock(const FScene& W)
{
    KopparenRock::FField Field(W);
    Field.Build();
}
