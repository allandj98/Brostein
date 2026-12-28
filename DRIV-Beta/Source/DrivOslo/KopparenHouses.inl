// Included inside DrivScenery::Fosen. Local axes and dimensions in metres.
// The positions come from W.Houses, with a few individual buildings in
// Botngard keyed to public map positions. Elevations, colours, construction
// details and the outlines of the landmark buildings are interpretations.
namespace Village
{
enum class EUse { Home, Garage, Barn, Shop, Offices, TownHall, Hotel, Fuel, Market };

struct FSite
{
    FVector Centre, Axis;
    double Length, Breadth, Ridge, Station, Side;
    EUse Use;
    int32 Variant;

    FVector Across() const { return FVector::CrossProduct(Up,Axis); }

    // Separating-axis test, including a little room for the eaves.
    bool Overlaps(const FSite& Other) const
    {
        const auto Radius=[](const FSite& Lot,const FVector& D)
        {
            return .5*(Lot.Length*std::abs(FVector::DotProduct(Lot.Axis,D))
                +Lot.Breadth*std::abs(FVector::DotProduct(Lot.Across(),D)));
        };
        const FVector Delta=(Centre-Other.Centre)*.01;
        for(const FVector& D : {Axis,Across(),Other.Axis,Other.Across()})
            if(std::abs(FVector::DotProduct(Delta,D))>Radius(*this,D)+Radius(Other,D)+.7)
                return false;
        return true;
    }
};

// Along x Up points out of the facade. In Unreal's left-handed view the
// local horizontal coordinate increases towards the viewer's left.
struct FWall
{
    FBatch& Mesh;
    FVector Base, Out, Along;
    double Half;

    FVector P(double U,double Z,double Depth=0.) const
    {
        return Base+(Along*U+Up*Z+Out*Depth)*100.;
    }

    void Panel(double U,double Z,double Width,double Height,double Depth,FColor Colour) const
    {
        const FVector A=P(U-.5*Width,Z-.5*Height,Depth);
        const FVector R=Along*(Width*100.), H=Up*(Height*100.);
        Mesh.Quad(A,A+R,A+R+H,A+H,Colour);
    }

    void Block(double U,double Z,double Depth,double Width,double Height,double Thick,FColor Colour) const
    {
        Mesh.Box(P(U,Z,Depth),FVector(Width,Thick,Height)*100.,Colour,Along);
    }

    void Board(double U1,double Z1,double U2,double Z2,double Width,double Depth,FColor Colour) const
    {
        const FVector A=P(U1,Z1,Depth),B=P(U2,Z2,Depth);
        const FVector Off=FVector::CrossProduct(Out,(B-A).GetSafeNormal())*(50.*Width);
        Mesh.Quad(A-Off,B-Off,B+Off,A+Off,Colour);
    }
};

struct FBuilding
{
    const FSite& Site;
    FBatch& Mesh;
    FVector Origin, X, Y, ToRoad;
    double A, B, Eaves, Peak, Foot;
    int32 Floors;
    FColor Boards, Trim, Cover, Accent;
    bool bFlat;

    FBuilding(const FScene& Scene,const FSite& Lot)
        : Site(Lot), Mesh(Scene.Batch), Origin(Lot.Centre), X(Lot.Axis), Y(Lot.Across()),
          A(Lot.Length*.5), B(Lot.Breadth*.5), Peak(Lot.Ridge)
    {
        const int32 V=Site.Variant;
        const EUse Use=Site.Use;
        const bool bGarage=Use==EUse::Garage, bBarn=Use==EUse::Barn;
        bFlat=Use==EUse::Market || Use==EUse::Shop || Use==EUse::Offices || Use==EUse::Fuel;
        ToRoad=Scene.Centre(Lot.Station)-Origin;
        ToRoad.Z=0.;
        ToRoad=ToRoad.GetSafeNormal();

        // Stepped foundations: sample the actual mesh instead of placing
        // a hollow box at the centre point on an inclined patch of land.
        double High=Origin.Z, Low=Origin.Z;
        for(int32 I : {-1,1})
        for(int32 J : {-1,1})
        {
            const double Height=Scene.Surface(Origin+(X*(A*I)+Y*(B*J))*100.).Z;
            High=FMath::Max(High,Height);
            Low=FMath::Min(Low,Height);
        }
        Origin.Z+=FMath::Min(High-Origin.Z,135.)+(bGarage || bFlat ? 10. : 28.);
        Foot=(Low-Origin.Z)*.01-1.5;

        const double Pitch=bBarn ? .54 : (bGarage ? .46 : .57+.075*(V%4));
        const double MinEaves=bGarage ? 2.38 : (bBarn ? 3.95 : 2.76);
        Peak=FMath::Max(Peak,MinEaves+.85);
        Eaves=bFlat ? Peak : FMath::Max(MinEaves,Peak-FMath::Min(B*Pitch,4.6));
        if(Use==EUse::TownHall)Eaves=4.;
        if(Use==EUse::Hotel)Eaves=8.9;
        Floors=bGarage || bBarn ? 1 : FMath::Clamp(int32(Eaves/(bFlat ? 3.35 : 2.68)),1,3);
        if(Use==EUse::Hotel)Floors=3;

        // Pale painted timber, iron oxide reds and yellow ochre punctuate
        // the dark grey roofs on the hillsides behind the Strandveien.
        static constexpr uint32 Timber[]={0xe6e2d5,0xb5b6af,0xe7e4da,0x984139,0xe1d1aa,
            0x65787e,0xe4dfce,0xb48446,0xbec6c3,0x45555b,0xd8d6cf,0x8b382c,0xc7b598};
        static constexpr uint32 Tiles[]={0x343e45,0x41474b,0x8d4836,0x555b5d,0x384451,
            0x494747,0x994d38,0x2e383e,0x3b4243};
        static constexpr uint32 Doors[]={0x3c555b,0x7d392c,0x3a4b44,0xa27540,0x2e3941};
        Boards=Paint(Timber[V%13]);
        Trim=Paint(0xf5f2e7);
        Cover=Paint(Tiles[(V/7)%9]);
        Accent=Paint(Doors[(V/11)%5]);
        if(bBarn)
        {
            Boards=Paint(V%3==0 ? 0x89312a : 0xa14032);
            Cover=Paint(V%3==1 ? 0x687278 : 0x434949);
            Accent=Paint(0x71312d);
        }
        if(bFlat)
        {
            Boards=Paint(V%3==0 ? 0x47545e : (V%3==1 ? 0xb8bcb8 : 0xd9d4ca));
            Cover=Paint(0x364149);
            Accent=Paint(V%3==0 ? 0xb34334 : (V%3==1 ? 0x507983 : 0xbe8940));
        }
        if(Use==EUse::Fuel || Use==EUse::Market)
        {
            Boards=Paint(0xc9ced0);
            Accent=Paint(Use==EUse::Fuel ? 0xc32328 : (V%2==0 ? 0x23588f : 0xbe322d));
        }
        if(Use==EUse::TownHall)
        {
            Boards=Paint(0x424d54); Cover=Paint(0x404853); Accent=Paint(0x8ec0c5);
        }
        if(Use==EUse::Hotel)
        {
            Boards=Paint(0x9e9489); Cover=Paint(0x455360); Accent=Paint(0xbb863c);
        }
    }

    FVector P(double U,double V,double Z) const { return Origin+(X*U+Y*V+Up*Z)*100.; }

    FWall Face(int32 Index) const
    {
        const FVector Out=(Index<2 ? Y : X)*(Index%2 ? -1. : 1.);
        return {Mesh,Origin+Out*((Index<2 ? B : A)*100.),Out,FVector::CrossProduct(Up,Out),Index<2 ? A : B};
    }

    int32 FrontIndex() const
    {
        const double Dx=FVector::DotProduct(ToRoad,X), Dy=FVector::DotProduct(ToRoad,Y);
        if(std::abs(Dx)>.96*std::abs(Dy))return Dx>0. ? 2 : 3;
        return Dy>0. ? 0 : 1;
    }

    void Shell() const
    {
        const FColor BaseColour=Paint(Site.Use==EUse::Barn ? 0x817b70 : 0x8c8c85);
        for(int32 I=0;I<4;++I)
        {
            const FWall F=Face(I);
            F.Panel(0.,Foot*.5,2.*F.Half,-Foot,0.,BaseColour);
            F.Panel(0.,.5*Eaves,2.*F.Half,Eaves,0.,Boards);
            if(I>=2 && !bFlat) Mesh.Tri(F.P(-B,Eaves),F.P(B,Eaves),F.P(0.,Peak),Boards);
        }
        if(bFlat)
        {
            Mesh.Quad(P(-A,-B,Peak),P(A,-B,Peak),P(A,B,Peak),P(-A,B,Peak),Cover);
            return;
        }
        const double Fall=(Peak-Eaves)/B;
        for(int32 J : {-1,1})
        {
            const FVector R0=P(-J*(A+.32),0.,Peak),R1=P(J*(A+.32),0.,Peak);
            const FVector D=Y*(J*(B+.39)*100.)-Up*((B+.39)*Fall*100.);
            const FVector E0=R0+D,E1=R1+D;
            Mesh.Quad(R0,R1,E1,E0,Cover);
            // Soffit and continuous eaves. Closed gable fascia hides the
            // gap between the overhang and the end wall from oblique views.
            const FVector Lip=Up*16.;
            Mesh.Quad(E0,E1,E1-Lip,E0-Lip,Shade(Trim,.82));
            Mesh.Quad(E1,R1,R1-Lip,E1-Lip,Trim);
            Mesh.Quad(R0,E0,E0-Lip,R0-Lip,Trim);
            Mesh.Quad(R0-Lip,E0-Lip,E1-Lip,R1-Lip,Shade(Boards,.53));
        }
    }

    void RoofDetail(int32 Level) const
    {
        if(bFlat)
        {
            Mesh.Box(P(-A*.44,0.,Peak+.31),FVector(330.,186.,66.),Paint(0x758087),X);
            Mesh.Box(P(-A*.44,0.,Peak+.67),FVector(345.,197.,10.),Paint(0x495765),X);
            if(Level>1)Mesh.Box(P(-A*.15,0.,Peak+.25),FVector(134.,140.,55.),Paint(0x93a1a2),X);
            return;
        }
        Mesh.Box(P(0.,0.,Peak+.03),FVector((A+.34)*200.,22.,15.),Shade(Cover,.85),X);
        if(Site.Use==EUse::Home)
        {
            const double U=A*(Site.Variant%2 ? .52 : -.47);
            Mesh.Box(P(U,.38,Peak+.23),FVector(64.,64.,168.),Paint(0x534842),X);
            Mesh.Box(P(U,.38,Peak+1.08),FVector(79.,79.,18.),Paint(0x353a3b),X);
        }
        if(Level<2)return;
        // Raised seams on the visible metal roofs, in the slope direction.
        for(int32 J : {-1,1})
        {
            if(J*FVector::DotProduct(ToRoad,Y)<-.35)continue;
            const double End=Eaves-.39*(Peak-Eaves)/B;
            const int32 Count=FMath::Clamp(int32(A*3.45),5,46);
            for(int32 I=1; I<Count; ++I)
            {
                const double U=A*(2.*I/Count-1.);
                const FVector H=P(U,0.,Peak+.023), L=P(U,J*(B+.39),End+.023), Offset=X*(5.*J);
                Mesh.Quad(H,H+Offset,L+Offset,L,Shade(Cover,1.22));
            }
            Mesh.Box(P(0.,(B+.41)*J,End-.1),FVector(200.*A+69.,13.,13.),Paint(0x444c50),X);
        }
    }

    void Siding(const FWall& F,bool bGable,int32 Level) const
    {
        if(Level>1)
        {
            const bool bVertical=Site.Use==EUse::Barn || Site.Variant%3==1 || bFlat;
            const int32 Count=FMath::Clamp(int32((bVertical ? 2.*F.Half : Eaves)/(bFlat ? .74 : .20)),3,75);
            const FColor Joint=Shade(Boards,bFlat ? .76 : .81);
            for(int32 I=1;I<Count;++I)
            {
                if(bVertical)
                {
                    const double U=F.Half*(2.*I/Count-1.);
                    const double H=Eaves+(bGable ? (Peak-Eaves)*(1.-std::abs(U)/F.Half) : 0.);
                    F.Panel(U,H*.5,.032,H,.012,Joint);
                }
                else F.Panel(0.,Eaves*I/Count,2.*F.Half,.032,.011,Joint);
            }
        }
        for(int32 J : {-1,1})
            F.Panel(J*(F.Half-.085),Eaves*.5,.17,Eaves,.026,bFlat ? Cover : Trim);
        F.Panel(0.,.06,2.*F.Half,.12,.029,Shade(Boards,.77));
        if(!bGable)F.Panel(0.,Eaves-.14,2.*F.Half,.28,.031,bFlat ? Cover : Shade(Boards,.7));
        if(!bFlat && Level>1 && !bGable)
        {
            const double Drain=F.Half-.25;
            F.Block(Drain,Eaves*.47,.088,.094,Eaves*.98,.09,Paint(0x5a6263));
        }
    }

    void Window(const FWall& F,double U,double Z,double Width,double Height,
                int32 Index,int32 Level,bool bDisplay=false) const
    {
        const FColor Frame=bDisplay ? Paint(0x34434b) : Trim;
        const FColor Glass=Mix(Paint(0x253844),Paint(0x577480),((Site.Variant+Index)%9)*.09);
        if(Level>1)F.Panel(U+.07,Z-.06,Width+.32,Height+.32,.041,Shade(Boards,.69));
        F.Panel(U,Z,Width+.19,Height+.19,.055,Frame);
        F.Panel(U,Z,Width,Height,.071,Glass);
        if(Level==0)return;
        // Vary reflected sky, blind height and curtain, without textures.
        const double Stripe=Height*(.17+.05*((Site.Variant+Index)%4));
        F.Panel(U,Z+.5*(Height-Stripe),Width,Stripe,.082,
            (Site.Variant+Index)%6==0 && !bDisplay ? Paint(0xc2b69e) : Mix(Glass,Paint(0x9fbfcb),.6));
        if(Level>1 && !bDisplay && Index%3==1)
        {
            for(int32 J : {-1,1})
                F.Panel(U+J*Width*.42,Z,.14*Width,Height,.089,Paint(0xc2beb0));
        }
        if(Width>1.03)F.Panel(U,Z,.066,Height,.097,Frame);
        if(Level>1 || bDisplay)
        {
            F.Panel(U,Z+Height*.19,Width,.055,.102,Frame);
            if(!bDisplay) F.Panel(U,Z-Height*.5-.115,Width+.34,.08,.128,Shade(Trim,.79));
        }
    }

    void Door(const FWall& F,double U,int32 Level) const
    {
        F.Panel(U,1.12,1.32,2.24,.047,Trim);
        F.Panel(U,1.06,1.09,2.12,.066,Accent);
        F.Panel(U,1.57,.66,.62,.081,Paint(0x314653));
        if(Level==0)return;
        F.Panel(U,.67,.8,.74,.08,Shade(Accent,.75));
        F.Panel(U,.67,.72,.65,.097,Shade(Accent,1.06));
        F.Panel(U+.38,1.08,.19,.05,.10,Paint(0xc8bd95));
        if(Level<2)return;
        // Recessed entrance deck with steps, posts and a metal hood.
        const FColor Deck=Paint(0x9c8872);
        F.Block(U,-.47,.51,2.14,.97,1.13,Shade(Deck,.83));
        F.Block(U,-.017,.54,2.26,.105,1.19,Deck);
        F.Block(U,-.59,1.285,1.68,.895,.35,Deck);
        F.Block(U,2.46,.65,2.42,.165,1.37,Cover);
        F.Block(U,2.35,1.28,2.37,.14,.11,Trim);
        for(int32 J : {-1,1})
            F.Block(U+.97*J,1.18,.97,.11,2.36,.11,Trim);
        // Wall lantern beside the door.
        F.Block(U-.8,1.8,.12,.16,.28,.19,Paint(0xf8dea7));
        F.Block(U-.8,1.97,.12,.22,.086,.22,Paint(0x333e45));
    }

    void WideDoor(const FWall& F,bool bBarn,int32 Level) const
    {
        const double Width=FMath::Min(F.Half*1.61,bBarn ? 4.33 : 4.8);
        const double H=FMath::Min(Eaves-.32,bBarn ? 3.94 : 2.24);
        F.Panel(0.,H*.5,Width+.27,H+.20,.049,Trim);
        F.Panel(0.,H*.5,Width,H,.064,bBarn ? Accent : Paint(0xb4b6b0));
        if(bBarn)
        {
            F.Panel(0.,H*.5,.13,H,.081,Trim);
            for(int32 J : {-1,1})
            {
                F.Board(.05*J,.1,(Width*.5-.08)*J,H-.1,.11,.089,Trim);
                F.Board(.05*J,H-.1,(Width*.5-.08)*J,.1,.11,.089,Trim);
            }
        }
        else if(Level>0)
        {
            for(int32 I=1;I<6;++I)F.Panel(0.,H*I/6.,Width,.04,.083,Paint(0x838783));
            for(int32 J : {-1,0,1})F.Panel(J*Width*.304,H*.75,.23*Width,.24,.10,Paint(0x3f5663));
        }
    }

    void Frontage(const FWall& F,int32 Level) const
    {
        const double Canopy=FMath::Min(2.94,Eaves-.82);
        const double Opening=FMath::Min(7.,F.Half*.45);
        F.Panel(0.,Canopy+.335,F.Half*2.,.67,.071,Accent);
        F.Panel(0.,Canopy+.08,F.Half*2.,.06,.082,Trim);
        const int32 Count=FMath::Clamp(int32(Opening/1.52),2,5);
        for(int32 I=-Count;I<=Count;++I)
        {
            const double Pitch=Opening/(Count+.5);
            Window(F,Pitch*I,Canopy*.47,Pitch-.14,Canopy*.85,I+Count,Level,true);
        }
        if(Level>0)
        {
            F.Block(0.,Canopy,.98,Opening*2.+.42,.19,2.,Cover);
            F.Block(0.,Canopy,1.96,Opening*2.+.45,.18,.12,Accent);
            for(int32 J : {-1,1})F.Block((Opening-.3)*J,Canopy*.5-.53,1.76,.15,Canopy+1.05,.15,Cover);
            F.Panel(.29,1.1,.05,.5,.14,Trim);
            F.Panel(-.29,1.1,.05,.5,.14,Trim);
        }
    }

    void Facade(int32 I,int32 Level) const
    {
        const FWall F=Face(I);
        const bool bMain=I==FrontIndex(),bGable=I>=2 && !bFlat;
        const int32 V=Site.Variant;
        if(Level>0)Siding(F,bGable,Level);
        if(Site.Use==EUse::Barn || Site.Use==EUse::Garage)
        {
            const bool bBarn=Site.Use==EUse::Barn;
            if(bMain)WideDoor(F,bBarn,Level);
            else
            {
                const int32 Lights=FMath::Clamp(int32(F.Half*.54),1,7);
                for(int32 J=0;J<Lights;++J)
                    Window(F,F.Half*((2.*J+1.)/Lights-1.),Eaves*.62,1.,.73,J,Level);
            }
            if(bGable && bBarn && Peak-Eaves>1.35)
            {
                F.Panel(0.,Eaves+.37,1.6,1.03,.056,Trim);
                F.Panel(0.,Eaves+.37,1.38,.82,.08,Accent);
                F.Panel(0.,Eaves+.37,.065,.82,.093,Trim);
            }
            return;
        }
        const bool bStore=bFlat && bMain;
        if(bStore)Frontage(F,Level);
        const bool bCivic=Site.Use==EUse::TownHall || Site.Use==EUse::Hotel;
        const int32 Bays=FMath::Clamp(int32(2.*F.Half/(bFlat ? 3.97 : 2.92)+.5),1,12);
        const double Span=F.Half*2./Bays;
        const double Storey=Eaves/Floors;
        const double Width=FMath::Min(Span*.61,bFlat ? 2.43 : 1.52);
        const double Height=FMath::Min(Storey*.48,bFlat ? 1.7 : 1.39);
        const int32 Entry=(Bays-1+V%2)/2;
        for(int32 K=0;K<Floors;++K)
        {
            if(K==0 && bStore)continue;
            const double Z=K*Storey+FMath::Min(Storey*.51,1.73);
            for(int32 J=0;J<Bays;++J)
            {
                const double U=Span*(J+.5)-F.Half;
                if(bCivic && bMain && std::abs(U)<5.5)continue;
                if(bMain && J==Entry && K==0 && !bCivic)
                    Door(F,U,Level);
                else
                    Window(F,U,Z,Width,Height,J+K*Bays,Level);
            }
        }
        if(bGable && Peak-Eaves>1.73 && B>2.1)
        {
            if(B>3.65 && Peak-Eaves>2.64)
                for(int32 J : {-1,1})Window(F,J*1.06,Eaves+.74,.98,1.15,J+1,Level);
            else Window(F,0.,Eaves+.63,.87,.94,0,Level);
        }
    }

    // Lettering is made of thin painted strips, so the signs share the
    // village mesh, light and materials and work without a runtime font.
    static void Letters(const FWall& F,const char* Word,int32 Count,double U,double Z,double D,double H,FColor Ink)
    {
        for(int32 I=0;I<Count;++I)
        {
            const double Left=U-(I-.5*(Count-1))*.88*H;
            const auto Line=[&](double U0,double V0,double U1,double V1)
            {
                F.Board(Left-U0*H,Z+V0*H,Left-U1*H,Z+V1*H,.125*H,D,Ink);
            };
            const char C=Word[I];
            if(C=='Y'){ Line(-.34,.5,0.,0.); Line(.34,.5,0.,0.); Line(0.,0.,0.,-.5); }
            if(C=='X'){ Line(-.32,.5,.32,-.5); Line(-.32,-.5,.32,.5); }
            if(C=='A')
            {
                Line(-.32,-.5,0.,.48); Line(.32,-.5,0.,.48); Line(-.21,-.12,.21,-.12);
                F.Panel(Left,Z+.68*H,H*.14,H*.14,D,Ink);
            }
            if(C=='H' || C=='L' || C=='E' || C=='O' || C=='D' || C=='U' || C=='R')Line(-.28,-.5,-.28,.5);
            if(C=='H' || C=='O' || C=='U' || C=='D')Line(.28,-.5,.28,.5);
            if(C=='H' || C=='E' || C=='R' || C=='S')Line(-.3,0.,.3,0.);
            if(C=='E' || C=='O' || C=='T' || C=='D' || C=='R' || C=='S')Line(-.33,.46,.33,.46);
            if(C=='E' || C=='O' || C=='L' || C=='D' || C=='U' || C=='S')Line(-.33,-.46,.33,-.46);
            if(C=='T')Line(0.,.48,0.,-.5);
            if(C=='S'){Line(-.28,.48,-.28,0.); Line(.28,.02,.28,-.48);}
            if(C=='R'){Line(.28,.48,.28,0.); Line(0.,0.,.32,-.5);}
        }
    }

    void CrossGable(const FWall& F,double U,double Width,double Height,double Top,double Front) const
    {
        const double Inset=FMath::Min(B,(Top-Eaves)*B/(Peak-Eaves)+.5);
        const FVector RidgeFront=F.P(U,Top,Front),RidgeBack=F.P(U,Top,-Inset);
        for(int32 J : {-1,1})
        {
            const FVector Lip=F.P(U+J*Width,Height,Front),End=F.P(U+J*Width,Height,-Inset);
            if(J>0)Mesh.Quad(RidgeFront,Lip,End,RidgeBack,Cover);
            else Mesh.Quad(RidgeBack,End,Lip,RidgeFront,Cover);
            F.Board(U+J*Width,Height,U,Top,.21,Front+.025,Trim);
        }
    }

    void Landmark(const FScene& Scene) const
    {
        const FWall F=Face(FrontIndex());
        const FColor Metal=Paint(0x34404a);
        if(Site.Use==EUse::TownHall)
        {
            // Turquoise entrance block, dark panelling, open white truss
            // and bicycle stands beside the municipal offices.
            F.Block(0.,1.56,1.33,9.2,5.18,2.78,Accent);
            F.Panel(0.,1.37,6.78,2.85,2.75,Metal);
            for(int32 J : {-1,0,1})
                F.Panel(J*2.15,1.33,1.94,2.58,2.78,Paint(J==0 ? 0x344e5a : 0x57737e));
            F.Panel(0.,1.31,.12,2.62,2.81,Metal);
            Letters(F,"RADHUS",6,0.,3.44,2.84,.64,Metal);
            const double Wing=-F.Half*.55;
            const double Width=FMath::Min(4.4,F.Half*.31);
            const FVector Apex=F.P(Wing,6.53,.89);
            Mesh.Tri(F.P(Wing-Width,3.9,.89),F.P(Wing+Width,3.9,.89),Apex,Boards);
            CrossGable(F,Wing,Width+.16,3.84,6.53,1.04);
            for(int32 J : {-1,1})
            {
                F.Board(Wing+Width*.52*J,3.94,Wing,6.52,.15,.96,Trim);
                F.Block(Wing+Width*J,1.62,.93,.19,4.72,.2,Trim);
            }
            F.Board(Wing,3.94,Wing,6.47,.14,.97,Trim);
            F.Block(Wing,3.93,.9,Width*2.+.23,.23,.3,Trim);
            for(int32 I=0;I<5;++I)
            {
                const double U=5.3+I*.72;
                for(int32 J : {-1,1})
                    F.Block(U+.27*J,.14,1.18,.045,1.24,.05,Metal);
                F.Block(U,.76,1.18,.58,.05,.05,Metal);
            }
        }
        if(Site.Use==EUse::Hotel)
        {
            // Grey timber wing, inset brown balconies and ochre columns.
            F.Block(0.,4.,1.22,10.54,10.,2.6,Paint(0x958c84));
            for(int32 K=0;K<3;++K)
            {
                F.Panel(0.,1.36+K*2.99,9.72,2.19,2.55,K==0 ? Accent : Paint(0x715749));
                for(int32 J=-2;J<=2;++J)
                    Window({Mesh,F.P(0.,0.,2.58),F.Out,F.Along,4.9},
                        J*1.85,1.34+K*2.99,1.33,K==0 ? 2.39 : 1.36,J+2,1);
                F.Block(0.,2.68+K*2.99,2.92,10.72,.24,1.55,Cover);
            }
            for(int32 J : {-1,1})F.Block(4.69*J,.97,3.43,.32,3.41,.32,Accent);
            const FVector Tip=F.P(0.,11.31,2.56);
            Mesh.Tri(F.P(-5.26,8.96,2.56),F.P(5.26,8.96,2.56),Tip,Boards);
            CrossGable(F,0.,5.46,8.89,11.31,2.87);
            Letters(F,"HOTELL",6,0.,9.66,2.73,.69,Metal);
        }
        if(Site.Use==EUse::Fuel)
        {
            // Forecourt canopy and pumps set independently on the ground.
            const FColor Red=Paint(0xc9232c),Steel=Paint(0x6e797a);
            const FVector Mid=Scene.Surface(F.P(0.,0.,13.));
            if(Scene.Clearance(Mid)<10.)return;
            const FWall Canopy{Mesh,Mid,F.Out,F.Along,8.55};
            Canopy.Block(0.,4.69,0.,17.1,.57,8.55,Trim);
            Canopy.Block(0.,5.08,0.,17.21,.32,8.66,Red);
            Canopy.Block(0.,4.49,0.,17.18,.11,8.61,Metal);
            for(int32 J : {-1,1})
            {
                const FWall End{Mesh,Canopy.P(8.59*J,0.),F.Along*J,F.Out*(-J),4.32};
                End.Panel(0.,4.88,1.74,.72,.03,Red);
                Letters(End,"YX",2,0.,4.87,.06,.53,Trim);
            }
            for(int32 J : {-1,1})
            {
                const double U=J*4.89;
                Canopy.Block(U,1.82,0.,.51,5.18,.61,Steel);
                Canopy.Block(U,3.92,0.,.6,.78,.69,Red);
                const FWall Pump{Mesh,Scene.Surface(Canopy.P(U,0.)),F.Out,F.Along,2.};
                Pump.Block(0.,-.12,0.,2.32,.5,3.41,Paint(0x898c89));
                for(int32 K : {-1,1})
                {
                    Pump.Block(0.,.95,1.02*K,1.25,1.74,.68,Trim);
                    Pump.Block(0.,.48,1.02*K,1.29,.74,.72,Red);
                    Pump.Block(0.,1.8,1.02*K,1.39,.2,.77,Metal);
                    Pump.Panel(0.,1.33,.88,.47,1.02*K+.351,Metal);
                    Pump.Panel(-.15,1.38,.32,.18,1.02*K+.38,Paint(0xb3cebf));
                    for(int32 T : {-1,1})Pump.Block(T*.55,1.06,1.02*K+.38,.09,.68,.09,Metal);
                }
            }
            const FVector Marker=Scene.Surface(Canopy.P(-10.7,0.,3.1));
            if(Scene.Clearance(Marker)<7.)return;
            const FWall Totem{Mesh,Marker,F.Out,F.Along,1.};
            Totem.Block(0.,2.46,0.,1.9,6.42,.45,Metal);
            Totem.Block(0.,4.97,0.,2.07,1.68,.54,Red);
            Letters(Totem,"YX",2,0.,4.95,.306,.94,Trim);
            for(int32 J=0;J<3;++J)Totem.Panel(0.,3.61-J*.65,1.48,.16,.25,J==2 ? Paint(0xf7b558) : Trim);
        }
    }
};

static bool KeepPastureOpen(double S,double Side,double Margin)
{
    if(Side>0. && Side<30.+Margin)
        return std::abs(S-4040.)<35.+Margin || std::abs(S-4390.)<35.+Margin || std::abs(S-2350.)<35.+Margin;
    return Side<0. && Side>-30.-Margin && std::abs(S-4750.)<35.+Margin;
}

static EUse Classify(double S,double L,double B,double H,int32 V)
{
    const bool bInTown=S<1100.;
    if(L*B<58. || (L<11. && H<4.3))return EUse::Garage;
    if(bInTown && (L*B>330. || L>25.))return H>8. && V%3 ? EUse::Offices : EUse::Shop;
    if(!bInTown && (L*B>255. || (L>18. && H>5. && B>8.)))return EUse::Barn;
    return EUse::Home;
}
} // namespace Village

static void BuildHouses(const FScene& W)
{
    using namespace Village;
    constexpr int32 Budget=210000;
    const int32 StartIndex=W.Batch.Indices.Num();
    const auto Room=[&](int32 Triangles)
    {
        return W.Batch.Fits(Triangles) && W.Batch.Indices.Num()-StartIndex<=3*(Budget-Triangles);
    };

    TArray<FSite> Sites;
    Sites.Reserve(W.Houses.Num()+10);
    const auto Special=[&](double East,double South,double U,double V,double Station,double Side,
                            double Length,double Breadth,double Height,EUse Use,int32 Seed)
    {
        const FVector Centre=W.Surface(FVector(East*100.,South*100.,0.));
        const FSite Lot{Centre,FVector(U,V,0.).GetSafeNormal(),Length,Breadth,Height,Station,Side,Use,Seed};
        Sites.Add(Lot);
    };
    // Kartverket DOM1 minus DTM1. Fit simplified wings to irregular roofs
    // rejected by the automatic footprint filter. At YX the sales building
    // and the canopy are modelled separately within the same measured area.
    Special(-306.,-139.,.30,-.95,342.,-52.,22.,18.,5.7,EUse::Fuel,43);
    Special(-174.,-281.,.57,.82,498.,65.,40.,20.,8.45,EUse::TownHall,76);
    Special(-367.8,-151.2,.33,-.94,330.,-112.,46.,18.,11.32,EUse::Hotel,52);
    Special(-114.,-197.8,1.,0.,446.,115.,50.,39.,9.2,EUse::Market,21);
    Special(-409.8,-107.2,.62,-.78,300.,-137.5,47.3,34.,5.4,EUse::Market,22);
    Special(-278.6,-249.9,.37,.93,498.,-44.4,56.,28.,7.,EUse::Shop,35);
    Special(-267.2,-364.5,.71,.71,596.,29.,50.,16.,6.9,EUse::Shop,56);
    Special(-358.8,-28.9,.50,-.87,292.,-93.,52.,36.,8.5,EUse::Offices,45);
    Special(-407.,-392.,.71,.71,714.,-50.5,46.,32.,5.7,EUse::Shop,81);
    Special(-381.5,-270.3,.71,.71,610.,-118.,24.,14.,5.5,EUse::Shop,88);
    const int32 Landmarks=Sites.Num();

    for(const auto& Record : W.Houses)
    {
        const double Station=Record.S, Side=Record.Side;
        const double L=Record.L, B=Record.B;
        if(Station<140. || Station>4900. || L<3. || B<2.4 || KeepPastureOpen(Station,Side,.55*L))
            continue;
        if(Station>309. && Station<379. && Side<0. && Side>-50.)continue;
        const int32 Seed=(int32(Station*23.)*37+int32(std::abs(Side)*31.)*113)%10007;
        const EUse Use=Classify(Station,L,B,Record.H,Seed);
        const FSite Lot{Record.P,Record.Axis,L,B,Record.H,Station,Side,Use,Seed};
        bool bReplaced=false;
        if(Station<900.)
            for(int32 I=0;I<Landmarks;++I)
                if(Lot.Overlaps(Sites[I])){bReplaced=true;break;}
        if(bReplaced)continue;
        // Check the route-facing points on the actual rotated footprint.
        // The overhangs and porches have their own metre of clearance.
        if(std::abs(Side)<L*.75+10.)
        {
            bool bTooNear=false;
            for(int32 I : {-1,0,1})
            for(int32 J : {-1,0,1})
                if(W.Clearance(Lot.Centre+(Lot.Axis*(L*I)+Lot.Across()*(B*J))*50.)<6.7)
                    bTooNear=true;
            if(bTooNear)continue;
        }
        Sites.Add(Lot);
    }

    // Reserve every silhouette before spending detail on nearer facades.
    // The fixed passes keep the result independent of travel direction.
    for(int32 Band=0;Band<4;++Band)
    for(int32 Index=0;Index<Sites.Num();++Index)
    {
        const FSite& Lot=Sites[Index];
        const double Distance=std::abs(Lot.Side)-.5*Lot.Breadth;
        const int32 Zone=Index<Landmarks ? 0 : (Distance<36. ? 1 : (Distance<78. ? 2 : 3));
        if(Zone!=Band)continue;
        if(!Room(40))return;
        FBuilding House(W,Lot);
        House.Shell();
        if(Index<Landmarks && Room(700))House.Landmark(W);
    }
    for(int32 Band=0;Band<4;++Band)
    for(int32 Index=0;Index<Sites.Num();++Index)
    {
        const FSite& Lot=Sites[Index];
        const double Distance=std::abs(Lot.Side)-.5*Lot.Breadth;
        const int32 Zone=Index<Landmarks ? 0 : (Distance<36. ? 1 : (Distance<78. ? 2 : 3));
        if(Zone!=Band)continue;
        const int32 Level=Band<2 ? 2 : (Band==2 ? 1 : 0);
        FBuilding House(W,Lot);
        if(Level>0 && Room(300))House.RoofDetail(Level);
        for(int32 J=0;J<4;++J)
        {
            const int32 FaceId=(J+House.FrontIndex())%4;
            const double Facing=FVector::DotProduct(House.ToRoad,House.Face(FaceId).Out);
            if(Facing<-.82 || (Level==0 && Facing<0.))continue;
            const int32 Detail=Facing<-.08 ? 0 : Level;
            if(!Room(Detail==0 ? 360 : 1300))continue;
            House.Facade(FaceId,Detail);
        }
    }
}
