// Included by DrivValley.cpp, inside ValleyArt. Metres, positive Y on the
// rider's right. All scenery is built once. Each venue has independent bounds.
namespace EnebakkArt
{
using Span=FDrivValley::FSpan;
using Spectators=TArray<TWeakObjectPtr<UProceduralMeshComponent>>;
static const Tint Ink=Col(0x10283e),Blue=Col(0x205874),Snow=Col(0xfff9e8),
    Sun=Col(0xffcc16),Amber=Col(0xef9418),Red=Col(0xd42939),Metal=Col(0x929b9e);

// Broad, sloping race lettering. Digits share the original Tryvann distance
// board type. The same word can face down the road or across a side barrier.
static void Lettering(Batch& G,V O,V X,V Y,const char* Text,double Height,Tint Colour)
{
    int Count=0;
    double Advance=0.;
    auto Width=[](char C){return C==' '? .41 : C=='I'?.35:.83;};
    while(Text[Count]){Advance+=Width(Text[Count]);++Count;}
    double Left=-.5*Advance;
    for(int I=0;I<Count;++I){
        const char C=Text[I];
        const double W=Width(C);
        V Centre=O+Y*((Left+W*.5)*Height);
        Left+=W;
        if(C==' ')continue;
        if((C>='0' && C<='6') || C=='8' || C=='M' || C=='K'){
            DrivStreetArt::Shape Mesh;
            DrivSupporters::FBoard{Mesh}.Glyph(C,-17.6,-24.,1.,8.9,Colour);
            const int Start=G.P.Num();
            for(const V& Q:Mesh.P)
                G.Vertex(Centre+(Y*Q.Y+Z*(Q.Z-201.))*(Height/48.),-X,Colour);
            for(int K=0;K<Mesh.Id.Num();K+=3)
                G.Face(Start+Mesh.Id[K],Start+Mesh.Id[K+2],Start+Mesh.Id[K+1]);
            continue;
        }
        // Stroke pairs on a 6 by 9 grid. A slash lifts the pen.
        const char* Strokes="";
        switch(C){
        case '7': Strokes="096920";break;
        case 'A': case '@': Strokes="003960/1353";break;
        case 'B': Strokes="00094958675505/5564514000";break;
        case 'D': Strokes="00093967524000";break;
        case 'E': Strokes="69090060/0555";break;
        case 'I': Strokes="3039";break;
        case 'L': Strokes="090060";break;
        case 'O': Strokes="09294969600009";break;
        case 'N': Strokes="00096069";break;
        case 'R': Strokes="00094968655404/3460";break;
        case 'S': Strokes="691908065463514000";break;
        case 'T': Strokes="0969/3930";break;
        case 'U': Strokes="090210506269";break;
        case 'V': Strokes="093069";break;
        default: continue;
        }
        auto At=[&](int U,int H){return Centre+(Y*(U-3.+(H-4.5)*.082)+Z*(H-4.5))*(Height/10.6);};
        const double Line=Height*.081;
        for(int K=0;Strokes[K];){
            if(Strokes[K]=='/'){++K;continue;}
            if(Strokes[K+2] && Strokes[K+2]!='/'){
                V A=At(Strokes[K]-'0',Strokes[K+1]-'0'),B=At(Strokes[K+2]-'0',Strokes[K+3]-'0');
                const V Side=V::CrossProduct(-X,(B-A).GetSafeNormal());
                G.Panel((A+B)*.5,(B-A)*.5+(B-A).GetSafeNormal()*(Line*.68),Side*Line,Colour);
            }
            K+=2;
        }
        if(C=='@')for(int K=0;K<10;++K){
            const V Ring=At(3,12);
            auto Q=[&](int J,double Radius){
                const double Angle=UE_TWO_PI*J/10.;
                return Ring+(Y*std::cos(Angle)+Z*std::sin(Angle))*(Radius*Height);
            };
            G.Quad(Q(K,.14),Q(K,.055),Q(K+1,.055),Q(K+1,.14),Colour);
        }
    }
}

// A sampled section of the road apron, including camber, dropped kerbs and
// bank slope. Sample between successive rows for the fence legs and shoes.
struct Frame
{
    V O,X,Y;
    double Width,Left,Right;
    int Flags;
    V Lane(double D) const{
        return O+Y*D-Z*(.028*FMath::Square(FMath::Min(1.,std::abs(D)/3.35)));
    }
    V Edge(int Side,double Beyond) const{
        const V A=Lane(Width*Side)+Y*(Beyond*Side);
        const bool Walk=(Flags&32) && !(Flags&(Side<0?4096:8192));
        if(Walk && Beyond<1.84)return A+Z*(((Flags&512)?.023:.139)+.014+.030*Beyond/1.84);
        const double Slope=Side<0?Left:Right;
        return A+Z*(Slope*FMath::Clamp((Beyond-.47)/(14.-Width-.47),0.,1.)-.044*FMath::Min(1.,Beyond/.47));
    }
    bool Open(int Side)const{
        return !(Flags&(32|256|512|1024|2048|4096|8192|(Side<0?64:128)));
    }
};
struct Course
{
    const TArray<V>& Path;
    const TArray<Span>& Rows;
    double Length;
    USceneComponent* Root;
    UMaterialInterface* Mat;
    UMaterialInterface* Canopy;
    Spectators* Fans;
    Frame At(double Station)const{
        const double Point=FMath::Clamp(Station*.5,0.,double(Path.Num()-1));
        const int I=FMath::Min(int(Point),Path.Num()-2);
        int A=0,B=Rows.Num()-1;
        while(B>A+1){
            const int K=(A+B)/2;
            if(Rows[K].Index<=I)A=K;else B=K;
        }
        const Span& P=Rows[A];
        const Span& Q=Rows[B];
        const double U=FMath::Clamp((Point-P.Index)/FMath::Max(1,Q.Index-P.Index),0.,1.);
        const V O=FMath::Lerp(Path[I],Path[I+1],Point-I)*.01;
        const V X=(Path[FMath::Min(I+2,Path.Num()-1)]-Path[FMath::Max(I-1,0)]).GetSafeNormal2D();
        return {O,X,V::CrossProduct(Z,X),FMath::Lerp(P.Width,Q.Width,U),
            FMath::Lerp(P.Left,Q.Left,U),FMath::Lerp(P.Right,Q.Right,U),P.Flags};
    }
};

// The 22:16 cloth includes the white fimbriation on both sides. A common
// curved surface carries the three colours so they never fight for depth.
static void Norwegian(Batch& G,V Top,V Fly,double Width,double Phase)
{
    const V Cross=V::CrossProduct(Z,Fly);
    const int U[]={0,3,6,7,9,10,13,16,19,22};
    const int H[]={0,6,7,9,10,16};
    auto Cloth=[&](int I,int J){
        const double A=U[I]/22.,B=H[J]/22.;
        return Top+(Fly*A-Z*(B+.145*A*A)+Cross*(A*.135*std::sin(A*8.+B+Phase)))*Width;
    };
    for(int I=0;I<9;++I)for(int J=0;J<5;++J){
        const Tint C=I==3 || J==2?Col(0x102957):I==2 || I==4 || J==1 || J==3?Snow:Red;
        V A=Cloth(I,J),B=Cloth(I+1,J),D=Cloth(I+1,J+1),E=Cloth(I,J+1);
        G.Quad(A,B,D,E,C);G.Quad(E,D,B,A,C);
    }
}

static void Sail(Batch& G,V O,V X,V Y,double H,bool Gold)
{
    // Flexible feather flag with curved mast and a cutaway lower edge.
    const Tint Cloth=Gold?Sun:Ink,Accent=Gold?Ink:Sun;
    const V Bottom=O+Z*(H*.22);
    G.Pole(O-Z*.32,Bottom+Y*(.020*H),.033,.022,Metal);
    G.Box(O+Z*.043,X*.24,Y*.21,Z*.059,Ink);
    auto Pt=[&](double T,double S){
        const double Bend=FMath::Max(0.,(T-.80)*5.);
        const double D=.020+.148*Bend*Bend+S*(.173-.153*Bend*Bend);
        return Bottom+(Z*(.78*T+.066*S*(1.-T))+Y*D+X*(S*.028*std::sin(8.*T+O.X)))*H;
    };
    for(int J=0;J<16;++J){
        const double A=J/16.,B=(J+1)/16.;
        const Tint T=J==2 || J==4 || J==12 || J==13?Accent:Cloth;
        const V L=Pt(A,0.),R=Pt(A,1.),Q=Pt(B,1.),P=Pt(B,0.);
        G.Quad(L,R,Q,P,T);G.Quad(P,Q,R,L,T);
        G.Pole(L,P,.014,.014,Ink,4);
    }
}

static void Gantry(Batch& G,const Course& Route,double S,const char* Label,bool Finish,bool Start)
{
    const Frame F=Route.At(S);
    const V X=F.X,Y=F.Y,O=F.O;
    const double Reach=F.Width+.83;
    const Tint Fabric=Start?Ink:Sun,Print=Start?Snow:Ink;
    for(int Side:{-1,1}){
        const V Base=O+Y*(Reach*Side);
        // Soft column casing, anchor plate, ratchet ties and sleeve stripes.
        const V Foot=F.Edge(Side,.83);
        G.Box(Foot+Z*.07,X*.66,Y*.52,Z*.15,Ink);
        G.Pole(Foot-Z*.12,Base+Z*4.83,.438,.437,Fabric,16);
        for(int J=0;J<4;++J){
            const double T=.44+.305*J;
            G.Pole(Base+Z*T,Base+Z*(T+.13),.448,.448,J%2?Print:Amber,16);
        }
        for(int J=0;J<3;++J){
            const V A=Base-X*.452+Z*(2.03+.31*J);
            G.Quad(A-Y*.262,A+Z*.165,A+Y*.262,A-Z*.165,Print);
        }
        for(int K:{-1,1})G.Pole(Base+Z*3.81,Foot+X*(K*1.65)+Y*(Side*.42),.012,.012,Metal,4);
        if(Finish || Start){
            const V Mast=F.Edge(Side,1.58);
            G.Pole(Mast-Z*.45,Mast+Z*6.76,.055,.035,Metal,7);
            Norwegian(G,Mast+Z*6.71,(X*.41+Y*(Side*.91)).GetSafeNormal(),1.74,S+Side);
        }
    }
    const V Top=O+Z*4.91;
    G.Box(Top,X*.351,Y*(Reach+.42),Z*.72,Fabric);
    G.Pole(Top-Y*(Reach+.41)+Z*.72,Top+Y*(Reach+.41)+Z*.72,.35,.35,Fabric,12);
    G.Box(Top-Z*.652,X*.361,Y*(Reach+.42),Z*.067,Print);
    G.Box(Top-Z*.781,X*.207,Y*(Reach-.35),Z*.056,Metal);
    for(int I=-3;I<=3;++I)G.Box(Top-X*.16-Z*.836+Y*(.89*I),X*.10,Y*.15,Z*.059,Ink);
    const V Board=Top-X*.382+Z*.072;
    Lettering(G,Board,X,Y,Label,Finish?.79:.89,Print);
    for(int Side:{-1,1}){
        const V Badge=Board+Y*(Side*(Reach-1.02));
        G.Panel(Badge,Z*.36,Y*.913,Print);
        Lettering(G,Badge-X*.019,X,Y,"BROSTEIN",.245,Fabric);
        for(int J=0;J<3;++J)for(int K=0;K<2;++K)if((J+K)%2==0)
            G.Panel(Badge+Y*(Side*(1.016+K*.192))+Z*((J-1)*.195),Z*.098,Y*.097,Print);
    }
    if(Finish || Start){
        const V Crown=Top-X*.254+Z*1.106;
        G.Box(Crown,X*.158,Y*2.47,Z*.326,Ink);
        Lettering(G,Crown-X*.18,X,Y,"ENEBAKK RUNDT",.397,Sun);
    }
    if(!Finish && !Start)return;
    // Conform the finish paint to both the climb grade and road crown.
    const double Step=(F.Width-.22)/11.;
    for(int J=-11;J<11;++J)for(int K=0;K<3;++K){
        const Frame A=Route.At(S+(K-3)*.27),B=Route.At(S+(K-2)*.27);
        const double L=J*Step,R=(J+1)*Step;
        G.Quad(A.Lane(L)+Z*.029,B.Lane(L)+Z*.029,B.Lane(R)+Z*.029,A.Lane(R)+Z*.029,(K+J)%2?Snow:Ink);
    }
}

// Small groups share one culling cell. The front-row leaders use the same
// moving torso rigs as Tryvann. Other spectators clap, photograph or wave.
static void Oval(Batch& G,V P,V A,V B,V C,Tint T)
{
    const int First=G.P.Num();
    for(int I=0;I<=4;++I)for(int K=0;K<8;++K){
        const double Angle=K*UE_TWO_PI/8.,Latitude=(I-2)*UE_TWO_PI/8.;
        const V R=(A*std::cos(Angle)+B*std::sin(Angle))*std::cos(Latitude)+C*std::sin(Latitude);
        G.Vertex(P+R,R.GetSafeNormal(),T);
        if(!I)continue;
        const int L=First+(I-1)*8+K,H=First+(I-1)*8+(K+1)%8;
        if(I>1)G.Face(L,H,H+8);
        if(I<4)G.Face(L,H+8,L+8);
    }
}

static void Person(Batch& G,const Frame& F,int Side,int ID,double Depth)
{
    const double Scale=ID%9==2?.73:.93+.105*std::sin(ID*3.75);
    const V Feet=F.Edge(Side,Depth)-Z*.032;
    const V Forward=(-F.X*(.39+.23*std::sin(ID*2.))-F.Y*(Side*.74)).GetSafeNormal();
    const V Across=V::CrossProduct(Z,Forward);
    const V A=Forward*Scale,B=Across*Scale,H=Z*Scale;
    auto At=[&](double X,double Y,double T){return Feet+A*X+B*Y+H*T;};
    const Tint Jacket=DrivSupporters::Wardrobe[ID%9].Jacket;
    const Tint Skin=DrivSupporters::Wardrobe[ID%9].Skin;
    const Tint Hair=DrivSupporters::Wardrobe[ID%9].Hair;
    const Tint Trousers=ID%3?Ink:Col(0x42536a);
    const bool Camera=ID%5==0,Flag=ID%5==1;
    G.Pole(At(0,0,.83),At(.05,0,1.39),.145*Scale,.189*Scale,Jacket,8);
    G.Pole(At(.05,0,1.39),At(.055,0,1.488),.189*Scale,.091*Scale,Jacket,8);
    G.Pole(At(.05,0,1.44),At(.07,0,1.57),.069*Scale,.064*Scale,Skin);
    G.Pole(At(.145,0,.93),At(.238,0,1.39),.011,.012,Snow,4);
    Oval(G,At(.07,0,1.636),A*.104,B*.092,H*.135,Skin);
    Oval(G,At(.036,0,1.698),A*.101,B*.101,H*.102,Hair);
    if(ID%3){
        Oval(G,At(.06,0,1.748),A*.118,B*.103,H*.081,ID%2?Red:Snow);
        G.Panel(At(.164,0,1.724),A*.096,B*.091,ID%2?Red:Ink);
    }
    for(int D:{-1,1}){
        const double S=D*.135;
        const V Hip=At(0,.65*S,.91),Knee=At(.061+S*.38,S,.485),Foot=At(S*.66,S,.064);
        G.Pole(Hip,Knee,.094*Scale,.069*Scale,Trousers);
        G.Pole(Knee,Foot,.068*Scale,.046*Scale,Trousers);
        Oval(G,Foot+A*.055,A*.139,B*.067,H*.056,ID%2?Snow:Metal);
        Oval(G,At(.164,.043*D,1.654),A*.019,B*.034,H*.022,Ink);
        const V Shoulder=At(.05,.178*D,1.379);
        const V Elbow=Camera?At(.262,.259*D,1.227):
            At(.111,.404*D,(ID+D)%3==0?1.304:1.579);
        const V Hand=Camera?At(.326,.085*D,1.585):
            Elbow+A*(.141+.082*D)+B*(.079*D)+H*((ID+D)%3==0?.165:.259);
        G.Pole(Shoulder,Elbow,.084*Scale,.068*Scale,Jacket);
        G.Pole(Elbow,Hand,.07*Scale,.044*Scale,Jacket);
        G.Pole(FMath::Lerp(Elbow,Hand,.55),FMath::Lerp(Elbow,Hand,.71),.059*Scale,.055*Scale,Snow);
        Oval(G,Shoulder,A*.088,B*.084,H*.093,Jacket);
        Oval(G,Elbow,A*.071,B*.076,H*.071,Jacket);
        Oval(G,Hand,A*.048,B*.048,H*.061,Skin);
        if(Flag && D==1){
            const V Stick=H*.745+B*.28;
            G.Pole(Hand-Stick*.16,Hand+Stick,.012,.011,Snow,5);
            Norwegian(G,Hand+Stick,(Across+Forward*.26).GetSafeNormal(),.584*Scale,ID);
        }
    }
    if(Camera){
        G.Box(At(.338,0,1.61),A*.038,B*.116,H*.072,Ink);
        G.Pole(At(.36,0,1.61),At(.485,0,1.61),.059,.057,Metal,8);
        G.Panel(At(.488,0,1.61),B*.049,H*.047,Blue);
    }
}

static void Railing(Batch& G,const Course& R,double S,int Side,int I)
{
    const Frame F=R.At(S);
    const V A=R.At(S-1.385).Edge(Side,.35),B=R.At(S+1.385).Edge(Side,.35);
    const V X=F.Y*Side,Y=-F.X*Side;
    const Tint Cover=I%3?Ink:Sun,Print=I%3?Sun:Ink;
    for(V Leg:{A,B}){
        G.Pole(Leg-Z*.13,Leg+Z*1.11,.032,.032,Metal,5);
        G.Box(Leg+Z*.035,X*.292,Y*.057,Z*.043,Metal);
    }
    for(double H:{.19,1.09})G.Pole(A+Z*H,B+Z*H,.031,.031,Metal,6);
    for(int J=1;J<9;++J){
        const V O=FMath::Lerp(A,B,J/9.);
        G.Pole(O+Z*.19,O+Z*1.09,.015,.015,Metal,4);
    }
    const V O=(A+B)*.5-X*.046+Z*.616;
    const V Bar=(A-B)*(.49*Side);
    G.Panel(O,Z*.376,Bar,Cover);
    G.Panel(O-Z*.329-X*.012,Z*.042,Bar,Print);
    if(I%4!=3)Lettering(G,O+Z*.046-X*.023,X,Y,"BROSTEIN",.192,Print);
    else for(int J=-2;J<=2;++J){
        const V Tip=O+Y*(.42*J-.116*Side)-X*.025;
        for(int K:{-1,1}){
            const V End=Tip+Y*(.15*Side)+Z*(K*.19);
            G.Panel((Tip+End)*.5,V::CrossProduct(-X,(End-Tip).GetSafeNormal())*.048,(Tip-End)*.5,Print);
        }
    }
}

static void Gathering(Batch& G,const Course& R,double Station,int Side,int Count,int Seed,bool Rail)
{
    if(Rail)for(int I=-Count/2;I<=Count/2;++I)
        Railing(G,R,Station+2.8*I,Side,I+Count);
    FRandomStream Dice(Seed+7587);
    for(int I=0;I<Count*2;++I){
        const double S=Station+(I+.5-Count)*1.27+Dice.FRand()*.175;
        const Frame F=R.At(S);
        const int ID=Seed+I;
        if(I==Count && R.Fans && (Rail || Seed%5==1)){
            const V Axis=(F.X*.54+F.Y*(Side*.85)).GetSafeNormal();
            Spectator(R.Root,R.Mat,{9,F.Edge(Side,1.06),std::atan2(Axis.Y,Axis.X),
                       double(ID%9),.98,0.,FString()},*R.Fans);
        }else Person(G,F,Side,ID,.99+Dice.FRand()*.45);
    }
}

// A lightweight race tent with scalloped valance, bottles and trestle.
static void Feed(Batch& G,const Frame& F,int Side)
{
    const V X=F.X,Y=F.Y,O=F.Edge(Side,3.67);
    auto P=[&](int I){return O+X*(I==0 || I==3?-1.76:1.76)+Y*(I<2?-1.63:1.63);};
    const V Apex=O+Z*3.29;
    for(int J=0;J<4;++J){
        const V A=P(J)+Z*2.41,B=P((J+1)%4)+Z*2.41;
        G.Pole(P(J)-Z*.58,A,.042,.038,Metal);
        G.Tri(A,B,Apex,J%2?Sun:Snow);
        G.Tri(B,A,Apex,Amber);
        G.Quad(A-Z*.267,B-Z*.267,B,A,Ink);
        for(int K=0;K<7;++K){
            const V L=FMath::Lerp(A,B,K/7.)-Z*.267;
            const V D=FMath::Lerp(A,B,(K+1)/7.)-Z*.267;
            G.Tri(L,(L+D)*.5-Z*.112,D,K%2?Snow:Sun);
        }
    }
    Lettering(G,O-X*1.782+Z*2.28,X,Y,"BROSTEIN",.105,Snow);
    const V T=F.Edge(Side,2.38)+Z*.828;
    G.Box(T,X*1.46,Y*.402,Z*.045,Snow);
    for(int K:{-1,1})for(int J:{-1,1})
        G.Pole(T+X*(K*1.32)+Y*(J*.31)-Z*1.17,T+X*(K*1.18)+Y*(J*.29),.032,.032,Metal,5);
    for(int I=-7;I<=7;++I)for(int J:{-1,1}){
        const V A=T+X*(I*.144)+Y*(J*.16);
        G.Pole(A+Z*.042,A+Z*.231,.049,.047,I%2?Sun:Snow,6);
        G.Pole(A+Z*.231,A+Z*.268,.048,.024,Ink,6);
    }
}

// Folded panels stay readable on the approach. The rear casing carries
// no number since it would count the wrong way on a parallel stretch.
static void Marker(Batch& G,const Frame& F,int Side,const char* Label)
{
    const V X=F.X,Y=F.Y;
    const V Base=F.Edge(Side,1.62),Mid=Base+Z*1.83;
    for(int J:{-1,1}){
        const V A=Base+Y*(.67*J);
        G.Pole(A-Z*.42,A+Z*1.85,.038,.034,Metal);
        G.Box(A+Z*.045,X*.36,Y*.19,Z*.063,Ink);
    }
    G.Box(Mid,X*.068,Y*1.07,Z*.664,Ink);
    G.Panel(Mid-X*.078-Z*.119,Z*.493,Y*1.026,Sun);
    Lettering(G,Mid-X*.093-Z*.119,X,Y,Label,.52,Ink);
    Lettering(G,Mid-X*.085+Z*.514,X,Y,"BROSTEIN",.098,Snow);
    for(int J:{-1,1})G.Panel(Mid-X*.089+Z*.52+Y*(J*.67),Z*.026,Y*.239,Sun);
}

// The arrow is picked from the signed change in heading, not from a
// hard-coded list of left/right turns. Use the road before the bend.
static void Arrow(Batch& G,const Frame& F,int Turn)
{
    const int Side=Turn<0?1:-1;
    const V P=F.Edge(Side,.77),O=P+Z*1.51,X=F.X,Y=F.Y;
    G.Pole(P-Z*.28,O,.043,.035,Metal);
    G.Box(O,X*.057,Y*.487,Z*.427,Ink);
    G.Panel(O-X*.066,Z*.389,Y*.448,Sun);
    const V Tip=O-X*.088+Y*(Turn*.365);
    G.Panel(O-X*.086-Y*(Turn*.126),Z*.077,Y*.222,Ink);
    for(int K:{-1,1}){
        V D=Tip-Y*(Turn*.311)+Z*(K*.248);
        G.Panel((D+Tip)*.5,(D-Tip)*.515,V::CrossProduct(-X,(D-Tip).GetSafeNormal())*.083,Ink);
    }
}

static void Directions(const Course& R)
{
    // One signed direction change per junction. A series of small kinks
    // or a roundabout gets one warning instead of a wall of arrows.
    double Last=-1000.;
    for(double S=160.;S<R.Length-160.;S+=10.){
        if(S-Last<370.)continue;
        const Frame In=R.At(S-15.),Out=R.At(S+19.);
        const double Dot=V::DotProduct(In.X,Out.X);
        if(Dot>.64 || Dot<-.85)continue;
        const Frame SignSite=R.At(S-39.);
        if(SignSite.Flags&(256|512|1024|2048|4096|8192))continue;
        bool Busy=false;
        for(double D:{70000.,60000.,50000.,40000.,30000.,20000.,10000.,5000.,3000.,2000.,1000.,500.,300.,200.})
            if(std::abs((R.Length-S+39.)-D)<60.)Busy=true;
        if(Busy)continue;
        Batch G;
        Arrow(G,SignSite,V::CrossProduct(In.X,Out.X).Z>0.?1:-1);
        G.Submit(R.Root,R.Mat,282.);
        Last=S;
    }
}

// Select a quiet, continuous open bank with shallow slopes and no
// crossings or kerbs. Search a second time on the opposite side if needed.
static double Meadow(const Course& R,double Site,int& Side,double Reach)
{
    for(int Pass=0;Pass<2;++Pass){
        for(int I=0;I<96;++I){
            const double S=Site+((I%2)?1.:-1.)*12.*((I+1)/2);
            const Frame Centre=R.At(S);
            const V Point=Centre.Edge(Side,Reach);
            bool OK=true;
            for(int J=-5;J<=5;++J){
                const Frame F=R.At(S+J*2.);
                if(!F.Open(Side) || V::DotProduct(Centre.X,F.X)<.972 ||
                   std::abs(F.Edge(Side,Reach).Z-Point.Z)>.52 ||
                   std::abs(Side>0?F.Right:F.Left)>.96){OK=false;break;}
            }
            if(OK)return S;
        }
        Side=-Side;
    }
    return -1.;
}

static void Field(const Course& R,double Site,int Side,int Kind)
{
    const double S=Meadow(R,Site,Side,4.65);
    if(S<0.)return;
    Batch G,Plants;
    const Frame F=R.At(S);
    const int Count=Kind==0?5:3;
    for(int I=0;I<Count;++I){
        const Frame Row=R.At(S+(I-(Count-1)*.5)*(Kind==0?2.2:4.6));
        const V O=Row.Edge(Side,3.27+.69*(I%4));
        const double Angle=std::atan2(Row.X.Y,Row.X.X)+(I%2?3.01:0.)+.51*std::cos(S+.81*I);
        Animal(R.Root,R.Mat,{8,O-Z*.035,Angle,double(Kind),.5+.445*std::sin(I+S),
                             I==1?0.:1.,FString()});
    }
    V Last=V::ZeroVector;
    for(int I=-5;I<=5;++I){
        const V A=R.At(S+I*2.).Edge(Side,1.56);
        G.Pole(A-Z*.19,A+Z*.89,.058,.049,Col(0x7a5d40));
        G.Pole(A+Z*.87,A+Z*.98,.051,.035,Snow);
        if(I>-5)for(double H:{.42,.81})G.Pole(Last+Z*H,A+Z*H,.022,.022,Col(0xac936b),4);
        Last=A;
    }
    if(R.Canopy)for(int I=0;I<72;++I){
        const Frame Row=R.At(S+I*.285-10.);
        const V O=Row.Edge(Side,1.28+.93*std::cos(.84*I))-Z*.039;
        const double H=.27+.105*std::sin(1.52*I);
        for(int J=0;J<2;++J)
            OsloTuft(Plants,O,Dir(2.3*I+1.53*J)*.36,Z*H,8+I%3,0xa4b56e,.89,.27);
        if(I%3==0)OsloTuft(Plants,O,F.X*.345,Z*(H+.17),I%2?14:13,0xe4dfca,1.,.34);
    }
    G.Submit(R.Root,R.Mat,260.);
    if(R.Canopy)Plants.Submit(R.Root,R.Canopy,144.);
}

static void Venue(const Course& R,double Station,bool Finish)
{
    Batch G;
    const double Approach=Finish?-1.:1.;
    Gantry(G,R,Station,Finish?"M@L":"START",Finish,!Finish);
    for(int Side:{-1,1}){
        Gathering(G,R,Station+Approach*12.,Side,5,Finish?33+Side:19+Side,true);
        if(Finish)Gathering(G,R,Station-38.,Side,4,71+Side,true);
        for(int I=0;I<(Finish?6:4);++I){
            const Frame F=R.At(Station+Approach*(3.8+I*8.33));
            Sail(G,F.Edge(Side,1.74),F.X,F.Y*Side,4.28-.29*(I%2),I%2==0);
        }
        for(int I=0;I<6;++I)
            Railing(G,R,Station+Approach*(21.+2.80*I),Side,I);
        const Frame T=R.At(Station+Approach*24.36);
        const V P=T.Edge(Side,1.05);
        G.Pole(P-Z*.4,P+Z*4.79,.044,.032,Metal,8);
        Norwegian(G,P+Z*4.75,(T.X*.42+T.Y*Side).GetSafeNormal(),1.466,Side+.09*Station);
    }
    G.Submit(R.Root,R.Mat,716.);
}

static void Run(const Course& R)
{
    // Keep the starting arch visible in the standard chase view.
    Venue(R,12.,false);
    Venue(R,R.Length,true);
    struct Distance { int Remaining; const char* Caption; };
    constexpr Distance Steps[]={{70000,"70 KM"},{60000,"60 KM"},{50000,"50 KM"},
        {40000,"40 KM"},{30000,"30 KM"},{20000,"20 KM"},{10000,"10 KM"},{5000,"5 KM"},{3000,"3 KM"},
        {2000,"2 KM"},{1000,"1 KM"},{500,"500 M"},{300,"300 M"},{200,"200 M"},{100,"100 M"},{50,"50 M"}};
    for(const auto& Step:Steps){
        const double S=R.Length-Step.Remaining;
        const bool Arch=Step.Remaining==10000 || Step.Remaining==1000;
        Batch G;
        if(Arch)Gantry(G,R,S,Step.Caption,false,false);
        for(int Side:{-1,1}){
            if(!Arch)Marker(G,R.At(S),Side,Step.Caption);
            if(Arch || Step.Remaining==5000)for(int I=0;I<3;++I){
                const Frame F=R.At(S-4.-I*6.);
                Sail(G,F.Edge(Side,1.59),F.X,F.Y*Side,3.96,I%2==0);
            }
        }
        if(Arch)Gathering(G,R,S+10.,1,3,Step.Remaining/37,true);
        G.Submit(R.Root,R.Mat,Arch?730.:405.);
    }
    Directions(R);
    for(double S:{4170.,12504.,21242.,31440.,38020.,45480.,53036.,62048.,68570.,R.Length-4420.,R.Length-358.}){
        Batch G;
        const int Seed=int(S)/14;
        const int Side=Seed%2?1:-1;
        Gathering(G,R,S,Side,3,Seed,false);
        const Frame F=R.At(S-6.);
        const V O=F.Edge(Side,1.17);
        G.Pole(O-Z*.28,O+Z*3.86,.038,.024,Metal);
        Norwegian(G,O+Z*3.83,(F.X*.38+F.Y*Side).GetSafeNormal(),1.31,S);
        G.Submit(R.Root,R.Mat,280.);
    }
    for(double Site:{27800.,48400.}){
        int Side=1;
        const double S=Meadow(R,Site,Side,3.67);
        if(S<0.)continue;
        Batch G;
        Feed(G,R.At(S),Side);
        Gathering(G,R,S+5.,Side,2,int(S)/7,false);
        const Frame F=R.At(S-6.);
        Sail(G,F.Edge(Side,1.29),F.X,F.Y*Side,4.02,true);
        G.Submit(R.Root,R.Mat,350.);
    }
    Field(R,24520.,1,0);Field(R,30480.,-1,1);Field(R,34590.,1,2);
    Field(R,43280.,-1,0);Field(R,50310.,1,1);Field(R,53912.,-1,2);
}
}

static void EnebakkRace(USceneComponent* Root,UMaterialInterface* Mat,UMaterialInterface* Canopy,
                        const TArray<V>& Path,const TArray<FDrivValley::FSpan>& Rows,
                        EnebakkArt::Spectators* Fans=nullptr)
{
    if(!Root || !Mat || Path.Num()<37000 || Rows.Num()<2)return;
    EnebakkArt::Run({Path,Rows,(Path.Num()-1)*2.,Root,Mat,Canopy,Fans});
}
