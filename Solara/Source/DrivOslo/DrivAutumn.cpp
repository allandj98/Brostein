#include "DrivAutumn.h"
#include "DrivRoadFrame.h"

#include "Math/RandomStream.h"
#include "ProceduralMeshComponent.h"
#include <cmath>

namespace DrivAutumn
{
constexpr int32 MaxFaces = 219000;
constexpr double Circle = 6.283185307179586;
static const FVector ZAxis(0.,0.,1.);

static FVector Direction(double Angle)
{
    return FVector(std::cos(Angle),std::sin(Angle),0.);
}

static uint8 Byte(double Value)
{
    return static_cast<uint8>(FMath::Clamp(Value+.5,0.,255.));
}

static FColor Tone(FColor C,double Gain)
{
    return FColor(Byte(C.R*Gain),Byte(C.G*Gain),Byte(C.B*Gain),255);
}

static FColor Colour(uint32 RGB)
{
    return FColor(static_cast<uint8>(RGB>>16),static_cast<uint8>((RGB>>8)&255u),
                  static_cast<uint8>(RGB&255u),255);
}

struct FAutumn
{
    FDrivRoadFrame Bank;
    FRandomStream Stream;
    TArray<FVector> Positions,Normals;
    TArray<FColor> Colours;
    TArray<int32> Faces;

    explicit FAutumn(const TArray<FVector>& Route) : Bank(Route),Stream(845529)
    {
        Positions.Reserve(3*MaxFaces);
        Normals.Reserve(3*MaxFaces);
        Colours.Reserve(3*MaxFaces);
        Faces.Reserve(3*MaxFaces);
    }

    double Random() { return Stream.FRand(); }
    int32 Remaining() const { return MaxFaces-Faces.Num()/3; }

    int32 Vertex(const FVector& P,const FVector& N,FColor C)
    {
        Normals.Add(N);
        Colours.Add(C);
        return Positions.Add(P);
    }

    void Face(int32 A,int32 B,int32 C)
    {
        Faces.Add(A);
        Faces.Add(C);
        Faces.Add(B);
    }

    void Tri(const FVector& A,const FVector& B,const FVector& C,FColor Lower,FColor Tip)
    {
        if (Remaining()<1) return;
        const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        const int32 I=Vertex(A,N,Lower);
        Vertex(B,N,Lower);
        Vertex(C,N,Tip);
        Face(I,I+1,I+2);
    }

    void Quad(const FVector& A,const FVector& B,const FVector& C,const FVector& D,
              FColor Lower,FColor Upper)
    {
        if (Remaining()<2) return;
        const FVector N=FVector::CrossProduct(C-A,D-B).GetSafeNormal();
        if (N.IsNearlyZero()) return;
        const int32 I=Vertex(A,N,Lower);
        Vertex(B,N,Lower);
        Vertex(C,N,Upper);
        Vertex(D,N,Upper);
        Face(I,I+1,I+2);
        Face(I,I+2,I+3);
    }

    void Limb(const FVector& A,const FVector& B,double R0,double R1,FColor C,int32 Sides)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector U=FVector::CrossProduct(Axis,std::abs(Axis.Z)>.92?FVector(1.,0.,0.):ZAxis).GetSafeNormal();
        const FVector V=FVector::CrossProduct(Axis,U);
        FVector Prev=U;
        for (int32 I=1; I<=Sides; ++I)
        {
            const double Angle=Circle*I/Sides;
            const FVector Next=U*std::cos(Angle)+V*std::sin(Angle);
            Quad(A+Prev*R0,A+Next*R0,B+Next*R1,B+Prev*R1,Tone(C,.83),C);
            Prev=Next;
        }
    }

    void Crown(const FVector& P,double W,double H,FColor C);
    void Tree(double D,double Side,double H,bool bBirch);
    void Groves();
    void Granite(const FVector& Base,double Radius,double H,double Angle);
    void Outcrops();
    void Fern(const FVector& Base,double Height);
    void Understorey();
    void Meadow();
    void Litter();

};

// Overlap irregular, asymmetric leaf clusters. Tapered sprays beyond the
// large forms break up the silhouette and give the crown translucent gaps.
void FAutumn::Crown(const FVector& P,double W,double H,FColor C)
{
    const double Phase=Random()*Circle;
    const FVector Cap=P+ZAxis*H+Direction(Phase)*(.19*W);
    const FVector Foot=P-ZAxis*(.72*H);
    const auto Rim=[&](double T)
    {
        const double Width=W*(.96+.18*std::sin(3.*T+Phase));
        return P+Direction(T)*Width+ZAxis*(H*(.08+.27*std::cos(2.*T+Phase)));
    };
    FVector A=Rim(Phase);
    for (int32 J=1; J<=7; ++J)
    {
        const double T=Phase+J*Circle/7.;
        const FVector B=Rim(T);
        const FColor Main=Tone(C,.82+Random()*.25);
        Tri(A,B,Cap,Main,Tone(Main,1.22));
        Tri(B,A,Foot,Tone(Main,.86),Tone(Main,.48));
        const FVector Tip=(A+B)*.5+Direction(T-.36)*(W*(.27+.33*Random()));
        const double Fall=H*(.05+.44*Random());
        Tri(A,B,Tip-ZAxis*Fall,Main,Tone(C,.72+.44*Random()));
        const FVector Sprig=B+(Cap-B)*.33;
        const FVector Cross=Direction(T+Circle*.25)*(.18*W);
        Tri(Sprig-Cross,Sprig+Cross,B+Direction(T)*(.2*W)+ZAxis*(.21*H),
            Tone(Main,.83),Tone(Main,1.19));
        A=B;
    }
}

void FAutumn::Tree(double D,double Side,double H,bool bBirch)
{
    static constexpr uint32 BirchTints[]={0xd5a433,0xdba542,0xb4ac47,0xe5bd58};
    static constexpr uint32 RowanTints[]={0xc04b24,0xd26b29,0xb44928,0xc8832d};
    const int32 Tint=Stream.RandRange(0,3);
    const FColor Leaves=Colour(bBirch?BirchTints[Tint]:RowanTints[Tint]);
    const FColor Bark=Colour(bBirch?0xdcd2bb:0x674435), Dark=Colour(0x48392e);
    if (!Bank.Fits(D,Side,H*.0032)) return;
    const FVector Base=Bank.Ground(D,Side)-ZAxis*24.;
    const double Phase=Circle*Random(), Width=H*(bBirch?.012:.016);
    const FVector Lean=Direction(Phase)*(.048*H);
    const FVector Joint=Base+ZAxis*(.36*H)+Lean*.29;
    const FVector Top=Base+ZAxis*(.91*H)+Lean;
    Limb(Base,Joint,Width*1.28,Width*.78,Bark,8);
    Limb(Joint,Top,Width*.83,Width*.19,Bark,6);
    for (int32 J=0; J<9; ++J)
    {
        const double T=.11+.096*J, A=Phase+2.4*J;
        const FVector Tangent=Direction(A+Circle*.25)*(Width*.47);
        const FVector Mark=Base+(Joint-Base)*T+Direction(A)*(Width*(1.28-.5*T));
        Tri(Mark-Tangent,Mark+Tangent,Mark+ZAxis*(Width*.34),Dark,Dark);
    }
    for (int32 J=0; J<7; ++J)
    {
        const double T=J/7., A=Phase+2.4*J;
        const FVector Branch=Joint+(Top-Joint)*(.03+T*.84);
        const FVector Axis=Direction(A);
        const double Reach=H*(bBirch?.125:.177)*(1.-T*.48);
        const FVector Elbow=Branch+Axis*(Reach*.63)+ZAxis*(H*.064);
        const FVector End=Elbow+Axis*(Reach*.37)+ZAxis*(H*(.093+.073*Random()));
        Limb(Branch,Elbow,Width*.51,Width*.28,Bark,4);
        Limb(Elbow,End,Width*.29,Width*.08,Dark,3);
        const double Radius=H*(.112+.033*Random())*(1.-T*.17);
        Crown(End,Radius,Radius*(bBirch?1.31:.92),Tone(Leaves,.8+T*.22));
        if (J%2==0)
        {
            const FVector Split=Elbow+Direction(A+1.27)*(Radius*.85)+ZAxis*(Radius*.38);
            Limb(Elbow,Split,Width*.19,Width*.055,Dark,3);
            Crown(Split,Radius*.58,Radius*.68,Tone(Leaves,.86+T*.23));
        }
    }
    Crown(Top,H*.116,H*.16,Tone(Leaves,1.07));
}

void FAutumn::Groves()
{
    // Thin the foreground toward the distant tower and expose the jump
    // on the left through the long approach from Holmenkollen.
    for (double ToGo=70.; ToGo<Bank.Length-10.;)
    {
        const double D=Bank.Length-ToGo;
        const double Side=Random()<.5?-1.:1.;
        if (!FDrivRoadFrame::Clearing(D,Side))
        {
            const bool bBirch=Random()<.57;
            const double H=540.+Random()*(bBirch?590.:342.);
            const double Offset=Side*(7.52+Random()*(D<2020.?1.5:3.1));
            Tree(D,Offset,H,bBirch);
        }
        const double Stride=ToGo<510.?11.2:(D<2020.?92.:32.);
        ToGo+=Stride*(.71+.58*Random());
    }
}

// Two sloping shelves and a split, rough bevel read as exposed granite
// instead of round boulders. The dark lower edge sinks into the cut bank.
void FAutumn::Granite(const FVector& Base,double Radius,double H,double Angle)
{
    const FVector Axis=Direction(Angle), Across=Direction(Angle+Circle*.25);
    const FVector Cap=Base+ZAxis*H+Axis*(Radius*.18);
    const FColor Stone=Tone(Colour(0x807d79),.79+.37*Random());
    const FColor Moss=Tone(Colour(0x8c913f),.73+.27*Random());
    constexpr int32 Count=7;
    FVector Lower[Count],Upper[Count],Lip[Count];
    for (int32 I=0; I<Count; ++I)
    {
        const double A=Circle*I/Count;
        const double X=std::cos(A), Y=std::sin(A);
        const FVector Out=(Axis*X+Across*(Y*.72))*(Radius*(.82+.24*Random()));
        const double Cut=H*(.52+.17*X+.18*Random());
        Lower[I]=Base+Out-ZAxis*(.74*H);
        Upper[I]=Base+Out*.88+ZAxis*Cut;
        Lip[I]=Base+Out*.73+ZAxis*(H*(.89+.08*X));
    }
    for (int32 I=0; I<Count; ++I)
    {
        const int32 J=(I+1)%Count;
        const FColor Wall=Tone(Stone,.69+.34*Random());
        Quad(Lower[I],Lower[J],Upper[J],Upper[I],Tone(Wall,.48),Wall);
        Quad(Upper[I],Upper[J],Lip[J],Lip[I],Tone(Stone,.83),Tone(Stone,1.18));
        const FColor Top=Random()<.38?Moss:Stone;
        Tri(Lip[I],Lip[J],Cap,Tone(Top,1.1),Tone(Top,.94));
    }
}

void FAutumn::Outcrops()
{
    for (double D=Bank.Length-87.; D>2000.; D-=25.+Random()*36.)
    {
        const double Side=Random()<.58?1.:-1.;
        if (FDrivRoadFrame::Clearing(D,Side)) continue;
        const double Size=.77+Random()*.7;
        for (int32 J=0; J<5; ++J)
        {
            const double U=D+J*1.41;
            const double Offset=Side*(6.15+.49*std::abs(J-2)+Random()*1.75);
            const double H=Size*(50.+Random()*148.);
            const FVector Forward=Bank.ForwardAt(U);
            const double A=std::atan2(Forward.Y,Forward.X);
            const double Radius=Size*(81.+Random()*50.);
            if (!Bank.Fits(U,Offset,Radius*.011)) continue;
            Granite(Bank.Ground(U,Offset),Radius,H,A);
        }
    }
}

void FAutumn::Fern(const FVector& Base,double Height)
{
    const double Start=Random()*Circle;
    const FColor Main=Colour(Random()<.58?0xa4a33f:0xc78332);
    for (int32 I=0; I<5; ++I)
    {
        const double A=Start+I*2.4;
        const FVector Axis=Direction(A), Cross=Direction(A+Circle*.25);
        const double H=Height*(.79+.35*Random());
        const FVector Stem=Base+Axis*(.32*H)+ZAxis*(.86*H);
        const FVector End=Base+Axis*(.98*H)+ZAxis*(.68*H);
        Tri(Base-Cross*1.1,Base+Cross*1.1,Stem,Tone(Main,.52),Main);
        Tri(Stem-Cross*(.12*H),Stem+Cross*(.12*H),End,Main,Tone(Main,1.19));
        for (int32 J=0; J<3; ++J)
        {
            const FVector V=Stem+(End-Stem)*(.23*J);
            const FVector Tip=V+Axis*(H*.36)-ZAxis*(.09*H);
            const FVector Spread=Cross*(H*(.23-.045*J));
            Tri(V,V+Axis*(H*.17),Tip+Spread,Main,Tone(Main,1.13));
            Tri(V+Axis*(H*.17),V,Tip-Spread,Main,Tone(Main,.93));
        }
    }
}

void FAutumn::Understorey()
{
    for (double D=Bank.Length-24.; D>0.; D-=4.4+Random()*8.)
    {
        if (Remaining()<86000) break;
        const double Side=Random()<.5?1.:-1.;
        if (FDrivRoadFrame::Clearing(D,Side)) continue;
        if (D<3460. && Side>0.) continue;
        const double Offset=4.84+Random()*1.43;
        if (!Bank.Fits(D,Offset*Side,.85)) continue;
        Fern(Bank.Ground(D,Offset*Side)-ZAxis*4.,27.+Random()*32.);
        if (Random()<.42)
        {
            if (!Bank.Fits(D+.72,(Offset+.85)*Side,.9)) continue;
            const FVector P=Bank.Ground(D+.72,(Offset+.85)*Side);
            const FColor Tint=Colour(Random()<.35?0xaa4c2c:0x797f30);
            Crown(P+ZAxis*22.,47.,42.,Tint);
            Crown(P+FVector(40.,0.,12.),32.,29.,Tone(Tint,1.14));
        }
    }
}

void FAutumn::Meadow()
{
    // Stratify tufts along both verges. Reserve room for broad fallen leaves
    // even when many of the larger shrubs were selected in this seed.
    const int32 Count=FMath::Clamp((Remaining()-17400)/8,0,10700);
    for (int32 J=0; J<Count; ++J)
    {
        const double D=(J+Random())*Bank.Length/Count;
        const double Side=(J%2)?1.:-1.;
        if (D<3460. && Side>0.) continue;
        const double A=Random(), Offset=Side*(3.83+1.79*A*A);
        if (!Bank.Fits(D,Offset,.33)) continue;
        const FVector P=Bank.Ground(D,Offset)-ZAxis*4.;
        const double Phase=Random()*Circle;
        const bool bOat=Random()<.17;
        const FColor ColourTip=Colour(bOat?0xe2b767:(std::sin(.078*D+Side)>.17?0xaba348:0x829145));
        const FColor Root=Tone(ColourTip,.43);
        const double H=16.+Random()*36.;
        for (int32 K=0; K<6; ++K)
        {
            const double T=Phase+K*2.4;
            const FVector Axis=Direction(T), Span=Direction(T+Circle*.25)*(1.05+.64*Random());
            const FVector A0=P+Axis*(1.7*K);
            const FVector End=A0+Axis*(H*(.14+K*.054))+ZAxis*(H*(1.05-.096*K));
            Tri(A0-Span,A0+Span,End,Root,Tone(ColourTip,.85+.29*Random()));
            if (K==0 && bOat)
            {
                const FVector Top=End+Axis*4.6+ZAxis*10.;
                const FColor Seed=Colour(0xecd096);
                Tri(End-Span*.54,End+Span*.54,Top,ColourTip,Seed);
                Tri(End+ZAxis*3.,Top,Top+Axis*3.4,Seed,Tone(Seed,.87));
            }
        }
    }
}

void FAutumn::Litter()
{
    static constexpr uint32 LeafColour[]={0xa8491f,0xac6025,0xd5852d,0xd8a63c,0xbe842e,0xd3b161};
    const int32 Groups=FMath::Min(1800,Remaining()/20);
    for (int32 J=0; J<Groups; ++J)
    {
        const double D=(J+Random())*Bank.Length/Groups;
        const double Side=J%2?1.:-1.;
        for (int32 I=0; I<10; ++I)
        {
            const double LocalD=D+Random()*1.8;
            const double A=Random();
            const FVector P=Bank.Ground(LocalD,Side*(3.51+.92*A*A))+ZAxis*1.35;
            const double Angle=Circle*Random(), Size=3.25+Random()*4.2;
            const FVector Axis=Direction(Angle)*Size, Width=Direction(Angle+Circle*.25)*(Size*.6);
            const FColor C=Colour(LeafColour[Stream.RandRange(0,5)]);
            const FVector Tip=P+Axis+ZAxis*1.9;
            Tri(P-Axis,Tip,P+Width+ZAxis*.9,C,Tone(C,1.15));
            Tri(Tip,P-Axis,P-Width+ZAxis*1.25,Tone(C,.77),C);
        }
    }
}

} // namespace DrivAutumn

void BuildDrivAutumn(UProceduralMeshComponent* Mesh,const TArray<FVector>& Path)
{
    if (!IsValid(Mesh) || !FDrivRoadFrame::IsUsable(Path)) return;

    DrivAutumn::FAutumn Grove(Path);
    if (Grove.Bank.Length>100.)
    {
        Grove.Groves();
        Grove.Outcrops();
    }
    Grove.Understorey();
    Grove.Meadow();
    Grove.Litter();
    const TArray<FVector2D> UV;
    const TArray<FProcMeshTangent> Tangents;
    Mesh->CreateMeshSection(0,Grove.Positions,Grove.Faces,Grove.Normals,UV,Grove.Colours,Tangents,false);
}
