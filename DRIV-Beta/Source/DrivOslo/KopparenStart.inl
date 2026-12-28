// Included by the Kopparen scenery builder, inside DrivScenery::Fosen.
// The shell uses the 188 x 74 x 19 m dimensions and steel spans documented
// in Byggenytt 6/2007, pp. 26-27. The race exit and food stall are game props.
namespace HallStart
{
// Local centimetres. X points right as seen by the reader, Y goes into the
// scene. This frame is also useful for arranging people around the counter.
struct FSet
{
    FBatch& B;
    FVector O, X, Y;
    FVector P(double U, double V, double H) const { return O+X*U+Y*V+Up*H; }
    FSet At(double U,double V,double H,double Yaw=0.) const
    {
        const double C=std::cos(Yaw), S=std::sin(Yaw);
        return {B,P(U,V,H),X*C-Y*S,Y*C+X*S};
    }
    void Block(double U,double V,double H,double W,double D,double Z,uint32 Hex) const
    {
        B.Box(P(U,V,H),FVector(W,D,Z),Paint(Hex),X);
    }
    void Bar(const FVector& A,const FVector& End,double R,uint32 Hex,int32 Sides=6) const
    {
        B.Pole(A,End,R,R,Paint(Hex),Sides);
    }
    void Oval(double U,double V,double H,double W,double D,double Z,uint32 Hex,int32 N=8) const
    {
        const FVector Mid=P(U,V,H);
        const auto Ring=[&](int32 J){ const double A=Turn*J/N; return X*(W*std::cos(A))-Y*(D*std::sin(A)); };
        const FColor Tint=Paint(Hex);
        FVector L=Ring(0);
        for(int32 J=1;J<=N;++J)
        {
            const FVector R=Ring(J);
            for(double Sign:{-1.,1.})
            {
                const FVector A=Sign>0.?L:R, C=Sign>0.?R:L, Top=Up*(Sign*Z);
                const FVector D1=Mid+A*.75+Top*.68,D2=Mid+C*.75+Top*.68;
                B.Quad(Mid+A,Mid+C,D2,D1,Tint);
                B.Tri(D1,D2,Mid+Top,Tint);
            }
            L=R;
        }
    }
};

// Single-stroke display alphabet. Digit pairs specify points on a 7-unit cap
// height with the baseline at 2, so p and the slash of ø can descend below it.
struct FLetter { int32 Width; const char* Lines; };
static FLetter Letter(TCHAR C)
{
    switch(C)
    {
        case 'A': return {6,"023962/1555"};
        case 'D': return {6,"02094968634202"};
        case 'E': return {5,"59090252/0545"};
        case 'F': return {5,"590902/0545"};
        case 'H': return {6,"0902/6962/0565"};
        case 'K': return {6,"0902/0469/2562"};
        case 'L': return {5,"090252"};
        case 'N': return {6,"02096269"};
        case 'O': return {6,"120308195968635212"};
        case 'P': return {5,"02094958564505"};
        case 'R': return {5,"02094958564505/2562"};
        case 'S': return {5,"584919080716465553421203"};
        case 'V': return {6,"093269"};
        case 'X': return {6,"0962/0269"};
        case 'b': return {5,"0902/0617475653421203"};
        case 'd': return {5,"5952/5647170603124253"};
        case 'e': return {5,"05555647170603124253"};
        case 'h': return {5,"0902/0617475652"};
        case 'i': return {1,"1712/19"};
        case 'k': return {5,"0902/0457/2552"};
        case 'l': return {2,"09031222"};
        case 'm': return {8,"0702/0627374642/4667778682"};
        case 'n': return {5,"0702/0627475652"};
        case 'o': return {5,"120306174756534212"};
        case 'p': return {5,"0700/0617475653421203"};
        case 'r': return {4,"0702/05162747"};
        case 's': return {5,"5647170605154453421203"};
        case 0xf8: return {5,"120306174756534212/0158"};
        case '3': return {5,"08194958564525/455453421203"};
        case '4': return {6,"4942/490464"};
        case '6': return {5,"594919080312425355461605"};
        case '8': return {5,"15060819495856451504031242535445"};
        case '9': return {5,"021242535849190806154556"};
        default: return {2,""};
    }
}

static void TextLine(const FSet& A,const TCHAR* Words,double U,double V,double H,
                     double MaxWidth,double Height,uint32 Hex,double Weight=.68)
{
    double Advance=-2.7;
    for(const TCHAR* C=Words;*C;++C) Advance+=Letter(*C).Width+2.7;
    const double K=FMath::Min(Height/7.,MaxWidth/(Advance+2.*Weight));
    const double Radius=K*Weight;
    double Cursor=U-Advance*K*.5;
    const FColor Tint=Paint(Hex);
    for(const TCHAR* C=Words;*C;++C)
    {
        const FLetter L=Letter(*C);
        bool bStroke=false;
        FVector Prev=A.O;
        for(const char* It=L.Lines;*It;)
        {
            if(*It=='/'){++It; bStroke=false; continue;}
            const FVector Pt=A.P(Cursor+(It[0]-'0')*K,V,H+(It[1]-'2')*K);
            if(bStroke)
            {
                const FVector N=FVector::CrossProduct(A.Y,Pt-Prev).GetSafeNormal()*Radius;
                A.B.Quad(Prev-N,Prev+N,Pt+N,Pt-N,Tint);
            }
            // Round joins. Uniform colour and normal at overlaps.
            FVector Edge=Pt+Up*Radius;
            for(int32 J=1;J<=8;++J)
            {
                const double Angle=Turn*J/8.;
                const FVector Next=Pt+(Up*std::cos(Angle)+A.X*std::sin(Angle))*Radius;
                A.B.Tri(Pt,Edge,Next,Tint);
                Edge=Next;
            }
            Prev=Pt;
            bStroke=true;
            It+=2;
        }
        Cursor+=(L.Width+2.7)*K;
    }
}

static void HotDog(const FSet& A, double Scale)
{
    const auto K=[&](double X,double Y,double Z){return A.P(X*Scale,Y*Scale,Z*Scale);};
    for(double Sign:{-1.,1.}) A.Oval(0,Sign*2.*Scale,0,11.*Scale,2.4*Scale,3.1*Scale,0xffb144,12);
    A.B.Pole(K(-12.,0,2.),K(12.,0,2.),2.05*Scale,2.05*Scale,Paint(0xa03319),10,true);
    for(double X:{-12.,12.}) A.Oval(X*Scale,0,Scale*2.,Scale*2.,Scale*2.,Scale*2.,0xbb381e);
    FVector Start=K(-10.,-.9,3.6);
    for(int32 J=1;J<=10;++J)
    {
        const FVector End=K(-10.+J*2.,J%2 ? -1.8 : -.65,J%2 ? 2.95 : 3.95);
        A.Bar(Start,End,Scale*.55,0xffdf39);
        Start=End;
    }
}

// Posed customers and cook. Limbs meet at the elbow and knee, and a hand
// holding a bun is anchored to the food, independent of the figure's yaw.
static void Visitor(const FSet& A,int32 Look,uint32 Coat,uint32 Accent,bool bFood,bool bWave)
{
    const uint32 Skin[]={0xffc29a,0xd99262,0x975335,0xf2b684,0xd99d73};
    const uint32 Hair[]={0x442623,0xbb7335,0x26171a,0x754432,0xe0ba82};
    const uint32 Face=Skin[Look%5], Pants=Look%2 ? 0x1b3047:0x313240;
    const double S=Look==0 ? 1.02 : .94+.032*(Look%5);
    const auto Joint=[&](double X,double Y,double H){return A.P(X*S,Y*S,H*S);};
    for(double D:{-1.,1.})
    {
        const double Shift=(Look%2 ? 7. : -6.)*D;
        const FVector Knee=Joint(13.*D,Shift*.5-3.,52.), Foot=Joint(17.*D,Shift,9.);
        A.B.Pole(Joint(9.*D,0,93.),Knee,11.,7.8,Paint(Pants),8);
        A.B.Pole(Knee,Foot,8.,5.3,Paint(Pants),8);
        A.Oval(17.*D*S,(Shift-5.)*S,5.8,7.,14.,5.9,Accent);
        A.Block(17.*D*S,(Shift-5.)*S,2.,13.,23.,3.,0xfff5df);
    }
    // Layered cut of the jacket, waist, contrast piping, yoke and collar.
    struct FSlice { double W,Z; uint32 Tint; };
    const FSlice Profile[]={{19.,86.,Pants},{20.,95.,Coat},{18.,113.,Coat},
        {22.,132.,Coat},{22.,135.,Accent},{21.,142.,Coat},{10.,149.,Accent}};
    const auto Rim=[&](int32 I,int32 J)
    {
        const double Angle=Turn*J/10.;
        return Joint(Profile[I].W*std::cos(Angle),-Profile[I].W*.62*std::sin(Angle),Profile[I].Z);
    };
    for(int32 I=0;I<6;++I)
        for(int32 J=0;J<10;++J)
            A.B.Quad(Rim(I,J),Rim(I,J+1),Rim(I+1,J+1),Rim(I+1,J),Paint(Profile[I+1].Tint));
    A.Bar(Joint(0,-12.,95.),Joint(0,-14.,141.),.95,0xf6e9d4);
    if(Look==0)
    {
        A.Block(0,-14,112.,33.,3.,55.,0x222537);
        for(double D:{-1.,1.}) A.Bar(Joint(10.*D,-9.,145.),Joint(13.*D,-15.,127.),1.7,0x292237);
        A.Block(0,-16.,121.,18.,.8,5.,0xffb22e);
    }
    A.Bar(Joint(0,0,144.),Joint(0,0,163.),6.8,Face,8);
    A.Oval(0,-1.,164.*S,9.7,10.7,13.4,Face,10);
    A.Oval(0,3.9,168.*S,10.1,9.,11.2,Hair[Look%5]);
    A.Oval(0,-11.8,163.*S,2.,1.6,1.9,Face,6);
    A.Bar(Joint(-2.8,-11.,159.),Joint(2.8,-11.,159.),.8,0x692628,5);
    if(Look==0 || Look%2)
    {
        A.Oval(0,.1,174.*S,11.2,11.3,6.8,Accent,10);
        A.Oval(0,-11.,172.*S,10.8,8.4,1.2,Accent,10);
    }
    else
    {
        A.Oval(0,.8,175.*S,11.,11.8,8.4,Coat,10);
        A.Oval(0,0,171.8*S,11.8,12.,3.5,Accent,10);
        A.Oval(0,1.1,184.*S,4.,4.,4.,Accent);
    }
    for(double D:{-1.,1.})
    {
        A.Oval(4.*D,-10.5,166.*S,1.15,1.1,1.45,0x242333,6);
        A.Oval(9.*D,0,163.*S,2.,2.,3.,Face,6);
        const bool bRaise=bWave && D>0., bEat=bFood && D<0.;
        const FVector Elbow=bRaise?Joint(46.,-4.,149.):Joint(27.*D,-3.,111.);
        FVector Hand=bRaise ? Joint(50.,-11.,179.) : Joint(28.*D,-12.,85.);
        if(bEat) Hand=Joint(-15.,-31.,133.);
        if(Look==0 && D<0.) Hand=Joint(-37.,-34.,114.);
        A.B.Pole(Joint(18.*D,0.,138.),Elbow,9.5,6.8,Paint(Coat),8);
        A.B.Pole(Elbow,Hand,7.,4.6,Paint(Coat),8);
        A.B.Pole(Elbow*.22+Hand*.78,Hand,5.4,5.,Paint(Accent),8);
        const FSet Palm{A.B,Hand,A.X,A.Y};
        Palm.Oval(0,0,0,4.5,4.7,6.5,Face);
        if(bEat) HotDog(Palm.At(0,0,6.),.93);
        if(bRaise) Palm.Oval(-4.,0,0,2.,2.2,3.3,Face,6);
    }
}

static void Kiosk(const FScene& W)
{
    const auto RoadSet=[&](double Station,double Offset,double Angle)
    {
        const FVector F=W.ForwardAt(Station).GetSafeNormal2D();
        const FVector R=FVector::CrossProduct(Up,F);
        return FSet{W.Batch,W.Ground(Station,Offset),R,F}.At(0,0,0,Angle);
    };
    // The footpath runs up to, but never over, the asphalt edge.
    for(int32 J=0;J<30;++J)
    {
        const double Start=J*2., End=Start+2.;
        const auto Walk=[&](double S,double Y){return W.Ground(S,Y)+Up*5.;};
        W.Batch.Quad(Walk(Start,3.72),Walk(End,3.72),Walk(End,5.98),Walk(Start,5.98),
                     Paint(0xbcb9b0,1.-.024*(J%3)));
        const FVector L=Walk(Start,3.75), R=Walk(End,3.75);
        W.Batch.Box((L+R)*.5-Up*5.,FVector(199.,17.,14.),Paint(0xe1d9cc),(R-L).GetSafeNormal2D());
    }
    constexpr uint32 Cream=0xfff3cb, Sun=0xffc13b, Red=0xcb2425, Wine=0x791c25, Navy=0x182534;
    const FSet A=RoadSet(13.65,9.35,.50).At(0,0,15.);
    A.Block(0,-43.,-28.,610.,505.,54.,0x71685e);
    for(int32 I=0;I<30;++I)
        A.Block((I-14.5)*20.,-43.,-2.,19.4,505.,4.,(I%3)==0 ? 0xc99764:0xd2a270);
    // Red enamel front with cream beading, kick plate and a recessed kitchen.
    A.Block(0,0,47.,474.,226.,94.,Wine);
    A.Block(0,0,9.,482.,234.,10.,Navy);
    for(int32 J=0;J<24;++J) A.Block((J-11.5)*19.5,-114.,52.,18.9,4.,74.,J%3?Red:0xb92029);
    A.Block(0,-119.,80.,474.,4.,6.,Sun);
    A.Block(0,-118.,22.,474.,4.,3.,Cream);
    A.Block(0,105.,164.,470.,14.,145.,0x512630);
    A.Block(0,84.,174.,428.,8.,94.,0x34232c);
    A.Block(0,73.,150.,428.,31.,5.,0xe4b379);
    A.Block(0,73.,201.,428.,31.,6.,0xd89653);
    for(int32 I=0;I<20;++I)
    {
        const double X=(I-9.5)*19.;
        const uint32 Bottle[]={0xd94b25,0x2a8260,0xffb930,0x5da7b1};
        A.Bar(A.P(X,67.,153.),A.P(X,67.,172.),6.,Bottle[I%4],8);
        A.Block(X,61.,162.,9.,2.,8.,Cream);
        A.Block(X,67.,173.,9.,9.,4.,Navy);
    }
    for(double D:{-1.,1.})
    {
        A.Block(231.*D,0,167.,14.,230.,145.,Red);
        A.Block(229.*D,-113.,167.,21.,18.,148.,Cream);
        A.Block(240.*D,0,54.,13.,222.,78.,Red);
        for(int32 J=0;J<3;++J) A.Block(248.*D,0,31.+J*21.,2.,226.,4.,Sun);
        A.Block(138.*D,-31.,228.,130.,36.,7.,0xfff4bf);
    }
    A.Block(0,-122.,96.,494.,72.,8.,Cream);
    A.Block(0,-158.,95.,488.,3.,5.,Sun);
    A.Block(0,0,243.,504.,258.,17.,Wine);
    A.Block(0,0,254.,514.,267.,6.,Sun);
    // Striped canopy, folded lip, scallops, row of warm bulbs underneath.
    for(int32 I=0;I<17;++I)
    {
        const double X=(I-8)*30.;
        const uint32 Cloth=I%2 ? Cream:Red;
        const FVector L=A.P(X-15.,-193.,224.),R=A.P(X+15.,-193.,224.);
        const FVector U=A.P(X-15.,-99.,251.),V=A.P(X+15.,-99.,251.);
        A.B.Quad(L,U,V,R,Paint(Cloth));
        A.B.Quad(L,R,V,U,Paint(Cloth,.64));
        A.Block(X,-193.,217.,30.,3.,14.,Cloth);
        A.Oval(X,-193.,210.,15.,2.2,8.,Cloth,10);
        A.Oval(X,-181.,201.,3.2,3.2,4.6,0xffe48a);
    }
    A.Block(0,-115.,295.,501.,16.,91.,Navy);
    A.Block(0,-125.,295.,492.,6.,82.,Sun);
    A.Block(0,-130.,295.,483.,5.,73.,Wine);
    TextLine(A,TEXT("Simons pølsebod"),0,-133.,281.,451.,35.,Cream,.76);
    // Oversized three-dimensional roof ornament, with mustard facing the road.
    A.Oval(0,-107.,370.,108.,18.,30.,0xffad36,16);
    A.B.Pole(A.P(-105.,-123.,369.),A.P(105.,-123.,369.),16.,16.,Paint(0xbe341e),12,true);
    for(double D:{-1.,1.}) A.Oval(D*105.,-123.,369.,16.,16.,16.,0xb12721);
    A.Oval(0,-132.,357.,103.,18.,16.,0xf78932,16);
    for(int32 J=0;J<14;++J)
    {
        const double DZ=J%2 ? 5. : -5.;
        A.Bar(A.P(-91.+J*13.,-141.,375.+DZ),A.P(-78.+J*13.,-141.,375.-DZ),3.3,Sun);
    }
    // Griddle with parallel bars, browned sausages and sear marks.
    A.Block(-110.,-121.,105.,137.,62.,10.,0x889199);
    A.Block(-110.,-121.,111.,134.,57.,4.,0x27232b);
    for(int32 J=0;J<21;++J)
        A.Bar(A.P(-173.+J*6.3,-148.,114.),A.P(-173.+J*6.3,-94.,114.),1.05,0x737078);
    for(int32 I=0;I<9;++I)
    {
        const double X=-162.+I*13.;
        A.B.Pole(A.P(X,-137.,116.9),A.P(X+2.,-107.,116.9),3.,3.,Paint(I%2?0xc44621:0xae321b),9,true);
        A.Oval(X,-137.,116.9,3.,3.,3.,0xbf4722);
        for(int32 J=0;J<4;++J)
            A.Bar(A.P(X-1.,-132.+J*6.,119.),A.P(X+3.,-130.+J*6.,119.),.65,0x662419,4);
    }
    for(int32 I=0;I<3;++I)
    {
        const double X=18.+I*21.;
        const uint32 Sauce=I==0 ? Sun:(I==1 ? Red:Cream);
        A.B.Pole(A.P(X,-127.,100.),A.P(X,-127.,122.),6.,5.,Paint(Sauce),9);
        A.B.Pole(A.P(X,-127.,122.),A.P(X,-127.,130.),5.,.75,Paint(Cream),9,true);
        A.Block(X,-133.,113.,8.,1.,8.,Wine);
    }
    A.Block(136.,-123.,101.,105.,51.,2.,0xd1deea);
    for(int32 I=0;I<3;++I) HotDog(A.At(106.+30.*I,-129.,106.,.15),1.05);
    Visitor(A.At(-63.,-71.,0),0,Cream,Red,false,true);
    for(double D:{-1.,1.}) A.Bar(A.P(-101.,-106.,117.),A.P(-114.+D*3.,-124.,119.),.85,0xe3ded7);
    Visitor(A.At(-223.,-225.,0,-.54),1,0x227474,Sun,true,true);
    Visitor(A.At(38.,-218.,0,2.8),2,0xf04d34,Cream,false,false);
    Visitor(A.At(197.,-238.,0,-1.03),3,0x2765a7,Red,true,false);
    Visitor(A.At(265.,-149.,0,-.60),4,0xe78b1e,0x153e58,false,true);

    // Staggered sight lines keep the offer and stall name legible together.
    const FSet M=RoadSet(16.9,5.24,.19).At(0,0,8.);
    for(double D:{-1.,1.})
    {
        M.Block(106.*D,0,69.,11.,14.,160.,Navy);
        M.Block(106.*D,0,1.,32.,66.,5.,0x475365);
        M.Bar(M.P(106.*D,0,96.),M.P(106.*D,31.,2.),3.3,0x505a61);
    }
    M.Block(0,0,139.,284.,15.,218.,Navy);
    M.Block(0,-8.,139.,275.,4.,209.,Cream);
    M.Block(0,-11.,180.,268.,4.,119.,Red);
    M.Block(0,-11.,78.,268.,4.,79.,Sun);
    TextLine(M,TEXT("Simons"),0,-14.,193.,231.,38.,Cream,.77);
    TextLine(M,TEXT("XXL pølse"),0,-14.,143.,247.,33.,Cream,.74);
    TextLine(M,TEXT("69 kr"),0,-14.,51.,232.,55.,Navy,.83);
}

// Most spectators are across the infield. At that distance it is the
// irregular head silhouettes, scarves and gesturing arms that carry the race.
static void Gallery(const FSet& H)
{
    constexpr uint32 Coats[]={0x24407b,0xb63332,0xe29c26,0x315f61,0x9d255f,0x183447,0x4782b2};
    constexpr uint32 Faces[]={0xe7a885,0xfac89b,0x9e6551,0xdba16d};
    FRandomStream Crowd(7160);
    for(int32 Bay=0;Bay<9;++Bay)
    {
        const double U=(Bay-4)*1130.;
        for(int32 Row=0;Row<4;++Row)
        {
            const double V=3220.+Row*119., Level=35.+Row*47.;
            H.Block(U,V,Level*.5,1000.,117.,Level,0x535f69);
            H.Block(U,V,Level+16.,982.,32.,30.,0x725439);
            H.Block(U,V,Level+34.,982.,49.,9.,0xcd986b);
            for(int32 J=0;J<13;++J)
            {
                if(Crowd.FRand()>.42f) continue;
                const double X=U+(J-6)*74.+Crowd.FRand()*9.;
                const FSet S=H.At(X,V,Level);
                const uint32 Coat=Coats[Crowd.RandRange(0,6)], Skin=Faces[Crowd.RandRange(0,3)];
                const uint32 Hat=J%3 ? 0xeadecf:0xd63539;
                const double Z=Crowd.FRand()>.68f ? 88. : 38.;
                const double Top=Z+52.+Crowd.FRand()*13.;
                S.B.Pole(S.P(0,0,Z),S.P(0,0,Top),17.,23.,Paint(Coat),6,true);
                S.B.Pole(S.P(0,-3.,Top+2.),S.P(0,-3.,Top+24.),11.,12.,Paint(Skin),6,true);
                S.B.Pole(S.P(0,-2.,Top+19.),S.P(0,-2.,Top+31.),13.,9.,Paint(Hat),6,true);
                for(double D:{-1.,1.})
                {
                    const double Hand=Crowd.FRand()>.77f ? Top+39. : Top-29.;
                    S.Bar(S.P(17.*D,0,Top-7.),S.P(33.*D,-26.,Hand),7.,Coat,5);
                    S.Bar(S.P(8.*D,0,Z+2.),S.P(14.*D,-27.,3.),8.,0x213347,5);
                }
            }
        }
        // Front fascia and Norwegian flags over the aisle railings.
        const FSet A=H.At(U,3130.,0.);
        A.Block(0,0,52.,994.,10.,105.,Bay%2?0xdc3b37:0x19547e);
        A.Block(0,-7.,103.,1000.,6.,7.,0xf7fafb);
        A.Block(0,-8.,48.,187.,4.,90.,0xc92a34);
        A.Block(0,-11.,48.,187.,2.,22.,0xffffff);
        A.Block(-29.,-11.,48.,22.,2.,90.,0xffffff);
        A.Block(0,-13.,48.,187.,2.,11.,0x1b365c);
        A.Block(-29.,-13.,48.,11.,2.,90.,0x1b365c);
    }
}

static void Shell(const FSet& H)
{
    // X in the arena increases west along the original road. A tighter
    // eastern end lets the 15 m gameplay gate sit on a straight side.
    constexpr double East=-7600., West=5700., Radius=3700., Eave=630., Rise=1270.;
    constexpr uint32 Steel=0x536274, Trim=0x394a5c, Ice=0xf9fcfe, Red=0xe53a3d;
    const auto P=[&](double X,double Y,double Z){return H.P(-X,Y,Z);};
    const auto Top=[&](double X,int32 J)
    {
        const double Angle=Turn*J/64.;
        return P(X,Radius*std::cos(Angle),Eave+Rise*std::sin(Angle));
    };
    const auto Skin=[&](const FVector& A,const FVector& B,const FVector& C,const FVector& D,int32 J)
    {
        H.B.Quad(A,B,C,D,Paint(0xb9b9b5,J%2?.97:1.));
        H.B.Quad(D,C,B,A,Paint(0xced3d3,J%2?.91:1.));
    };
    // Two-sided sheet roof and longitudinal purlins.
    for(int32 J=0;J<32;++J)
    {
        Skin(Top(East,J),Top(East,J+1),Top(West,J+1),Top(West,J),J);
        const FVector L=Top(East,J)-Up*17., R=Top(West,J)-Up*17.;
        H.Bar(L,R,7.,0x939fa8,5);
        for(int32 K=1;K<=2;++K)
        {
            const FVector D=(Top(East,J+1)-Top(East,J))*(K/3.);
            H.Bar(L+D+Up*13.,R+D+Up*13.,2.8,0x929ca0,4);
        }
    }
    for(int32 I=0;I<=14;++I)
    {
        const double X=East+(West-East)*I/14.;
        const auto Chord=[&](int32 J,double Drop)
        {
            const FVector A=Top(X,J);
            return A+(P(X,0,Eave)-A)*.032-Up*Drop;
        };
        for(int32 J=0;J<32;++J)
        {
            const FVector A=Chord(J,0),B=Chord(J+1,0),C=Chord(J+1,119.),D=Chord(J,119.);
            H.Bar(A,B,11.,Steel,5);
            H.Bar(D,C,12.,Steel,5);
            H.Bar(J%2 ? A:D,J%2 ? C:B,7.,Steel,5);
            if(J%2==0) H.Bar(A,D,5.,0x738092,4);
        }
        // Column bases stand outside the riding line and the open doorway.
        for(double Side:{-1.,1.})
        {
            if(Side<0. && X>-7200. && X<-5600.) continue;
            H.Block(-X,Side*3685.,300.,46.,28.,600.,Steel);
            H.Block(-X,Side*3680.,55.,65.,34.,110.,Trim);
        }
    }
    for(int32 I=-7;I<=5;++I)
    {
        for(int32 J=-2;J<=2;++J)
        {
            const double X=I*1000.,Y=J*1450.;
            const double Ht=Eave+Rise*std::sqrt(1.-Y*Y/(Radius*Radius));
            const double Z=Ht-216.;
            for(double K:{-63.,63.}) H.Bar(P(X+K,Y,Z),P(X+K,Y,Ht),2.8,Steel,4);
            H.Block(-X,Y,Z,182.,58.,21.,0x596575);
            H.Block(-X,Y,Z-11.,173.,54.,7.,0xf1eed7);
            for(double K:{-12.,12.}) H.Block(-X,Y+K,Z-16.,162.,16.,5.,0xfffffe);
        }
    }
    H.B.Quad(P(East,-Radius,-4.),P(West,-Radius,-4.),P(West,Radius,-4.),P(East,Radius,-4.),Paint(0x909ba3));
    // Two rounded ends. Steel half-arches converge on the end trusses.
    for(double Side:{-1.,1.})
    {
        const double X=Side<0.?East:West, Rx=Side<0.?1800.:3700.;
        const auto End=[&](int32 I,int32 J)
        {
            const double Az=Turn*(I/48.-.25), El=Turn*J/64.;
            return P(X+Rx*Side*std::cos(Az)*std::cos(El),
                     Radius*std::sin(Az)*std::cos(El),Eave+Rise*std::sin(El));
        };
        for(int32 I=0;I<24;++I)
        {
            const FVector A=End(I,0),B=End(I+1,0);
            const FVector D=A-Up*(Eave+4.),C=B-Up*(Eave+4.);
            if(Side>0.) H.B.Tri(P(X,0,-4.),D,C,Paint(0x909ba3));
            else H.B.Tri(P(X,0,-4.),C,D,Paint(0x909ba3));
            H.B.Quad(A,B,C,D,Paint(0x8594a4,I%2?1.:.96));
            H.B.Quad(D,C,B,A,Paint(0x8594a4,I%2?1.:.96));
            H.Bar(A,B,14.,Trim);
            H.Bar(D,C,16.,Trim);
            H.Bar(A,D,9.,Steel);
            H.Bar(A-Up*225.,B-Up*225.,15.,Red);
            for(int32 J=0;J<16;++J)
            {
                if(Side>0.) Skin(End(I,J),End(I+1,J),End(I+1,J+1),End(I,J+1),J);
                else Skin(End(I+1,J),End(I,J),End(I,J+1),End(I+1,J+1),J);
                if(I%3==0)
                {
                    const FVector Start=End(I,J)-Up*84.,Stop=End(I,J+1)-Up*84.;
                    H.Bar(Start,Stop,12.,Steel);
                    H.Bar(Start,End(I,J+1),5.,Steel,4);
                }
            }
        }
    }
    // Pale blue-grey cladding, deep red transom and window ribbons.
    const auto Wall=[&](double From,double To,double Side)
    {
        const double U=-(From+To)*.5,Width=To-From;
        H.Block(U,Side*3710.,262.,Width,20.,736.,0x9cabb5);
        H.Block(U,Side*3710.,45.,Width,28.,93.,Trim);
        H.Block(U,Side*3710.,557.,Width,32.,146.,0xc0c6c6);
        H.Block(U,Side*3710.,427.,Width,35.,31.,Red);
        H.Block(U,Side*3710.,620.,Width,44.,20.,Trim);
        const int32 Bays=FMath::Max(1,int32(Width/385.));
        const double Bay=Width/Bays;
        for(int32 J=0;J<Bays;++J)
        {
            const double C=-From-Bay*(J+.5);
            H.Block(C,Side*3710.,329.,Bay-17.,33.,140.,0x40566c);
            H.Block(C,Side*3710.,352.,Bay-28.,36.,76.,J%3?0x7496ab:0x668797);
            H.Block(C,Side*3710.,329.,8.,42.,140.,0xd1d8da);
            H.Block(C+Bay*.5,Side*3710.,300.,10.,42.,600.,0x738492);
        }
    };
    Wall(East,West,1.);
    Wall(East,-7150.,-1.);
    Wall(-5650.,West,-1.);
    // The portal is physically empty, including under the roof trusses.
    H.Block(6400.,-3710.,615.,1500.,42.,30.,Trim);
    for(double D:{-1.,1.})
    {
        H.Block(6400.+D*775.,-3710.,300.,49.,61.,600.,Trim);
        H.Block(6400.+D*768.,-3710.,300.,23.,65.,600.,0xf6b435);
    }
    H.Block(6400.,-3710.,610.,1500.,46.,18.,0xf6b435);
    // Bold fascia readable from both the ice and the entrance apron.
    for(double D:{-1.,1.})
    {
        const FSet Board=H.At(0,D>0.?3655.:-3760.,0);
        Board.Block(0,0,475.,2890.,30.,283.,0x223d59);
        Board.Block(0,-17.,355.,2890.,9.,27.,Red);
        TextLine(Board,TEXT("FOSENHALLEN"),0,-22.,415.,2540.,161.,Ice,.70);
    }
    // Along the long side the large fascia is above the rider's shoulder.
    // A race banner across the ice makes the hall name visible at the start.
    const FSet Banner=H.At(1800.,-1380.,668.,Turn*.25);
    Banner.Block(0,0,0,3560.,31.,355.,0x193454);
    Banner.Block(0,-18.,-155.,3560.,9.,33.,Red);
    Banner.Block(0,-18.,161.,3560.,9.,18.,0x9ad3ec);
    TextLine(Banner,TEXT("FOSENHALLEN"),0,-20.,-85.,2690.,208.,Ice,.74);
    for(double D:{-1.,1.})
    {
        const FSet Flag=Banner.At(1560.*D,-18.,9.);
        Flag.Block(0,0,0,315.,5.,210.,0xcc2739);
        Flag.Block(0,-4.,0,315.,5.,52.,Ice);
        Flag.Block(-50.,-4.,0,52.,5.,210.,Ice);
        Flag.Block(0,-8.,0,315.,5.,26.,0x1b365c);
        Flag.Block(-50.,-8.,0,26.,5.,210.,0x1b365c);
        const double Y=-1380.-D*1560.;
        const double TopZ=Eave+Rise*std::sqrt(1.-Y*Y/(Radius*Radius));
        H.Bar(P(-1800.,Y,840.),P(-1800.,Y,TopZ),4.,Trim);
    }
    Gallery(H);
}

static void Entrance(const FSet& H)
{
    // Glazed foyer on the forecourt side, away from the special race exit.
    const FSet A=H.At(0,-3740.,0);
    A.Block(0,-222.,-100.,4650.,500.,198.,0x797f81);
    A.Block(0,-169.,151.,3450.,357.,302.,0x5f7888);
    A.Block(0,-190.,307.,3590.,461.,24.,0x2c4056);
    A.Block(0,-420.,313.,3590.,11.,13.,0xe1473c);
    for(int32 J=-8;J<=8;++J)
    {
        const double X=J*198.;
        A.Block(X,-354.,151.,193.,13.,282.,J%3 ? 0x455e71:0x49687d);
        A.Block(X,-362.,242.,186.,6.,85.,0x8ba9b8);
        A.Block(X+97.,-369.,151.,9.,16.,296.,0xb7bdba);
        A.Block(X,-365.,197.,194.,8.,8.,0xc6c7be);
        if(J%4==0)
        {
            A.Block(X,-373.,121.,198.,13.,246.,0xa32933);
            for(double D:{-1.,1.})
            {
                A.Block(X+D*47.,-382.,124.,80.,12.,214.,0x3e566c);
                A.Block(X+D*14.,-393.,112.,6.,9.,69.,0xe1dccc);
            }
        }
    }
    for(int32 I=0;I<6;++I)
        A.Block(0,-492.-I*37.,-11.-I*17.,4650.,37.,19.,0xb1b2ab);
    for(double D:{-1.,1.})
    {
        const FSet BikeRail=A.At(1980.*D,-196.,0);
        for(int32 J=0;J<6;++J)
        {
            const double X=(J-2.5)*61.;
            const FVector L=BikeRail.P(X,-108.,78.),R=BikeRail.P(X,28.,78.);
            BikeRail.Bar(L,BikeRail.P(X,-108.,0),4.,0x53616b);
            BikeRail.Bar(R,BikeRail.P(X,28.,0),4.,0x53616b);
            BikeRail.Bar(L,R,4.,0x53616b);
        }
    }
}
}

static void BuildFosenhallen(const FScene& W)
{
    const FVector T=W.ForwardAt(0.).GetSafeNormal2D();
    const FVector R=FVector::CrossProduct(Up,T);
    FVector O=W.Centre(0.)+T*1000.+R*6900.;
    O.Z=850.;
    const HallStart::FSet Arena{W.Batch,O,-T,R};
    HallStart::Kiosk(W);
    HallStart::Shell(Arena);
    HallStart::Entrance(Arena);
}
