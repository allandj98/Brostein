// Metric, deterministic scenery for the rolling 2 m road tiles. A face's
// normal points out of the building. Along the facade, Y reads left to right.
namespace DrivFlanders::Art
{
using Gfx=DrivAxarquia::Town::Geometry;
using V=FVector;
using C=FColor;
using DrivAxarquia::Town::Tone;
using DrivAxarquia::Town::Multiply;
static const V Up(0.,0.,1.);
static const C Sun=Tone(0xffd519),Ink=Tone(0x151825),Red=Tone(0xd32034),
    Snow=Tone(0xfaf6e9),Steel=Tone(0x98a2ab),Slate=Tone(0x404958),
    Sand=Tone(0xe1d1b4),Oak=Tone(0x5f3827),Glass=Tone(0x466674);

// Surface sampling stays continuous where the last tile wraps to the Markt.
struct Frame
{
    V P,X,Y;
    double W;
    V Edge(int Side,double Gap)const{return P+Y*((W+Gap)*Side)-Up*.078;}
};
static Frame At(const TArray<V>& Path,double S)
{
    const int Count=Path.Num()-1;
    const double T=FMath::Clamp(.5*S,0.,double(Count));
    const int I=FMath::Min(int(T),Count-1);
    const V P=FMath::Lerp(Path[I],Path[I+1],T-I)*.01;
    const V X=(Path[(I+1)%Count]-Path[(I+Count-1)%Count]).GetSafeNormal2D();
    return {P,X,V::CrossProduct(Up,X),Width(S)};
}

static void Face(Gfx& G,V O,V R,V H,V N,C Colour)
{
    G.Panel(O,R,H,N,Colour,Colour);
}

// A single-line display face for sponsors, shops and directional panels.
static const char* Glyph(TCHAR Ch)
{
    switch(Ch)
    {
    case '0': case 'O':return "020819596862501002";
    case '1':return "173930/1050";
    case '2':return "0719596765040060";
    case '3':return "091959676555/255564625000";
    case '4':return "5059/630339";
    case '5':case 'S':return "69190806546261501001";
    case '6':return "685919080210506163541405";
    case '7':return "096920";
    case '8':return "1406081959686654140310506354";
    case '9':return "011050616759190806155565";
    case 'A':return "003960/1454";
    case 'B':return "00095968665505/5564615000";
    case 'C':return "6859190801105061";
    case 'D':return "00094967624000";
    case 'E':return "69090060/0555";
    case 'F':return "000969/0555";
    case 'G':return "68591908011050616434";
    case 'H':return "0009/0555/6069";
    case 'I':return "1050/3039/1959";
    case 'J':return "1969615000";
    case 'K':return "0009/0369/2560";
    case 'L':return "090060";
    case 'M':return "0009346960";
    case 'N':return "00096069";
    case 'P':return "00095968655404";
    case 'Q':return "0219596862501002/4260";
    case 'R':return "00095968655404/3460";
    case 'T':return "0969/3930";
    case 'U':return "090110506169";
    case 'V':return "093069";
    case 'W':return "0910345069";
    case 'X':return "0960/0069";
    case 'Y':return "093469/3430";
    case 'Z':return "09690060";
    case '/':return "0069";
    case '-':return "0565";
    case '.':return "3031";
    case '\'':return "3937";
    case '&':return "60513106180939483604105065";
    default:return "";
    }
}

static void Label(Gfx& G,V O,V Y,V N,const FString& Name,double Span,double Height,C Paint,double Weight=.078)
{
    const FString Line=Name.Left(42).ToUpper();
    if(Line.IsEmpty())return;
    const double H=FMath::Min(Height,Span/(Line.Len()*.965));
    const double Pen=H*Weight;
    for(int J=0;J<Line.Len();++J)
    {
        const double Center=(J-(Line.Len()-1)*.5)*.965;
        auto Point=[&](int X,int Z){return O+Y*(H*(Center+(X-3.+(Z-4.5)*.06)/9.))+Up*((Z-4.5)*H/9.);};
        const char* S=Glyph(Line[J]);
        while(S[0] && S[1])
        {
            if(*S=='/'){++S;continue;}
            if(S[2] && S[2]!='/')
            {
                const V A=Point(S[0]-'0',S[1]-'0'),B=Point(S[2]-'0',S[3]-'0');
                const V Along=(B-A).GetSafeNormal();
                Face(G,(A+B)*.5,(B-A)*.5+Along*(Pen*.74),V::CrossProduct(N,Along)*Pen,N,Paint);
            }
            S+=2;
        }
    }
}

// Tapered polygonal shafts. Cap only where actually visible.
static void Shaft(Gfx& G,V A,V B,double R,double Top,C Paint,int Count=6,bool Cap=false)
{
    const V T=(B-A).GetSafeNormal(),U=V::CrossProduct(T,FMath::Abs(T.Z)>.8?V(0.,1.,0.):Up).GetSafeNormal();
    const V W=V::CrossProduct(T,U);
    auto Dir=[&](int I){const double Phi=UE_TWO_PI*I/Count;return U*std::cos(Phi)+W*std::sin(Phi);};
    V L=U;
    for(int I=1;I<=Count;++I)
    {
        const V D=Dir(I);
        if(Top>0.) G.Quad(A+L*R,A+D*R,B+D*Top,B+L*Top,L+D,Multiply(Paint,.86),Paint);
        else G.Tri(A+L*R,A+D*R,B,Paint,L+D);
        if(Cap && Top>0.)G.Tri(B+L*Top,B+D*Top,B,Paint,T);
        L=D;
    }
}

static void Ridge(Gfx& G,V O,V N,V Y,double W,double D,double Height,double Pitch,C Wall,C Roof)
{
    G.Box(O+Up*((Height-2.4)*.5),N*D,Y*W,Up*((Height+2.4)*.5),Wall);
    const V E=O+Up*Height;
    for(int S:{-1,1})
    {
        const V A=E+N*(D*S);
        G.Tri(A-Y*W,A+Y*W,A+Up*Pitch,Wall,N*S);
        const V End=E+Y*(S*(W+.17))-Up*.08;
        const V Half=N*(D+.18),Peak=E+Up*Pitch;
        G.Quad(End-Half,End+Half,Peak+Half,Peak-Half,Up,Multiply(Roof,.77),Roof);
        G.Box(End,Half,Y*.066,Up*.093,Slate);
    }
    // Only the long eaves of the terraced houses face the street along +Y.
    // Dormer cheeks meet the pitched plane. No rear wall or hidden box.
    if(Height>6. && Height<9.6 && W>4.6 && W<4.8 && Pitch>2.2 && Pitch<2.3)
    {
        const int Parcel=FMath::Abs(FMath::RoundToInt32(O.X*2.71+O.Y*1.37));
        if(Parcel%5<2)
        {
            const double Setback=W-1.19;
            const double Slope=(Pitch+.08)/(W+.17);
            const double Sill=Pitch-Setback*Slope;
            constexpr double Lintel=1.69;
            const V Front=E+Y*Setback+N*(Parcel%2?.48:0.);
            const V A=Front+Up*Sill,B=Front+Up*Lintel;
            const V Join=B-Y*(Setback-(Pitch-Lintel)/Slope);
            const V Peak=B+Up*.49;
            const C FramePaint=Parcel%3?Snow:Sand;
            G.Panel((A+B)*.5,N*.82,(B-A)*.5,Y,Multiply(FramePaint,.73),FramePaint);
            G.Tri(B-N*.82,B+N*.82,Peak,FramePaint,Y);
            for(int Side:{-1,1})
            {
                const V Out=N*Side,Offset=Out*.82;
                G.Tri(A+Offset,B+Offset,Join+Offset,Multiply(Wall,.81),Out);
                const V Lip=B+Out*.95+Y*.14-Up*.036;
                const V Crown=Peak+Y*.14+Up*.045;
                G.Quad(Lip,Crown,Crown-Y*(Setback+.14),Lip-Y*(Setback+.14),Up,Slate,Steel);
                G.Quad(Lip-Up*.076,Lip,Crown,Crown-Up*.076,Y,Ink,Slate);
            }
            const V Pane=(A+B)*.5+Y*.024;
            G.Panel(Pane,N*.657,Up*.424,Y,Ink,Glass);
            Face(G,Pane+Y*.021,N*.043,Up*.425,Y,FramePaint);
            Face(G,A+Y*.065+Up*.04,N*.87,Up*.06,Y,Slate);
        }
    }
}

static void Window(Gfx& G,V Center,V N,V Y,double W,double H,bool Warm,bool Split=true)
{
    // One palette per facade, stable across floors and when the tile reloads.
    // Tall museum panes, attic lights and the castle retain their own trim.
    const bool Terrace=Split && H>.8 && H<.85 && W>.47 && W<.56;
    const int Lot=Terrace?FMath::Abs(FMath::RoundToInt32(V::DotProduct(Center,N)*4.)):0;
    const int Bay=Terrace?FMath::Abs(FMath::RoundToInt32(V::DotProduct(Center,Y)*3.2+Center.Z*.65)):0;
    const C Trim=(Terrace && Lot%4==3)?Snow:Sand;
    const C Sky=(Terrace && Lot%3==1)?Tone(0x79939b):Glass;
    Face(G,Center,Y*(W+.088),Up*(H+.082),N,Trim);
    const V Q=Center+N*.016;
    G.Panel(Q,Y*W,Up*H,N,Warm?Tone(0xad693e):Ink,Warm?Tone(0xffcc7f):Sky);
    if(Split)
    {
        Face(G,Q+N*.008,Y*.025,Up*H,N,Snow);
        Face(G,Q+N*.012+Up*(H*.36),Y*W,Up*.024,N,Snow);
    }
    const V Sill=Q-Up*(H+.078);
    Face(G,Sill+N*(Terrace?.089:0.),Y*(W+.136),Up*.052,N,Steel);
    if(!Terrace)return;
    // Shallow limestone sill and painted shutters. Keep clearance between bays.
    Face(G,Sill+Up*.052+N*.04,Y*(W+.136),N*.049,Up,Trim);
    if(Lot%5==1)
    {
        const C Enamel=Lot%2?Tone(0x23504a):Tone(0x465a71);
        for(int Side:{-1,1})
        {
            const V Leaf=Center+N*.034+Y*((W+.342)*Side);
            G.Panel(Leaf,Y*.224,Up*(H+.023),N,Multiply(Enamel,.71),Enamel);
            Face(G,Leaf+N*.014,Y*.164,Up*(H-.112),N,Multiply(Enamel,1.26));
        }
    }
    else if(Bay%8==3)
    {
        // Geraniums over a tapered terracotta trough.
        const V Pot=Sill+N*.263-Up*.021;
        const V Top=Pot+Up*.081,Base=Pot-Up*.081-N*.033;
        G.Quad(Base-Y*.469,Base+Y*.469,Top+Y*.51,Top-Y*.51,N,Tone(0x773827),Tone(0xd2794e));
        for(int Side:{-1,1})
        {
            const V A=Base+Y*(Side*.469),B=Top+Y*(Side*.51);
            G.Quad(A,A-N*.217,B-N*.25,B,Y*Side,Tone(0x693726),Tone(0xa55537));
        }
        G.Panel(Top-N*.091+Up*.052,Y*.523,Up*.087-N*.055,N,Tone(0x28492b),Tone(0x7e9c46));
        const C Bloom=Bay%3?Tone(0xdc3446):Tone(0xffe5d7);
        for(int K=-1;K<=1;++K)
            Face(G,Top-N*.027+Up*(K?.124:.17)+Y*(K*.306),Y*.105+Up*(K*.033),Up*.074,N,Bloom);
    }
}

static void Arch(Gfx& G,V O,V N,V Y,double W,double H,C Fill)
{
    const V Base=O+Up*(H-W);
    Face(G,(O+Base)*.5,Y*W,Up*((H-W)*.5),N,Fill);
    for(int I=0;I<8;++I)
    {
        auto Pt=[&](int J){return Y*std::cos(J*UE_PI/8.)+Up*std::sin(J*UE_PI/8.);};
        const V A=Pt(I),B=Pt(I+1);
        G.Tri(Base,Base+A*W,Base+B*W,Fill,N);
        G.Quad(Base+A*W,Base+B*W,Base+B*(W+.13),Base+A*(W+.13),N,Sand,Sand);
    }
    for(int S:{-1,1})Face(G,(O+Base)*.5+Y*(S*(W+.064)),Y*.064,Up*((H-W)*.5),N,Sand);
}
}
