// Included in DrivScenery::Fosen. The exposed upper slopes have a low
// canopy broken by gaps of stone. Positions come from the same triangulated
// surface as the road cutting. Metres along the path, centimetres in a plant.
namespace Heath
{
struct FPlanting
{
    const FScene& W;
    FBatch& B;
    FRandomStream Random;
    const int32 First;

    explicit FPlanting(const FScene& Scene)
        : W(Scene),B(Scene.Batch),Random(4837350),First(B.Indices.Num()) {}

    double R() { return double(Random.FRand()); }
    int32 Used() const { return (B.Indices.Num()-First)/3; }

    // A common lean links neighbouring shoots. A smaller, faster variation
    // keeps leaves in a single tussock from tilting like parallel cards.
    static FVector Breeze(const FVector& P)
    {
        return Radial(-.51+.67*std::sin(.00117*P.X+.00063*P.Y)
                         +.23*std::sin(.00452*P.Y-.00239*P.X));
    }

    // Thin leaves and flower spikes are two-sided. Reusing the vertices
    // gives both faces the same soft skylight, including on the way down.
    void Leaf(FVector Root,FVector Tip,FVector Half,FColor Low,FColor High)
    {
        const FVector N=(Up+Half.GetSafeNormal()*.18).GetSafeNormal();
        const int32 V=B.Vertex(Root-Half,N,Low);
        B.Vertex(Root+Half,N,Low);
        B.Vertex(Tip,Up,High);
        B.Face(V,V+1,V+2);
        B.Face(V+1,V,V+2);
    }

    void Flower(const FVector& Tip,double Size,FColor Petal)
    {
        const double Phase=R()*Turn;
        const FVector X=Radial(Phase),Y=FVector::CrossProduct(Up,X);
        const int32 Centre=B.Vertex(Tip,Up,Paint(0xffc554));
        // Four flared petals with a warm throat and an uneven rim.
        for(int32 I=0;I<4;++I)
        {
            const FVector D=I<2 ? X*(1.-I*2.) : Y*(5.-I*2.);
            const FVector Across=FVector::CrossProduct(Up,D);
            const FVector End=Tip+D*Size+Up*(Size*(.12+.5*R()));
            const int32 K=B.Vertex(End-Across*(Size*.5),Up,Petal);
            B.Vertex(End+Across*(Size*.5),Up,Petal);
            B.Face(Centre,K,K+1);
            B.Face(Centre,K+1,K);
        }
    }

    void Tussock(const FVector& P,double Scale,bool bFlower)
    {
        const FVector Wind=Breeze(P);
        const FColor Root=Paint(0x827037);
        const double Dry=.28*R()+.72*GroundPatch(P.X*.004,P.Y*.004);
        const FColor Light=Mix(Paint(0x9caa4c),Paint(0xe9be73),Dry);
        const FColor Straw=Mix(Paint(0x809543),Paint(0xd1ac60),Dry);
        const double Phase=Turn*R();
        const int32 Count=7+int32(7.*R());
        for(int32 J=0;J<Count;++J)
        {
            const FVector D=Radial(Phase+J*2.39996+.28*R());
            const FVector Cross=FVector::CrossProduct(Up,D);
            const double H=Scale*(.49+.79*R());
            const FVector Base=P+D*(Scale*(.06+.37*R()))-Up*6.;
            const FVector Tip=Base+Up*H+Wind*(H*(.18+.43*R()))+D*(H*(.28+.51*R()));
            const FVector Half=Cross*(1.45+R()*1.66);
            const FColor Highlight=Shade(Light,.78+.37*R());
            if(J%4==0)
            {
                // Bend the larger blades towards the prevailing wind.
                const FVector Bend=Base+(Tip-Base)*.54+Up*(.23*H)-Wind*(.08*H);
                const FVector Edge=Half*.73;
                const int32 I=B.Vertex(Base-Half,Up,Root);
                B.Vertex(Base+Half,Up,Root);
                B.Vertex(Bend-Edge,Up,Straw);
                B.Vertex(Bend+Edge,Up,Straw);
                B.Vertex(Tip,Up,Highlight);
                B.Face(I,I+1,I+2); B.Face(I+2,I+1,I);
                B.Face(I+1,I+3,I+2); B.Face(I+2,I+3,I+1);
                B.Face(I+2,I+3,I+4); B.Face(I+4,I+3,I+2);
            }
            else Leaf(Base,Tip,Half,Root,Highlight);
        }
        const int32 Stems=bFlower ? 3 : (R()<.34 ? 2 : 0);
        const FColor Petal=R()<.73 ? Paint(0xfff5db) : Paint(0xfbd055);
        for(int32 I=0;I<Stems;++I)
        {
            const FVector D=Radial(Phase+I*2.4);
            const FVector Cross=FVector::CrossProduct(Up,D);
            const FVector RootPoint=P+D*(Scale*.31)-Up*5.;
            const FVector Top=RootPoint+Up*(Scale*(1.08+.41*R()))+Wind*(Scale*.36)+D*(Scale*.24);
            Leaf(RootPoint,Top,Cross*1.1,Straw,Light);
            if(bFlower)Flower(Top,2.1+1.62*R(),Petal);
            else Leaf(Top-Up*2.,Top+Wind*5.+Up*9.,Cross*1.78,Straw,Paint(0xefd493));
        }
    }

    // Multiple forked shoots emerge from each woody cushion. Flowering
    // tips sit in irregular groups above the foliage, never on lone poles.
    void Spray(const FVector& P,const FVector& Wind,double H,FColor Green,FColor Bud,bool bBloom)
    {
        const double Phase=R()*Turn;
        const int32 Sprigs=3+int32(R()*3.);
        for(int32 J=0;J<Sprigs;++J)
        {
            const FVector D=Radial(Phase+J*2.4);
            const FVector Side=FVector::CrossProduct(Up,D);
            const FVector Foot=P+D*(H*.21)-Up*(H*.35);
            const FVector Fork=P+Wind*(H*.23)+D*(H*(.33+.34*R()))+Up*(H*(.27+.59*R()));
            const FColor Tip=Shade(Green,.96+.38*R());
            Leaf(Foot,Fork,Side*(H*.265),Shade(Green,.52),Tip);
            const FVector Peak=Fork+Up*(H*(.31+.34*R()))+Wind*(.27*H);
            const bool bOpen=bBloom && R()<.81;
            const FColor Hue=bOpen ? Shade(Bud,.86+.36*R()) : Tip;
            Leaf(Fork-(Fork-Foot)*.31,Peak,Side*(H*.143),bOpen ? Mix(Green,Hue,.49) : Green,Hue);
            if(J==0 || bOpen)
            {
                const FVector Branch=Fork+Side*(H*.39)+Wind*(H*.17)+Up*(H*.26);
                Leaf(Fork-Up*3.,Branch,D*(H*.118),Green,Hue);
            }
        }
    }

    void Drift(double S,double Sign,bool bClose,bool bOuter)
    {
        const double HalfLength=(.84+2.14*R())*(bOuter ? 2.18 : 1.);
        const double Radius=(.41+.64*R())*(bOuter ? 1.85 : 1.);
        S=FMath::Clamp(S,7350.+HalfLength+.55,9528.-HalfLength-.55);
        // On the inside of the upper hairpin the return leg comes close
        // enough that a full-width sweep would grow across the gravel.
        const bool bSwitchback=Sign<0. && S>8840. && S<8990.;
        const double Outer=bSwitchback ? 5.62+1.12*R() : 7.5+11.*R();
        const double Inner=bClose ? 2.25+R()*R()*1.47 : (bOuter ? Outer : 3.92+3.12*R());
        const double Offset=Inner+Radius;
        const FVector P=W.Ground(S,Sign*Offset);
        const FVector Wind=Breeze(P);
        const double Warm=GroundPatch(P.X*.00122,P.Y*.00122);
        const double Field=GroundPatch(P.X*.00041+13.,P.Y*.00041-9.);
        const bool bBloom=.56*Field+.44*R()>.53;
        const FColor Green=Mix(Paint(0x465730),Paint(0x875535),Ease((Warm-.29)*1.9));
        const FColor Bud=Mix(Paint(0x794577),Paint(0xe395be),.68*R()+.32*Warm);
        const FColor Foliage=Mix(Green,Paint(0x9e9c4d),.43*R());
        const FColor Crown=bBloom ? Mix(Foliage,Bud,.54) : Shade(Foliage,1.16);
        const FColor Base=Mix(Paint(0x483b2c),Green,.24);
        const double Height=(10.+15.*R())*(bOuter ? 1.25 : 1.);
        const double Phase=Turn*R();
        const double Slant=R()*1.34-.67;
        const int32 Rows=bOuter ? 6 : 7+int32(4.*R());
        int32 Previous[4]={};
        for(int32 I=0;I<=Rows;++I)
        {
            const double T=double(I)/Rows;
            const double Span=std::sin(T*Turn*.5);
            const double Waist=(.36+.63*Span)*(.82+.38*R());
            const double V=Offset+Radius*(Slant*(T-.5)+.28*std::sin(7.*T+Phase));
            const double U=S+HalfLength*(2.*T-1.);
            const double Amplitude=Height*(.62+.55*R())*(.56+.44*Span);
            int32 Current[4]={};
            FVector Shoot=P;
            for(int32 J=0;J<4;++J)
            {
                const bool bEdge=J==0 || J==3 || I==0 || I==Rows;
                const double Lateral=(2.*J/3.-1.+.21*(R()-.5))*Radius*Waist;
                const double Side=Sign*FMath::Max(2.18,V+Lateral);
                const double Along=FMath::Clamp(U+HalfLength*(R()-.5)*.65/Rows,7350.,9528.);
                const FVector Soil=W.Ground(Along,Side);
                const double H=bEdge ? -8. : Amplitude*(.58+.61*R());
                const double Flush=.44+.53*R();
                const FColor C=bEdge ? Base : Shade(Mix(Foliage,Crown,Flush),.74+.54*R());
                const FVector Q=Soil+Up*H+Wind*(bEdge ? 0. : H*.26);
                const FVector N=(Up+W.Right(Along)*(Sign*(J-1.5)*.29)+Wind*(R()*.32-.21)).GetSafeNormal();
                Current[J]=B.Vertex(Q,N,C);
                if(J==1+I%2)Shoot=Q;
            }
            if(I>0)
            {
                for(int32 J=0;J<3;++J)
                {
                    const int32 A=Previous[J],D=Previous[J+1],C=Current[J+1],E=Current[J];
                    if(Sign>0.){B.Face(A,E,C);B.Face(A,C,D);}
                    else {B.Face(A,C,E);B.Face(A,D,C);}
                }
            }
            for(int32 J=0;J<4;++J)Previous[J]=Current[J];
            if(I>0 && I<Rows && !bOuter && R()<(bClose ? .61 : .32))
                Spray(Shoot,Wind,13.+10.*R(),Foliage,Bud,bBloom);
        }
    }

    void Sow(double Low,double High,int32 Limit)
    {
        // Interleave both verges and depths inside small sections. Additional
        // triangles at the crest increase individual plant detail and cover,
        // without gradually exhausting the mesh on just one side.
        const int32 Begin=Used();
        const int32 Blocks=1+int32((High-Low)/32.);
        for(int32 Block=0;Block<Blocks;++Block)
        {
            const double From=Low+(High-Low)*Block/Blocks;
            const double To=Low+(High-Low)*(Block+1)/Blocks;
            const int32 Goal=Begin+(Limit-Begin)*(Block+1)/Blocks;
            int32 Step=0;
            const double FirstSide=R()<.5 ? -1. : 1.;
            const double Phase=R();
            while(Used()<Goal && Used()<204600 && B.Fits(400))
            {
                const double F=Phase+.61803398875*Step;
                const double S=From+(To-From)*(F-std::floor(F));
                const double Sign=FirstSide*(Step%2==0 ? 1. : -1.);
                const double Kind=R();
                if(Step<2 || Kind<.35)
                    Drift(S,Sign,true,false);
                else if(Kind<.58)
                    Drift(S,Sign,false,R()<.56);
                else
                {
                    // Stagger the seed tufts along the dry lip of a cut,
                    // allowing stretches of bare gravel in between.
                    const double Offset=2.29+R()*R()*2.58;
                    const int32 Group=2+int32(R()*4.);
                    const double Scale=21.+18.*R();
                    const bool bWhite=R()<.21;
                    for(int32 J=0;J<Group;++J)
                    {
                        const double Along=FMath::Clamp(S+(J-.5*Group)*(.23+.51*R()),7350.,9528.);
                        const double Side=Sign*FMath::Max(2.25,Offset+.53*(R()-.5));
                        Tussock(W.Ground(Along,Side),Scale*(.68+.59*R()),bWhite && J<2);
                    }
                }
                ++Step;
            }
        }
    }
};
} // namespace Heath

static void BuildHeath(const FScene& W)
{
    Heath::FPlanting Plants(W);
    Plants.Sow(7350.,8240.,38900);
    Plants.Sow(8240.,9000.,100500);
    Plants.Sow(9000.,9410.,159900);
    Plants.Sow(9410.,9528.,204500);
    // Small clumps beyond the last sampled roadside station.
    const FVector T=W.ForwardAt(9528.),R=W.Right(9528.);
    for(int32 I=0;I<92;++I)
    {
        const double Angle=Turn*(.59*Plants.R()-.295);
        const FVector D=T*std::cos(Angle)+R*std::sin(Angle);
        const FVector P=W.Surface(W.Path.Last()+D*(407.+Plants.R()*345.));
        Plants.Tussock(P,19.+15.*Plants.R(),I%6==0);
    }
    for(int32 I=0;I<58;++I)
    {
        const FVector Root=W.Path.Last()+T*(785.+1540.*Plants.R())+R*(Plants.R()-.5)*2640.;
        for(int32 K=0;K<7;++K)
        {
            const FVector P=W.Surface(Root+T*(Plants.R()-.5)*167.+R*(Plants.R()-.5)*262.);
            const bool Bloom=I%4==0;
            Plants.Spray(P,Heath::FPlanting::Breeze(P),25.+18.*Plants.R(),
                         Paint(0x697539),Paint(0xc3809e),Bloom);
        }
    }
}
