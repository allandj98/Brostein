// Tall spruce skirts and lobed deciduous crowns. Randomness is local to each
// tree so passing a farm in the opposite direction never changes its outline.
static void Tree(Batch& B,const Prop& A)
{
    const V P=A.P;
    const double H=A.A,R=A.B;
    FRandomStream Rng(int(A.C));
    auto U=[&](){return double(Rng.FRand());};
    const bool Fir=A.Kind==1;
    const bool Far=A.Kind==3;
    const bool Birch=!Fir && U()<.43;
    const Tint Bark=Col(Birch?0xc5baa1:0x594337,.72+.35*U());
    if(!Far)B.Pole(P-Z*1.45,P+Z*(H*.82),H*.014,.046,Bark);
    const uint32 Leaf[]={0x52782f,0x76923e,0x466d37,0x769240,0x526d24,0x698636,0x678f47};
    const uint32 Needles[]={0x25503a,0x345f4a,0x2f5c3a,0x334e2e,0x426e45};
    const uint32 Colour=Fir?Needles[Rng.RandRange(0,4)]:Leaf[Rng.RandRange(0,6)];
    auto Crown=[&](V Centre,double Width,double Height,int Count,double Light,bool Cone)
    {
        const int Rings=Cone?3:5;
        const double Phase=U()*6.;
        const int Base=B.P.Num();
        for(int J=0;J<Rings;++J)for(int I=0;I<Count;++I){
            V D=Dir(Phase+UE_TWO_PI*(I+.18*J)/Count);
            const double Radius=Cone?(J==0?.13:J==1?1.:.014):(J==0?.09:J==1?.90:J==2?1.:J==3?.88:.06);
            const double Rise=Cone?(J==0?-.54:J==1?-.62:1.):(-1.+2.*J/4.);
            V F=Centre+D*(Width*Radius*(.68+.58*U()))+Z*(Height*(Rise+.43*(U()-.5)));
            V N=(D*(J==0?.2:1.)+Z*(Rise*.85+(J==0?-.5:.48))).GetSafeNormal();
            B.Vertex(F,N,Col(Colour,Light*(.66+.21*Rise+.42*U())));
            if(J){
                const int K=Base+(J-1)*Count,Next=(I+1)%Count;
                B.Face(K+I,K+Next,K+Next+Count);B.Face(K+I,K+Next+Count,K+I+Count);
            }
        }
    };
    if(Fir){
        for(int I=0;I<6;++I){
            double T=I/5.;
            Crown(P+Z*(H*(.32+.56*T)),R*(1.-.77*T),H*(.205-.073*T),10,.8+.35*T,true);
        }
    }else if(Far){
        // A broken canopy on the opposite shore, including spruce silhouettes.
        if(U()<.43){
            for(int I=0;I<3;I++)Crown(P+Z*((.16+.255*I)*H),R*(.85-I*.19),H*.35,7,.60+.12*I,true);
        }else{
            for(int I=0;I<3;I++)Crown(P+Dir(A.Yaw+I*2.1)*R*.46+Z*(H*(.28+.13*I)),
                R*(.72+.23*U()),H*(.35+.12*U()),6,.65+.1*I,false);
        }
    }else{
        for(int I=0;I<13;++I){
            V D=Dir(I*2.4+A.Yaw); double T=I/13.;
            V C=P+D*(R*(.78-.57*T))+Z*(H*(.43+.42*T+.05*U()));
            if(I<4)B.Pole(P+Z*(H*(.19+.23*T)),C,H*.006,.021,Bark,4);
            Crown(C,R*(.62+.22*U()),H*(.118+.061*U()),8,.78+.31*T,false);
            for(int J=0;J<3;J++){
                V Edge=Dir(I*2.4+A.Yaw+(J-1)*1.11);
                V Tip=C+Edge*(R*.61)+Z*(H*.18*(U()-.51));
                Crown(Tip,R*(.24+.24*U()),H*(.049+.045*U()),5,.78+.34*T,false);
            }
        }
    }
}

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
    int I=FMath::Clamp(int(A.A),0,8);
    DrivSupporters::Dress(Feet,Upper,I,false);
    V Waist(0,0,94);
    for(V& Q:Upper.P) Q-=Waist;
    auto* Legs=Part(Root,Mat,180.);
    Legs->SetRelativeLocationAndRotation(A.P*100.,Dir(A.Yaw).Rotation());
    Legs->SetRelativeScale3D(V(A.B));
    Feet.Submit(Legs);Legs->RegisterComponent();
    auto* Torso=Part(Legs,Mat,180.);
    Torso->SetRelativeLocation(Waist);
    Upper.Submit(Torso);Torso->RegisterComponent();Fans.Add(Torso);
}
