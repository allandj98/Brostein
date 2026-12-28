// Included within BuildDrivScenery once Batch is available.
// Original procedural facades. Coordinates set out in metres relative to
// Deloitte, rotated along Dronning Eufemias gate. Street limits, main ridge
// heights and storey counts from OpenStreetMap contributors (ODbL), manual
// set-backs and simplified footprints. No commercial logos or photo decals.
{
    using DrivScenery::Paint;
    using DrivScenery::Shade;
    using DrivScenery::Mix;
    struct FDrivBarcode
    {
        DrivScenery::FBatch& Geo;
        const FVector Origin=FVector(43.45,458.87,3.75);
        const FVector U=FVector(-.43051,.902586,0.),V=FVector(-.902586,-.43051,0.),W=FVector(0.,0.,1.);
        const FColor White=Paint(0xe4e2dc),Iron=Paint(0x283341),Graphite=Paint(0x425060);
        const FColor Bright=Paint(0xacc6ce),Steel=Paint(0x88949c),Frame=Paint(0xb8c3bf);
        const FColor Sepia=Paint(0xb3896b),Ochre=Paint(0xc0744b),Copper=Paint(0x924e35);
        const FColor Glass=Paint(0x305464),Deep=Paint(0x1b3546),Light=Paint(0xffc782);
        enum EFacade { Clear,WhiteFrame,BlackFrame,Ice,Slits,Terrace,Brick,Clay,Gold };
        explicit FDrivBarcode(DrivScenery::FBatch& Input):Geo(Input){}
        FVector P(double X,double Y,double Z) const
        {return (Origin+U*X+V*Y+W*Z)*100.;}
        void Block(double X,double Y,double Z,double L,double D,double H,FColor C) const
        {Geo.Box(P(X,Y,Z),FVector(L,D,H)*100.,C,U);}
        static FVector LerpPoint(const FVector& A,const FVector& B,double T){return A+(B-A)*T;}
        void Mark(FVector A,FVector B,double H,double Depth,FColor C) const
        {
            const FVector F=(B-A).GetSafeNormal();
            Geo.Box((A+B)*.5,FVector((B-A).Size(),Depth,H),C,F);
        }
        // The large central tower looks towards the river through a field
        // of irregular crystalline windows. Each opening is a short cluster
        // of separate panes with exposed white mullions between them.
        void Crystal(FVector A,FVector B,FVector D,FVector C,int32 Seed,FColor T) const
        {
            const FVector O=(A+B+C+D)*.25+(B-A)*(.18*std::cos(Seed*2.15))+(C-B)*(.18*std::sin(Seed*6.76));
            const FVector Points[]={A,B,C,D,A};
            for(int32 K=0;K<4;++K)
            {
                const FVector M=(Points[K]+Points[K+1]+O)*(1./3.);
                if((K+Seed)%4==0) continue;
                const double Size=(K+Seed)%5==0?.53:.945;
                Geo.Tri(LerpPoint(M,Points[K],Size),LerpPoint(M,Points[K+1],Size),
                    LerpPoint(M,O,Size),Shade(T,.78+.16*std::sin(Seed*K+1.2)));
            }
        }
        void Wall(FVector A,FVector B,FVector D,FVector C,int32 Floors,EFacade Style,int32 Face,bool Shop) const
        {
            const FVector Axis=(B-A).GetSafeNormal(),N=FVector::CrossProduct(Axis,W);
            const double Span=(B-A).Size();
            const double Interval=Style==Ice?413.:Style==WhiteFrame?290.:Style==Slits?480.:375.;
            const int32 Count=FMath::Max(1,int32(Span/(Interval*(Face%2==1?1.22:1.))));
            const FColor Field=Style==Gold?Sepia:Style==Clay?Copper:Style==Brick?Ochre:
                Style==WhiteFrame||Style==Ice||Style==Terrace?White:Style==Slits?Iron:Graphite;
            Geo.Quad(A,B,C,D,Field);
            for(int32 I=0;I<Floors;++I)
            {
                const double S=double(I)/Floors,T=double(I+1)/Floors;
                const FVector L=LerpPoint(A,D,S),R=LerpPoint(B,C,S);
                const FVector X=LerpPoint(A,D,T),Y=LerpPoint(B,C,T);
                const bool Base=I==0 && Shop;
                const bool Wrap=Base||Style==Clear||Style==BlackFrame||Style==Terrace;
                if(Base || (Style==Terrace && (Face%2)==0) || Style==Clear || (Style==BlackFrame && I%3==0))
                {
                    const double F=Style==Terrace?72.:14.;
                    const FVector Over=N*F-W*16.;
                    Geo.Quad(X+Over-W*16.,Y+Over-W*16.,Y+Over+W*14.,X+Over+W*14.,Base?Iron:Frame);
                    Geo.Quad(X-W*32.,Y-W*32.,Y+Over-W*16.,X+Over-W*16.,Steel);
                    if(Base) Mark(X-W*47.+N*56.,Y-W*47.+N*56.,15.,133.,Graphite);
                }
                for(int32 K=0;K<Count;++K)
                {
                    const int32 Seed=K+I*37+Face*113;
                    const double Variation=.5+.5*std::sin(Seed*8.631);
                    const double Reflection=.5+.5*std::sin(K*1.63+I*.43+Face*4.2);
                    const double Gap=Wrap?.023:Style==Ice?.023:Style==WhiteFrame?.239:.14;
                    const double Rise=Style==Slits?.10+Variation*.45:Wrap?.072:Style==Ice?.022:.188;
                    const double Top=Style==Slits?Rise+.18:Wrap?.92:Style==Ice?.98:.84;
                    const auto Pt=[&](double Q,double Z)
                    {
                        const double H=(K+Q)/Count;
                        return LerpPoint(LerpPoint(L,R,H),LerpPoint(X,Y,H),Z)+N*6.;
                    };
                    const FVector J=Pt(Gap,Rise),M=Pt(1.-Gap,Rise),O=Pt(Gap,Top),Q=Pt(1.-Gap,Top);
                    FColor Tint=Mix(Deep,Bright,.12+.42*Reflection+.32*S+.085*Variation);
                    if(Style==Clear) Tint=Mix(Tint,Glass,.24);
                    if(Style==Slits) Tint=Mix(Glass,Bright,Reflection*.43);
                    if(Base) Tint=Mix(Deep,Tint,.41);
                    if(Variation>.954 && (Seed%3)==0) Tint=Mix(Tint,Light,Base?.74:.37);
                    if(Style==Ice && !Base) Crystal(J,M,O,Q,Seed,Tint);
                    else
                    {
                        Geo.Quad(J,M,Q,O,Tint);
                        if(Base || ((Face%2)==0 && Wrap))
                        {
                            const FVector T0=(J+M)*.5+N*1.5,T1=(O+Q)*.5+N*1.5;
                            Geo.Quad(T0,T0+Axis*8.,T1+Axis*8.,T1,Base?Frame:Graphite);
                        }
                        if(Base && K%3!=1)
                        {
                            Geo.Quad(O-W*68.+N*3.,Q-W*68.+N*3.,Q+N*3.,O+N*3.,Seed%5==1?Paint(0x925044):Iron);
                            const FVector J0=LerpPoint(O,Q,.26)+N*4.-W*33.,J1=LerpPoint(O,Q,.74)+N*4.-W*33.;
                            Geo.Quad(J0,J1,J1+W*7.,J0+W*7.,Light);
                        }
                    }
                }
            }
        }
        // The 8 values are left/right, rear y at each end, street y, lower
        // and upper floor, floor count. FrontDelta allows a sloped end wall.
        void Wing(double Left,double Right,double NorthL,double NorthR,double South,
            double Bottom,double High,int32 Floors,EFacade Style,double FrontDelta=0.,bool Roof=true) const
        {
            const FVector Base[]={P(Left,NorthL,Bottom),P(Right,NorthR,Bottom),
                P(Right,South,Bottom),P(Left,South,Bottom),P(Left,NorthL,Bottom)};
            const FVector Z=W*((High-Bottom)*100.);
            const FVector Top[]={Base[0]+Z,Base[1]+Z,Base[2]+Z+V*(100.*FrontDelta),
                Base[3]+Z+V*(100.*FrontDelta),Base[0]+Z};
            for(int32 I=0;I<4;++I)
            {
                Wall(Base[I],Base[I+1],Top[I],Top[I+1],Floors,Style,I,Bottom<.1);
                if(Bottom<.1)
                    Geo.Quad(Base[I]-W*800.,Base[I+1]-W*800.,Base[I+1],Base[I],Graphite);
            }
            Geo.Quad(Top[0],Top[1],Top[2],Top[3],Roof?Steel:Graphite);
            Geo.Quad(Base[3],Base[2],Base[1],Base[0],Iron);
            if(Roof)
            {
                for(int32 I=0;I<4;++I) Mark(Top[I],Top[I+1],91.,27.,Frame);
                const double Y=(NorthL+NorthR)*.25+(South+FrontDelta)*.5;
                const double Depth=South+FrontDelta-FMath::Max(NorthL,NorthR);
                if(Depth>12.)
                {
                    Block((Left+Right)*.5,Y,High+.67,(Right-Left)*.56,Depth*.39,1.34,Graphite);
                    Block((Left+Right)*.5,Y,High+1.35,(Right-Left)*.57,Depth*.4,.09,Steel);
                    for(int32 K=0;K<3;++K)
                        Block(Left+(Right-Left)*.5,Y+(K-1)*Depth*.11,High+1.52,(Right-Left)*.37,1.05,.36,Frame);
                }
            }
        }
        void West() const
        {
            // DEG8, OSM 131315901. Trim the wedge against Nylandsveien.
            const FVector A=P(-92.6,-30.9,0.),B=P(-68.9,-32.5,0.),C=P(-69.5,38.6,0.),D=P(-81.9,38.5,0.);
            const FVector Corners[]={A,B,C,D,A};
            const FVector High=W*4600.;
            for(int32 I=0;I<4;++I)
            {
                const FVector L=Corners[I],R=Corners[I+1];
                Wall(L,R,L+High,R+High,13,Clear,I,true);
                Geo.Quad(L-W*800.,R-W*800.,R,L,Iron);
                Mark(L+High,R+High,105.,30.,Steel);
            }
            Geo.Quad(A+High,B+High,C+High,D+High,Steel);
            Block(-77.9,4.,46.7,8.,32.,1.4,Iron);
            // KLP 135175595, asymmetric high and low halves.
            Wing(-58.7,-38.65,-32.7,-33.6,39.3,0.,34.,9,WhiteFrame);
            Wing(-58.7,-38.65,-32.7,-33.6,-3.,34.,58.,6,WhiteFrame);
            Wing(-58.6,-38.65,-32.6,-33.5,8.4,58.,67.,3,WhiteFrame);
            Wing(-35.55,-18.45,-34.0,-35.5,39.36,0.,35.,9,BlackFrame);
            Wing(-35.55,-18.45,-4.,-4.,39.36,35.,67.,9,BlackFrame);
            Wing(-38.67,-35.54,-31.5,-31.5,36.9,0.,30.,8,Clear);
            for(int32 K=0;K<15;++K)
            {
                const double Z=10.+K*3.72;
                Block(-33.2,40.2,Z,4.4,1.8,.32,Frame);
                Block(-33.2,40.96,Z+.57,4.3,.08,.87,Glass);
            }
            // Street food hall 1255962939 and Deloitte 273891730.
            Wing(-18.34,-8.18,-31.4,-31.2,30.,0.,7.1,2,Clear);
            Wing(-8.12,8.23,-39.1,-39.1,39.55,0.,4.9,1,Clear,0.,false);
            Wing(-8.11,8.28,-39.1,-39.1,39.55,4.9,52.7,12,Ice,0.,false);
            Wing(-8.,8.35,-39.1,-39.1,32.,52.7,64.,3,Ice,-29.);
            // DEG16 and MAD, 135175594 and 273891731.
            Wing(31.55,49.54,-42.3,-46.25,39.33,0.,54.,13,Slits,0.,false);
            Wing(31.55,49.54,-42.3,-46.25,1.,54.,71.,4,Slits);
            Wing(60.25,71.18,-48.9,-51.2,39.75,0.,51.,15,Terrace);
        }
        void East() const
        {
            // DNB C, DNB A and DNB B. Recess the blue glazed gable,
            // stagger the brick modules and carve the residential crown.
            Wing(79.36,95.13,-53.2,-57.7,39.85,0.,56.,15,Clear,-36.);
            const double Left=109.5,Step=7.52;
            const double Front[]={35.,40.3,39.95,35.7};
            for(int32 I=0;I<4;++I)
            {
                const double L=Left+I*Step,R=L+Step-.04;
                const double North=-59.7-I*1.2;
                Wing(L,R,North,North-1.17,Front[I],0.,26.,7,Gold,0.,false);
                const double At=(I==1 || I==2)?40.:31.;
                Wing(L,R,North+2.8,North+1.7,At,26.,41.,4,Gold);
                const double Tip=I==0?52.:I==1?61.:I==2?64.:56.;
                Wing(L,R,North+8.,North+7.,At-11.-I*3.4,41.,Tip,4,Gold);
            }
            Wing(151.72,172.69,-65.2,-64.3,40.24,0.,30.,8,WhiteFrame,0.,false);
            Wing(151.72,172.69,-65.2,-64.3,29.,30.,56.,9,Terrace,-25.);
            for(int32 I=0;I<8;++I)
            {
                const double Z=31.+I*2.99;
                Block(162.2,28.7-I*2.86,Z,21.3,5.4,.6,Ochre);
                Block(162.2,31.3-I*2.86,Z+.7,21.1,.12,.89,Glass);
            }
            // East end. OSM 369139142 / 369142098 / 369145925 / 369144228.
            Wing(188.25,200.45,-61.4,-58.55,38.25,0.,51.,14,BlackFrame,0.,false);
            Wing(188.25,200.45,-51.,-49.,20.,51.,73.,6,BlackFrame);
            Wing(202.84,215.52,6.3,8.7,38.45,0.,50.,14,Terrace);
            Wing(222.87,235.4,-51.4,-49.,-14.1,0.,50.,15,BlackFrame);
            // Red terminal slab sits on a triangular parcel.
            const FVector A=P(237.8,-41.2,0.),B=P(238.9,-41.2,0.),C=P(248.65,40.9,0.),D=P(237.8,40.8,0.);
            const FVector Limits[]={A,B,C,D,A},H=W*4300.;
            for(int32 I=0;I<4;++I)
            {
                const FVector L=Limits[I],R=Limits[I+1];
                Wall(L,R,L+H,R+H,11,Clay,I,true);
                Geo.Quad(L-W*800.,R-W*800.,R,L,Iron);
            }
            Geo.Quad(A+H,B+H,C+H,D+H,Copper);
        }
    };
    const FDrivBarcode BarcodeBuildings(Batch);
    BarcodeBuildings.West();
    BarcodeBuildings.East();
}
