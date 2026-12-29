// Kongshavn vgs, former seamen's school, after OSM way 258334865 and
// school photographs. Local survey frame in cm. The stepped stone plinth,
// square watchtowers, arched windows and parapets are an interpretation.
static void KongshavnSchool(DrivScenery::FBatch& G)
{
    using DrivScenery::Paint;
    using DrivScenery::Shade;
    const FVector X(.99613,-.0879,0.),Y(.0879,.99613,0.),Sky(0.,0.,1.);
    const FVector Base(-119670.,47072.,6235.);
    const FColor Ashlar=Paint(0x827c74),Stucco=Paint(0xd3c4aa),Trim=Paint(0xe6ddca),Frame=Paint(0x423d38);
    const FColor Bronze=Paint(0x565752),Glass=Paint(0x597387),Slate=Paint(0x3c4545);
    auto Place=[&](double A,double B,double H){return Base+X*A+Y*B+Sky*H;};
    auto Flag=[&](FVector P){
        G.Pole(P,P+Sky*697.,7.,3.5,Trim,7,true);
        G.Pole(P+Sky*697.,P+Sky*710.,7.,5.,Paint(0xd7aa59),7,true);
        const double Along[]={0.,36.,72.,108.,126.,162.,180.,216.,252.,288.,324.,360.,396.};
        const double Down[]={0.,108.,126.,162.,180.,288.};
        auto Cloth=[&](double W,double H){
            return P+Y*W+Sky*(662.-H-.11*W)+X*(37.*std::sin(W*.026+.002*H)*W/396.);
        };
        for(int32 I=0;I<12;++I)for(int32 J=0;J<5;++J){
            const double A=Along[I],B=Along[I+1],C=Down[J],D=Down[J+1];
            const FColor Ink=Paint(I==4 || J==2?0x1a3357:(I==3 || I==5 || J==1 || J==3)?0xfff8eb:0xca2536);
            G.Quad(Cloth(A,C),Cloth(B,C),Cloth(B,D),Cloth(A,D),Ink);
            G.Quad(Cloth(A,D),Cloth(B,D),Cloth(B,C),Cloth(A,C),Ink);
        }
    };
    // A recessed central block between the four elevated corners.
    G.Box(Place(0,0,847),FVector(3720,3420,1436),Stucco,X);
    G.Box(Place(0,0,-170),FVector(3744,3444,954),Ashlar,X);
    G.Box(Place(0,0,1572),FVector(3790,3490,38),Slate,X);
    for(double A:{-1.,1.})for(double B:{-1.,1.}){
        const FVector Foot=Place(1625.*A,1474.*B,0.);
        G.Box(Foot+Sky*1000.,FVector(654.,649.,1856.),Shade(Stucco,.95),X);
        G.Box(Foot-Sky*173.,FVector(670.,666.,964.),Ashlar,X);
        G.Box(Foot+Sky*1897.,FVector(676.,671.,22.),Bronze,X);
        G.Box(Foot+Sky*1927.,FVector(711.,709.,45.),Trim,X);
        G.Box(Foot+Sky*1959.,FVector(709.,707.,20.),Slate,X);
        if(A>0.)Flag(Foot+Sky*1969.);
        else G.Pole(Foot+Sky*1969.,Foot+Sky*2337.,5.,3.,Slate,7);
    }
    for(int32 I=0;I<4;++I){
        const FVector Out=I==0?X:I==1?Y:I==2?-X:-Y,Side=FVector::CrossProduct(Sky,Out);
        const double Reach=I%2?1710.:1860.,Half=I%2?1860.:1710.,Tower=I%2?1798.5:1952.;
        const double Corner=I%2?1625.:1474.;
        auto At=[&](double U,double H,double Deep){return Base+Side*U+Sky*H+Out*Deep;};
        auto Plane=[&](double U,double H,double W,double Tall,double Deep,FColor Col){
            const FVector O=At(U,H,Deep),R=Side*(W*.5),T=Sky*(Tall*.5);
            G.Quad(O-R-T,O+R-T,O+R+T,O-R+T,Col);
        };
        for(int32 J=0;J<12;++J){
            Plane(0.,-361.+J*55.,2.*Half,3.,Reach+14.,Shade(Ashlar,.72));
            for(int32 K=-4;K<=4;K++)
                Plane((K+(J%2?.25:-.25))*291.,-334.+J*55.,3.,53.,Reach+14.,Shade(Ashlar,.74));
        }
        G.Box(At(0.,315.,Reach),FVector(2.*Half,88.,29.),Trim,Side);
        for(int32 J=-4;J<=4;++J){
            const bool Wing=std::abs(J)==4;
            const double U=Wing?(J>0?Corner:-Corner):J*(I%2?344.:308.), D=Wing?Tower:Reach;
            const bool Door=J==0 && I==0;
            for(int32 F=0;F<4;++F){
                const double Low=F==0?18.:379.+(F-1)*387.;
                const double Height=F==0?167.:244., Width=Wing?188.:164., Depth=D+(F==0?16.:4.);
                if(Door && F==0){
                    G.Box(At(U,203.,Depth),FVector(332.,51.,288.),Trim,Side);
                    Plane(U,202.,266.,270.,Depth+27.,Frame);
                    for(double S:{-1.,1.})Plane(U+S*60.,229.,105.,199.,Depth+29.,Glass);
                    G.Box(At(U,354.,Depth+45.),FVector(373.,148.,19.),Slate,Side);
                    continue;
                }
                const FColor SkyGlass=Shade(Glass,.74+.086*F+.066*std::sin(17.*J+I));
                Plane(U,Low+Height*.5,Width+24.,Height+20.,Depth,Frame);
                Plane(U,Low+Height*.5,Width,Height,Depth+4.,SkyGlass);
                if(F==0 || F==3){
                    const double Rise=F==0?84.:39.;
                    const FVector O=At(U,Low+Height,Depth+6.);
                    auto Arc=[&](int32 K){const double Angle=.31415926536*K;return Side*(Width*.5*std::cos(Angle))+Sky*(Rise*std::sin(Angle));};
                    for(int32 K=0;K<10;K++){
                        const FVector A=Arc(K),B=Arc(K+1);
                        G.Tri(O,O+A,O+B,SkyGlass);
                        G.Quad(O+A,O+A*1.17,O+B*1.17,O+B,Frame);
                        if(K%2==1)G.Pole(O,O+A,2.9,2.9,Frame,4);
                    }
                }
                for(int32 K=-1;K<=1;++K) Plane(U+K*Width*.25,Low+Height*.5,5.,Height,Depth+7.,Frame);
                Plane(U,Low+Height*.67,Width,6.,Depth+7.,Frame);
                G.Box(At(U,Low-10.,Depth),FVector(Width+39.,43.,13.),Trim,Side);
            }
            if(Wing){
                for(int32 K=-1;K<=1;++K)Plane(U+K*94.,1719.,54.,119.,D+6.,Slate);
                G.Box(At(U,315.,D),FVector(659.,69.,27.),Trim,Side);
            }else{
                G.Box(At(U+140.,913.,D),FVector(34.,33.,1175.),Shade(Stucco,1.046),Side);
            }
        }
    }
    // Stone stair on the hillside, tapering to the walking route at the bend.
    for(int32 I=0;I<55;++I){
        const FVector O=Place(1870.+I*83.,0.,146.-I*14.);
        G.Box(O-Sky*101.,FVector(84.,346.,204.),Shade(Ashlar,1.23-.052*(I%2)),X);
        if(I%3==0)for(double A:{-1.,1.}){
            const FVector Rail=O+Y*(A*164.)+Sky*91.;
            G.Pole(Rail-Sky*106.,Rail,3.,3.,Slate,5);
            if(I<54)G.Pole(Rail,Rail+X*249.-Sky*42.,3.5,3.5,Bronze,6);
        }
    }
    // The sign is on the landward side of the footway and faces the climb.
    const FVector Board(-112340.,47275.,5710.);
    const FVector Forward(.9848,-.17365,0.),Across(-.17365,-.9848,0.);
    for(double S:{-1.,1.})G.Pole(Board+Across*(S*131.)-Sky*328.,Board+Across*(S*131.),6.,5.,Slate,8);
    G.Box(Board,FVector(361.,14.,92.),Slate,Across);
    G.Box(Board+Forward*7.,FVector(351.,4.,82.),Paint(0x163959),Across);
    const uint8 Name[][7]={{17,18,20,24,20,18,17},{14,17,17,17,17,17,14},{17,25,25,21,19,19,17},
        {15,16,16,23,17,17,15},{15,16,16,14,1,1,30},{17,17,17,31,17,17,17},{14,17,17,31,17,17,17},
        {17,17,17,17,17,10,4},{17,25,25,21,19,19,17}};
    for(int32 J=0;J<9;++J)for(int32 R=0;R<7;++R)for(int32 C=0;C<5;++C){
        if(!(Name[J][R]&(16>>C)))continue;
        const FVector O=Board+Forward*10.+Across*((6*J+C-26)*6.)+Sky*((3-R)*6.5);
        const FVector A=Across*3.08,B=Sky*3.32;
        G.Quad(O-A-B,O-A+B,O+A+B,O+A-B,Paint(0xfbf7eb));
    }
}

// Side-mounted bicycle lane plate. Build in the road frame rather than
// rotating with the terrain so the posts stay plumb on the climb.
static void KongshavnCycleSign(DrivScenery::FBatch& G,FVector Foot,FVector Axis)
{
    using DrivScenery::Paint;
    const FVector Sky(0.,0.,1.),Right=FVector::CrossProduct(Sky,Axis);
    const FColor White=Paint(0xf7f8ee),Metal=Paint(0x86929b);
    const FVector Panel=Foot+Sky*247.;
    G.Pole(Foot-Sky*56.,Panel+Sky*23.,4.6,3.3,Metal,8);
    G.Box(Panel-Axis*6.,FVector(5.,75.,75.),Metal,Axis);
    G.Box(Panel-Axis*9.,FVector(1.8,73.,73.),White,Axis);
    G.Box(Panel-Axis*10.,FVector(1.2,69.,69.),Paint(0x0a5198),Axis);
    for(int32 K=0;K<4;++K)
        G.Box(Panel-Axis*11.+Right*(-16.)+Sky*((K-1.5)*17.),FVector(1.,3.,10.),White,Axis);
    auto Ink=[&](double X,double H,double To,double Rise){
        const FVector O=Panel-Axis*11.45,A=O+Right*X+Sky*H,B=O+Right*To+Sky*Rise;
        const FVector Thick=FVector::CrossProduct(Axis,B-A).GetSafeNormal()*.96;
        G.Quad(A-Thick,A+Thick,B+Thick,B-Thick,White);
    };
    for(double U:{-1.,23.})for(int32 I=0;I<18;++I){
        const double A=I*.3490658504,B=(I+1)*.3490658504;
        Ink(U+7.5*std::cos(A),-5.+7.5*std::sin(A),U+7.5*std::cos(B),-5.+7.5*std::sin(B));
    }
    Ink(-1.,-5.,6.,12.);Ink(6.,12.,9.,12.);Ink(4.,7.,14.,-5.);Ink(4.,7.,17.,4.);
    Ink(14.,-5.,18.,10.);Ink(15.,10.,21.,10.);Ink(17.,7.,23.,-5.);Ink(14.,-5.,23.,-5.);
}
