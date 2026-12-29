#include "OsloDetail.inl"

// The two canopy batches share Tryvann's atlas. Distant groves use
// only cut-out silhouettes. Roadside trees also get trunks and branches.
static void OsloTree(Batch& Wood,Batch* Foliage,const Prop& A)
{
    const V P=A.P;
    const double H=A.A,R=A.B*(A.Kind==2?1.19:1.);
    FRandomStream Stream(int32(A.C));
    auto U=[&](){return double(Stream.FRand());};
    const bool Far=A.Kind==3;
    const bool Fir=A.Kind==1 || (Far && U()<.53);
    const bool Birch=!Fir && U()<.48;
    const uint32 Leaf[]={0x507441,0x73894d,0x4f7246,0x728c4a,0x617e42,0x6c824a,0x4f7947};
    const uint32 Needles[]={0x254f3b,0x3a634a,0x30553c,0x354d3d,0x426e4b};
    const uint32 Hue=Fir?Needles[Stream.RandRange(0,4)]:Leaf[Stream.RandRange(0,6)];
    const double Exposure=.91+.12*U()+.057*std::sin(P.X*.041+P.Y*.062);
    const V Lean=Dir(A.Yaw+1.42)*(H*(.013+.025*U()));
    const V Stem=Z*H+Lean;
    // Irregular rings with brighter, upward-facing lobes. The short skirt
    // underneath remains dark even where the sun reaches between trees.
    auto Crown=[&](const V& Centre,double Width,double Height,int Count,double Light,bool Cone){
        const int Rings=Cone?3:4;
        const int Start=Wood.P.Num();
        const double Phase=U()*UE_TWO_PI;
        for(int J=0;J<Rings;++J){
            const double Radius=Cone?(J==0?.11:J==1?1.:.012):(J==0?.07:J==1?.82:J==2?.94:.045);
            const double Rise=Cone?(J==0?-.43:J==1?-.62:1.):(J==0?-1.:J==1?-.53:J==2?.28:1.);
            for(int I=0;I<Count;++I){
                const V Direction=Dir(Phase+UE_TWO_PI*(I+.21*J)/Count);
                const double Edge=.76+.43*U();
                const V Q=Centre+Direction*(Width*Radius*Edge)+Z*(Height*(Rise+.35*(U()-.5)));
                const V Normal=(Direction*(J==0?.22:1.)+Z*(Rise*.82+.43)).GetSafeNormal();
                const double Shade=Exposure*Light*(.79+.27*Rise+.32*U());
                Wood.Vertex(Q,Normal,Col(Hue,Shade));
                if(J){
                    const int K=Start+(J-1)*Count,Next=(I+1)%Count;
                    Wood.Face(K+I,K+Next,K+Next+Count);Wood.Face(K+I,K+Next+Count,K+I+Count);
                }
            }
        }
    };
    // Roots share an axis, crowns bend in three different directions.
    // Never put a solid cone inside the copse. Let light come through
    // the alpha-tested needles, including in the shadow pass.
    auto Leader=[&](V Root,V Rise,double Spread,double Yaw,int Tile,double Gain){
        if(!Foliage)return;
        for(int K=0;K<3;++K){
            const V Axis=Dir(Yaw+K*1.0472);
            const V Across=V::CrossProduct(Z,Axis);
            const double Wave=std::sin(3.45*Yaw+K*2.68);
            const double Start=K==0?0.:K*.062;
            const V Low=Root+Rise*Start;
            const V High=Root+Rise*(1.-.036*K)+Across*(Spread*.16*Wave);
            const V W=Axis*(Spread*(1.-.078*K+.084*Wave));
            const V Tip=W+Z*(Spread*.067*Wave)+Across*(Spread*.122);
            OsloSpray(*Foliage,Low-W,Low+W,High+Tip,High-Tip,Tile,Hue,Gain*(.97+.08*Wave),.34+.08*K);
        }
    };
    if(Far){
        for(int I=0;I<3;++I){
            const double Angle=A.Yaw+I*2.39996;
            const V D=Dir(Angle);
            const V Root=P+D*(R*(.30+.23*I));
            const double Lift=I==0?1.:.59+.34*U();
            const V Rise=Stem*Lift+D*(R*.13);
            const double Spread=R*((Fir?.52:.67)-.047*I);
            if(!Foliage){
                Crown(Root+Rise*.52,Spread,H*Lift*.41,5,.74+.061*I,false);
                continue;
            }
            const int Tile=Fir?int(A.C+I)%3:(Birch?4:5);
            Leader(Root,Rise,Spread,Angle,Tile,.94+.15*U());
        }
        return;
    }

    const double Radius=FMath::Clamp(.0117*H,.035,.295);
    const Tint Bark=Col(Birch?0xb7b6a4:0x5e4a3a,.73+.26*U());
    const V Base=P-Z*FMath::Min(1.38,.21*H);
    // A flared foot and subtle crookedness avoid ruler-straight poles.
    const V Joint=P+Stem*.26+Dir(A.Yaw)*(.012*H);
    Wood.Pole(Base,Joint,Radius*1.39,Radius,Bark,7);
    Wood.Pole(Joint,P+Stem*.88,Radius,.18*Radius,Bark,6);
    if(Birch && H>4.){
        // Broken dark lenticels curve around the lower white trunk.
        for(int I=0;I<8;++I){
            const double A0=I*2.399+A.Yaw;
            const double T=.28+.72*(I+.35)/8.;
            const V Centre=FMath::Lerp(Base,Joint,T);
            const double R0=Radius*(1.39-.39*T)*1.04;
            const V A0p=Centre+Dir(A0-.66)*R0,C0=Centre+Dir(A0+.66)*R0;
            const V Mid=Centre+Dir(A0)*R0;
            const V Band=Z*(Radius*(I%3?.061:.12));
            Wood.Tri(A0p,Mid-Band,Mid+Band,Col(0x554b43));
            Wood.Tri(C0,Mid+Band,Mid-Band,Col(0x665c50));
        }
    }
    if(Fir){
        const double Bare=.15+.14*U();
        const double Live=1.-Bare;
        const int Count=Foliage?4:8;
        for(int J=0;J<Count;++J){
            const double F=double(J)/Count;
            const V Centre=P+Stem*(Bare+Live*(.106+.83*F));
            if(!Foliage)Crown(Centre,R*.98*(1.-.79*F),H*Live*(.203-.079*F),8,.74+.31*F,true);
            else Crown(Centre,R*.235*(1.-.69*F),H*Live*.081,5,.61+.18*F,false);
        }
        if(!Foliage)return;
        Leader(P,Stem,R*1.15,A.Yaw,int(A.C)%3,Exposure*1.14);
        // Bent spruce limbs droop at the bottom. At the crown they point
        // slightly upwards. Each carries two intersecting needle sprays.
        for(int J=0;J<43;++J){
            const double F=(J+.35)/43.;
            const V D=Dir(A.Yaw+J*2.399963+.34*(U()-.5));
            const V Lateral=V::CrossProduct(Z,D);
            const V Root=P+Stem*(Bare+Live*(.04+.89*F));
            const double Reach=R*(1.11-.9*F)*(.78+.31*U());
            const V End=Root+D*Reach-Z*(Reach*(.36-.46*F+.15*U()));
            if(J%4==0 && J<28)Wood.Pole(Root,End,Radius*.21,.009,Bark,3);
            const double Light=Exposure*(.94+.27*F+.17*U());
            const V Lift=(Z+Lateral*(.53*std::sin(J*1.8)))*(.45*Reach);
            const V Cross=(Lateral+Z*(.26*std::cos(J*1.3)))*(.39*Reach);
            OsloSpray(*Foliage,Root-Lift*.85,Root+Lift*.85,End+Lift,End-Lift,3,Hue,Light,.54,true);
            OsloSpray(*Foliage,Root-Cross,Root+Cross,End+Cross,End-Cross,3,Hue,Light*.94,.46,true);
            if(J<32 && J%2==0){
                const V Start=FMath::Lerp(Root,End,.59);
                const V Tip=End+D*(.15*Reach)-Z*(.31*Reach);
                OsloSpray(*Foliage,Start-Cross,Start+Cross,Tip+Cross*.75,Tip-Cross*.75,3,Hue,Light*.90,.66,true);
            }
        }
        for(int J=0;J<2;++J)
            OsloTuft(*Foliage,P+Stem*.48,Dir(A.Yaw+J*1.55)*(R*.64),Stem*.55,1,Hue,1.13,.48);
    }else{
        const int Count=H<4.?6:10;
        const int Tile=Birch?4:5;
        Leader(P,Stem,R*1.02,A.Yaw,Tile,Exposure*1.08);
        for(int J=0;J<Count;++J){
            const double F=(J+.36)/Count;
            const double Angle=A.Yaw+J*2.39996;
            const V D=Dir(Angle);
            const V Across=V::CrossProduct(Z,D);
            const V Fork=P+Stem*(.19+.50*F);
            const V Mid=Fork+D*(R*(.34-.15*F))+Stem*.094;
            const V End=P+Stem*(.43+.435*F)+D*(R*(.66-.50*F));
            const double Scale=.97+.20*U()-.16*F;
            const double Light=.79+.259*F+.055*U();
            Wood.Pole(Fork,Mid,Radius*.57,Radius*.33,Bark,4);
            Wood.Pole(Mid,End,Radius*.35,.014,Bark,3);
            if(!Foliage)Crown(End,.57*R*Scale,H*(.16+.041*U()),6,Light,false);
            else if(J%2==1)
                Crown(End-Stem*.015,.21*R*Scale,H*.051,5,Light*.82,false);
            if(!Foliage)continue;
            // Individual sprays leave visible slivers of sky in the crown.
            for(int K=0;K<8;++K){
                const V Radial=Dir(Angle+K*2.396);
                const V Side=V::CrossProduct(Z,Radial);
                const V Start=End-Stem*(.119+.062*U())+Radial*(R*.078);
                const V Tip=End+Radial*(R*Scale*(.42+.24*U()))+Stem*(.067+.122*U());
                const V Wide=(Side+Z*(.24*std::sin(K*2.43)))*(R*Scale*(.38+.19*U()));
                OsloSpray(*Foliage,Start-Wide*.72,Start+Wide*.72,Tip+Wide,Tip-Wide,
                          K%4?6:7,Hue,Exposure*Light*(1.09+.19*U()),.52+.052*K);
            }
            if(Birch && F<.74){
                const V Reach=End+D*(R*.53);
                const V Width=Across*(.23*R);
                const V Tip=Reach+D*(R*.15)-Z*(.116*H);
                OsloSpray(*Foliage,Reach-Width,Reach+Width,Tip+Width,Tip-Width,6,Hue,Light*1.16,.77);
            }
        }
    }
}

static void Tree(Batch& Wood,Batch& Foliage,const Prop& A){OsloTree(Wood,&Foliage,A);}
// The tower area has a single existing colour batch.
static void Tree(Batch& Wood,const Prop& A){OsloTree(Wood,nullptr,A);}

static void Animal(USceneComponent* Root,UMaterialInterface* Mat,const Prop& A)
{
    using DrivStreetArt::Shape;
    Shape M;
    const bool Sheep=A.A==0.,Horse=A.A==2.,Cow=!Horse&&!Sheep;
    const Tint Dark=Col(0x251e1e),Cream=Col(0xf3e6cc),Muzzle=Col(Cow?0xc78d78:0x49312a);
    const Tint Coat=Sheep?Col(0xe7dfc8):Horse?Col(A.B<.5?0x864323:0x552a1d):Cream;
    const double H=Sheep?52.:Horse?132.:109.,L=Sheep?44.:Horse?97.:92.,W=Sheep?24.:Horse?36.:43.;
    const double D=Sheep?30.:Horse?45.:50.;
    M.Oval({0,0,H},{L,W,D},Coat,13);
    M.Oval({-.56*L,0,H+3.},{.58*L,W*1.02,D},Coat,10);
    if(Sheep)for(int I=0;I<11;I++)M.Oval({(I%4-1.5)*17.,(I/4-1)*11.,H+18.},{19.,14.,14.},Col(I%2?0xf5f0df:0xeae4d1),7);
    for(double Side:{-1.,1.}){
        if(Cow)for(int I=0;I<3;I++){
            double X=(I-1)*.62*L;
            M.Oval({X,Side*W*(I==1?.83:.69),H+(I==1?-2.:13.)},{I==1?26.:21.,11.,I==1?31.:20.},Col(0x332929),8);
        }
        for(double End:{-1.,1.}){
            V Hip(L*.64*End,Side*W*.53,H-8.);
            V Knee(Hip.X+End*(Horse?9.:4.),Hip.Y,H*.42);
            V Foot(Knee.X+Side*(Sheep?3.:8.)-End*4.,Hip.Y,6.);
            const double R=Sheep?4.4:7.6;
            M.Tube(Hip,Knee,R*2.1,R,Coat,7);
            M.Tube(Knee,Foot,R,R*.57,Sheep?Dark:Coat,7);
            M.Oval(Foot,{R*1.25,R*.93,6.},Dark,7);
        }
    }
    V Base(L*.52,0,H+6.);
    const bool Grazing=A.C>.5;
    const double S=Sheep?.54:1.;
    V Poll(L+(Horse?38.:22.)*S,0,Grazing?44.*S:H+(Horse?75.:32.)*S);
    V Nose=Poll+V(31.*S,0,-29.*S);
    M.Tube(Base,Poll,W*.95,18.*S,Coat,10);
    if(Horse){
        M.Tube(Base+V(-12.,0.,34.),Poll+V(-10.,0.,12.),11.,7.,Dark,8);
        M.Tube({-L,0,H+15.},{-L-21.,0,28.},11.,6.,Dark,9);
    }else if(Cow)M.Tube({-L,0,H},{-L-17.,0,34.},4.,2.5,Dark,6);
    M.Oval(Poll,V(25.,17.,22.)*S,Sheep?Dark:Coat,10);
    M.Tube(Poll,Nose,19.*S,12.*S,Sheep?Dark:Coat,10);
    M.Oval(Nose,V(16.,14.,12.)*S,Muzzle,9);
    for(double Side:{-1.,1.}){
        M.Oval(Poll+V(12.,Side*15.,4.)*S,V(3.1,2.6,3.4)*S,Dark,6);
        M.Tube(Poll+V(-5.,10.*Side,11.)*S,Poll+V(-9.,(Horse?14.:31.)*Side,Horse?35.:16.)*S,7.*S,1.2*S,Sheep?Dark:Coat,7);
        if(Cow)M.Tube(Poll+V(-5,Side*10.,15.),Poll+V(-8.,Side*21.,29.),5.,.7,Cream,7);
        if(Horse && Side>0.)M.Tube(Poll+V(11.,0.,15.),Nose+V(7.,0.,6.),4.,2.,Cream,6);
    }
    auto* Comp=Part(Root,Mat,230.);
    Comp->SetRelativeLocationAndRotation(A.P*100.,Dir(A.Yaw).Rotation());
    Comp->SetRelativeScale3D(V(.88+.21*A.B));
    M.Submit(Comp);Comp->RegisterComponent();
}

static void Spectator(USceneComponent* Root,UMaterialInterface* Mat,const Prop& A,TArray<TWeakObjectPtr<UProceduralMeshComponent>>& Fans)
{
    DrivStreetArt::Shape Feet,Upper;
    // The museum routes encode clothing and height as fractions. Legacy
    // valley rows carry a direct wardrobe index and an absolute scale.
    const bool Fraction=A.C>0. || A.B<.78;
    const int I=FMath::Clamp(int(A.A*(Fraction?9.:1.)),0,8);
    const double Scale=Fraction?.90+.19*A.B:A.B;
    DrivSupporters::Dress(Feet,Upper,I,false);
    V Waist(0,0,94);
    for(V& Q:Upper.P) Q-=Waist;
    auto* Legs=Part(Root,Mat,180.);
    Legs->SetRelativeLocationAndRotation(A.P*100.,Dir(A.Yaw).Rotation());
    Legs->SetRelativeScale3D(V(Scale));
    Feet.Submit(Legs);Legs->RegisterComponent();
    auto* Torso=Part(Legs,Mat,180.);
    Torso->SetRelativeLocation(Waist);
    Upper.Submit(Torso);Torso->RegisterComponent();Fans.Add(Torso);
}
