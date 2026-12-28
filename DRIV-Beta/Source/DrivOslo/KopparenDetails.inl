// Included within DrivScenery::Fosen. World stations and offsets are metres.
// Local models use centimetres. Placement follows the same terrain as the road.
// Photo references for the boom, torvtak, cairn, tower and summit silhouette:
// peakbook.org/no/tour/164099/Kopparen%2B-%2BBjugn.html and /tour/238206/Kopparen.html
// The pasture arrangements and animals are illustrative, not a livestock survey.
struct FKopparenProps
{
    const FScene& W;
    FBatch& B;

    static FVector Level(FVector V)
    {
        V.Z=0.;
        return V.GetSafeNormal();
    }

    // Use shared normals for soft wool, short fur and the spherical white cupola.
    // Integer lobes keep the compact outer fleece continuous at the seam.
    void Oval(const FVector& P,const FVector& Aim,double A,double C,double H,
              FColor Tint,int32 Sides=8,int32 Bands=5,double Wool=0.) const
    {
        const FVector X=Aim.GetSafeNormal(),Y=FVector::CrossProduct(Up,X).GetSafeNormal();
        const FVector Z=FVector::CrossProduct(X,Y);
        if(!B.Fits(2*Sides*(Bands-1))) return;
        const int32 Bottom=B.Vertex(P-Z*H,-Z,Shade(Tint,.72));
        for(int32 I=1;I<Bands;++I)
        {
            const double T=Turn*(.5*I/Bands-.25), R=std::cos(T), V=std::sin(T);
            for(int32 J=0;J<Sides;++J)
            {
                const double U=J*Turn/Sides;
                const double F=R*std::cos(U), L=R*std::sin(U);
                const double Tuft=Wool*R*std::sin(5.*U+I)*std::cos(3.*T);
                const FVector N=(X*(F/A)+Y*(L/C)+Z*(V/H)).GetSafeNormal();
                B.Vertex(P+(X*(A*F)+Y*(C*L)+Z*(H*V))*(1.+Tuft),N,Shade(Tint,.90+.11*V+Tuft));
            }
            const int32 First=Bottom+1+(I-1)*Sides;
            for(int32 J=0;J<Sides;++J)
            {
                const int32 K=First+J, Next=First+(J+1)%Sides;
                if(I==1) B.Face(Bottom,Next,K);
                else {B.Face(K-Sides,Next-Sides,Next);B.Face(K-Sides,Next,K);}
            }
        }
        const int32 Top=B.Vertex(P+Z*H,Z,Tint);
        for(int32 J=0;J<Sides;++J) B.Face(Top-Sides+J,Top-Sides+(J+1)%Sides,Top);
    }

    // On the curved access road use a single local coordinate frame per small
    // group so a mother and her lamb stay the same distance apart at a bend.
    void Sheep(FVector P,const FVector& X,double Scale,bool Graze,int32 Coat,int32 Tag) const
    {
        if(W.Clearance(P)<4.4 || !B.Fits(2000)) return;
        const bool Lamb=Scale<.8;
        const FColor Fleece=Paint(Coat==2?0x484148:Coat==1?0xfff3d5:0xf6ecd9);
        const FColor Skin=Paint(Coat?0x302c30:0xdacbb5);
        const FColor Dark=Paint(0x302930),Eye=Paint(0x19151c), Bell=Paint(0xb57e38);
        const FVector Y=FVector::CrossProduct(Up,X);
        const auto Point=[&](double A,double D,double H){return P+(X*A+Y*D+Up*H)*Scale;};
        const auto Shape=[&](const FVector& Q,const FVector& Dir,double A,double D,double H,
                             FColor Tint,int32 Sides=8,int32 Bands=4,double Wool=0.)
        { Oval(Q,Dir,Scale*A,Scale*D,Scale*H,Tint,Sides,Bands,Wool); };

        // Fetlocks and dark split hooves follow the local slope individually.
        for(int32 End:{-1,1}) for(int32 Side:{-1,1})
        {
            const double Toe=End*32.+Side*(End==1?5.:-4.)+(Graze?End*4.:0.);
            const FVector Foot=W.Surface(Point(Toe,Side*12.,0.));
            const FVector Hip=Point(End*29.,Side*11.,51.);
            const FVector Hock=Point(End*31.+Side*1.8-4.,Side*12.,26.)+Up*((Foot.Z-P.Z)*.47);
            B.Pole(Hip,Hock,8.5*Scale,3.6*Scale,Shade(Fleece,.83),7);
            B.Pole(Hock,Foot+Up*(5.*Scale),3.9*Scale,2.8*Scale,Skin,6);
            Shape(Foot+(Up*3.+X*1.)*Scale,X,5.,3.5,4.,Dark,6,3);
        }
        Shape(Point(0.,0.,54.),X,47.,23.,26.,Fleece,16,9,.064);
        Shape(Point(-31.,0.,53.),X,19.,21.,23.,Fleece,10,6,.057);
        Shape(Point(-46.,0.,53.),X+Up*.9,11.,6.,7.,Shade(Fleece,.89),8,4,.03);
        for(int32 J=0;J<5;++J)
        {
            const double L=J*16.-32.;
            Shape(Point(L,0.,72.-.004*L*L),X,13.,15.,9.,Shade(Fleece,1.-.014*(J%3)),8,4,.052);
        }
        // Rotate the entire head around the base of the ear. Keep the muzzle
        // just above the turf for the animals that have their head down.
        const FVector Snout=(X*(Graze?.37:.92)-Up*(Graze?.93:.39)).GetSafeNormal();
        const FVector Brow=FVector::CrossProduct(Snout,Y);
        const FVector Shoulder=Point(30.,0.,Graze?52.:62.);
        const FVector Ear=Graze ? W.Surface(Point(55.,0.,0.))+Up*(27.*Scale) : Point(49.,0.,Lamb?83.:79.);
        const FVector Neck=Ear-Shoulder;
        const FVector Face=Ear+Snout*(7.*Scale);
        B.Pole(Shoulder,Ear,18.*Scale,10.4*Scale,Fleece,10);
        Shape(Shoulder+Neck*.5,Neck,20.,14.,15.,Fleece,10,5,.045);
        Shape(Face,Snout,15.,10.5,11.,Skin,10,6);
        Shape(Ear+Brow*(5.*Scale),Snout,10.5,11.,9.,Fleece,10,5,.065);
        Shape(Face+Snout*(11.*Scale),Snout,8.,8.,6.5,Shade(Skin,.89));
        Shape(Face+Snout*(17.*Scale)+Brow*(1.8*Scale),Snout,2.7,6.,3.2,Coat?Eye:Paint(0x705049),8,3);
        for(int32 Side:{-1,1})
        {
            const FVector Tip=Ear+(Y*(Side*15.)-X*3.+Brow*3.)*Scale;
            const FVector Axis=Y*Side-X*.4+Up*(Lamb?.32:-.13);
            Shape(Tip,Axis,9.,4.2,2.8,Skin,7,4);
            Shape(Tip+(X*1.5+Brow*1.6)*Scale,Axis,6.8,2.9,1.5,Coat?Paint(0x784649):Paint(0xd68b84),7,3);
            const FVector Iris=Face+(Y*(Side*9.3)+Brow*3.+Snout*1.8)*Scale;
            Shape(Iris,Snout,2.6,2.,2.7,Eye,7,4);
            Shape(Iris+(Y*(Side*1.7)+Up*1.)*Scale,X,.87,.84,.9,Paint(0xfff8e6),5,3);
            B.Box(Tip+(Y*(Side*2.)-Up*3.)*Scale,FVector(2.,3.,5.)*Scale,Paint(Tag%3?0xffbc1e:0x22b5bc),X);
        }
        if(!Lamb)
        {
            B.Pole(Shoulder+Neck*.42,Shoulder+Neck*.57,16.*Scale,15.7*Scale,Paint(Tag%2?0xa73e2a:0x166a6d),10);
            const FVector Collar=Shoulder+Neck*.50-Up*(13.*Scale);
            B.Pole(Collar,Collar-Up*(7.*Scale),2.6*Scale,5.*Scale,Bell,6,true);
        }
    }

    void Fence(double S,double Side,int32 Count) const
    {
        FVector Previous(0.,0.,0.);
        for(int32 I=0;I<=Count;++I)
        {
            const double M=S+2.65*(I-.5*Count);
            const FVector P=W.Ground(M,Side);
            const FVector Tip=P+Up*(109.+3.*std::sin(I*7.9));
            B.Pole(P-Up*28.,Tip,5.4,4.5,Paint(0x957959,.93+.06*std::cos(I*13.)),7,true);
            B.Pole(Tip-Up*6.,Tip+Up,4.8,4.5,Paint(0xc4a776),7,true);
            if(I>0)
            {
                for(int32 LevelIndex=0;LevelIndex<4;++LevelIndex)
                {
                    const FVector Lift=Up*(19.+25.*LevelIndex);
                    B.Pole(Previous+Lift,P+Lift,.49,.49,Paint(0x727974),4);
                }
                if(I==Count || I==1)
                    B.Pole(Previous+Up*(I==1?88.:12.),P+Up*(I==1?12.:88.),4.,3.8,Paint(0x957653),5);
            }
            Previous=P;
        }
    }

    // Wrapped silage rolls and one cluster of freshly baled hay. Both ends
    // are chamfered to catch the sun. Add the cut straw spiral on the ends.
    void Bale(FVector P,FVector Axis,bool Wrapped) const
    {
        const FColor Base=Paint(Wrapped?0xeeeeda:0xe8b650);
        const FVector Tangent=FVector::CrossProduct(Up,Axis);
        P+=Up*58.;
        B.Pole(P-Axis*54.,P+Axis*54.,63.,63.,Base,20);
        for(int32 Side:{-1,1})
        {
            const FVector End=P+Axis*(Side*61.);
            B.Pole(P+Axis*(Side*54.),End,63.,56.,Shade(Base,.96),20,true);
            if(!Wrapped)
            {
                FVector Previous=End+Axis*Side;
                for(int32 J=1;J<=64;++J)
                {
                    const double T=J*Turn/16.;
                    const FVector Q=End+Axis*Side+(Tangent*std::cos(T)+Up*std::sin(T))*(J*.82);
                    B.Pole(Previous,Q,.95,.95,Paint(0xae762f),3);
                    Previous=Q;
                }
            }
        }
        for(int32 J=-2;J<=2;++J)
        {
            const FVector A=P+Axis*(J*21.);
            B.Pole(A,A+Axis*2.,63.3,63.3,Shade(Base,Wrapped?.965:.75),20);
        }
    }

    void Pasture(double S,double Hand,int32 Variant) const
    {
        const FVector X=Level(W.ForwardAt(S)),Y=FVector::CrossProduct(Up,X)*Hand;
        const auto Spot=[&](double L,double D){return W.Surface(W.Centre(S)+X*(L*100.)+Y*((D+(Variant==0?5.6:0.))*100.));};
        const auto Watch=[&](double L,double D,double Angle,double Size,bool Graze,int32 Coat)
        {
            const FVector Aim=X*std::cos(Angle)+Y*std::sin(Angle);
            Sheep(Spot(L,D),Aim,Size,Graze,Coat,Variant+int32(D));
        };

        if(Variant==3)
        {
            // On the inner bend keep the flock and fence well short of the boom.
            Fence(S-9.,Hand*5.2,11);
            Watch(-16.,10.,.4,.99,true,0); Watch(-13.8,9.,2.95,.56,false,0);
            Watch(-6.,7.6,-1.84,1.,false,1); Watch(-6.3,9.3,-.95,.63,false,2);
            Watch(-2.,9.,-2.8,.95,true,0); Watch(1.,11.,-.48,1.08,true,0);
            return;
        }
        Fence(S,Hand*(Variant==0?11.5:5.25),20);
        Watch(-13.,10.,-1.22+Variant,.95,true,0);
        Watch(-11.4,9.7,-2.1,.61,false,0);
        Watch(-6.,7.5,-1.91+.17*Variant,1.06,false,Variant==1?1:0);
        Watch(-4.7,8.,-1.54,.60,false,Variant==1?2:0);
        Watch(2.,10.6,.4-Variant,1.01,true,0);
        Watch(6.,8.1,-2.9,.98,true,1);
        Watch(8.,9.3,-2.7,.61,true,0);
        Watch(13.,13.,1.1+Variant,1.05,true,0);
        if(Variant==1)
        {
            Watch(-12.,19.,2.9,.98,true,2);
            Watch(-8.2,18.5,-2.8,1.06,true,0);
            Watch(-3.,17.,-2.3,.94,false,0);
            Watch(2.,20.8,.9,.96,true,0);
            Watch(3.3,20.1,1.7,.56,false,0);
            Watch(13.,16.,-1.6,.96,true,1);
            Watch(15.,17.,-.6,.62,false,0);
        }
        for(int32 I=0;I<4;++I)
        {
            const FVector Foot=Spot(19.+(I%2)*1.47,11.+(I/2)*1.47);
            if(W.Clearance(Foot)>5.) Bale(Foot,X,Variant!=1);
        }
    }

    void Barrier() const
    {
        constexpr double S=4794.;
        const FVector A=W.Ground(S,2.62),R=Level(W.Right(S)),F=Level(W.ForwardAt(S));
        const FColor Steel=Paint(0x8e9697), Red=Paint(0xc73527),White=Paint(0xf9f7ee);
        const FVector Pivot=A+Up*109.;
        B.Box(A+Up*40.,FVector(19.,18.,163.),Steel,F);
        B.Box(A+Up*6.,FVector(56.,52.,26.),Paint(0x948a79),F);
        B.Pole(Pivot-F*15.,Pivot+F*15.,12.,12.,Paint(0x394049),10,true);
        // Lift the arm to let the rider pass underneath.
        const FVector Arm=Up*.985-R*.173;
        for(int32 J=-2;J<10;++J)
            B.Pole(Pivot+Arm*(J*49.),Pivot+Arm*((J+1)*49.),5.3,5.3,J%2?White:Red,8,true);
        B.Box(Pivot-Arm*72.,FVector(27.,18.,37.),Steel,F);
        const FVector Catch=W.Ground(S,-2.62);
        B.Box(Catch+Up*46.,FVector(14.,14.,125.),Steel,F);
        B.Box(Catch+Up*92.,FVector(16.,16.,12.),Red,F);
        // Small private motor road symbol on the outside of the boom.
        const FVector Base=W.Ground(S-1.,3.53), Sign=Base+Up*167.;
        B.Pole(Base-Up*22.,Sign+Up*23.,4.,3.4,Steel,7,true);
        B.Box(Sign,FVector(7.,53.,80.),Paint(0x25303a),F);
        B.Box(Sign-F*4.-Up*22.,FVector(3.,50.,31.),White,F);
        B.Pole(Sign-F*4.+Up*14.,Sign-F*8.+Up*14.,18.,18.,Red,20,true);
        B.Box(Sign-F*9.+Up*14.,FVector(3.,27.,7.),White,F);
    }

    void Shelter() const
    {
        // Kopparlia, approx. WGS84 63.79761 N 9.73793 E. Roof slopes to
        // the back. The open front looks over Bjugn rather than at the road.
        const FVector P=W.Ground(7502.,-34.4);
        const FVector Front=Level(FVector(.56,.83,0.)),Right=FVector::CrossProduct(Up,Front);
        const auto At=[&](double X,double Y,double Z){return P+Front*X+Right*Y+Up*Z;};
        const FColor Log=Paint(0x643c27),Cut=Paint(0xa67444),Board=Paint(0x976e48);
        B.Box(At(0,0,3),FVector(253,335,24),Shade(Log,.60),Front);
        for(int32 I=0;I<16;++I)
        {
            const double H=I*12.;
            const FColor Wood=Shade(Log,.84+.035*(I%5));
            B.Box(At(-120,0,H),FVector(14,341,11.9),Wood,Front);
            for(int32 Side:{-1,1})B.Box(At(0,Side*159.,H),FVector(247,14,11.9),Wood,Front);
        }
        for(int32 Side:{-1,1})
        {
            const double Y=154.*Side;
            for(int32 End:{-1,1})
            {
                const FVector Foot=At(End*113.,Y,0.);
                B.Pole(W.Surface(Foot)-Up*90.,At(End*113.,Y,206.+End*21.),11.,10.,Log,9,true);
            }
            B.Pole(At(113.,Y,148.),At(113.,Y*.55,219.),5.7,6.1,Cut,7);
            B.Pole(At(113.,Y,148.),At(47.,Y,207.),6.,7.,Board,7);
            B.Box(At(0,Side*126.,64),FVector(205,44,9),Board,Front);
            for(int32 End:{-1,1})B.Pole(At(End*81.,Side*126.,10),At(End*81.,Side*126.,61),12.,11.,Log,8);
        }
        B.Box(At(123.,0,215.),FVector(20,377,28),Log,Front);
        B.Box(At(-92.,0,70.),FVector(38,200,9),Board,Front);
        for(int32 J=0;J<17;++J)
        {
            const double X=-139.+J*17.5;
            B.Box(At(X,0,206.+X*.17),FVector(18.,365.,22.),Log,Front);
            B.Box(At(X,0,220.+X*.17),FVector(18.,360.,16.),Shade(Paint(0x788437),.93+.08*std::sin(J)),Front);
        }
        for(int32 I=0;I<140;++I)
        {
            const double X=(I*73)%280-135.,Y=(I*47)%340-170.;
            const FVector Q=At(X,Y,227.+X*.17);
            B.Tri(Q,Q+Right*7.,Q+Right*6.+Front*4.+Up*(10.+I%9),Paint(I%2?0xc1ab58:0x9da24e));
        }
        for(int32 Side:{-1,1}) B.Pole(At(-154.,Side*181.,193.),At(156.,Side*181.,244.),10.,10.,Log,9,true);
    }

    void Cairn() const
    {
        // Sliced bands of interlocking slate slabs with a pale stripe, as
        // seen next to the survey pillar on the summit. No repeated boxes.
        const FVector P=W.Ground(9474.,-22.85);
        const FColor Slate=Paint(0x6d6656), Limestone=Paint(0xefe6cc);
        for(int32 Row=-3;Row<20;++Row)
        {
            const double R=77.-2.2*Row, Height=Row*11.;
            const int32 Stones=Row>11?6:9;
            const double Half=.485*Turn/Stones;
            for(int32 I=0;I<Stones;++I)
            {
                const double T=Turn*(double(I)+.52*Row)/Stones;
                const double Radius=R+7.*std::sin(7.*I+4.*Row);
                const FVector Mid=P+Up*Height;
                const FVector A=Mid+Radial(T-Half)*Radius;
                const FVector M=Mid+Radial(T)*(Radius+3.+3.*std::sin(5.*T));
                const FVector C=Mid+Radial(T+Half)*(Radius+5.*std::cos(T*7.));
                const FVector Lift=Up*(10.+std::sin(T*3.))+Radial(T)*2.;
                const FColor Rock=Shade(Row==11 || Row==12?Limestone:Slate,1.+.24*std::cos(17.*T+Row));
                B.Quad(A,M,M+Lift,A+Lift,Rock); B.Quad(M,C,C+Lift,M+Lift,Shade(Rock,.86));
                B.Quad(Mid,A,A+Lift,Mid+Lift,Rock); B.Quad(C,Mid,Mid+Lift,C+Lift,Rock);
                B.Quad(Mid+Lift,A+Lift,M+Lift,C+Lift,Shade(Rock,1.09));
            }
            B.Pole(P+Up*Height,P+Up*(Height+12.),R*.82,R*.77,Shade(Slate,.58),8);
        }
        Oval(P+Up*222.,Radial(.7),35.,29.,12.,Slate,7,4);
        Oval(P+Up*235.,Radial(-.8),20.,15.,9.,Shade(Slate,1.25),7,4);
        const FVector Pin=W.Surface(P+FVector(-271.,-70.,0.));
        B.Pole(Pin-Up*50.,Pin+Up*142.,17.,14.,Paint(0xbab6a7),16,true);
        B.Pole(Pin+Up*141.,Pin+Up*152.,2.,2.,Paint(0x736f67),6,true);
    }

    void Dome() const
    {
        const FVector P=W.Ground(9402.,-50.7);
        const FColor Steel=Paint(0x414e58),White=Paint(0xf3f7f7),Grey=Paint(0xa3a5a2);
        const FVector X=Radial(.29),Y=FVector::CrossProduct(Up,X);
        B.Box(P-Up*175.,FVector(1590.,1480.,1180.),Grey,X);
        B.Box(P+Up*418.,FVector(1650.,1560.,38.),Steel,X);
        B.Box(P+Up*444.,FVector(1620.,1530.,21.),White,X);
        B.Box(P+X*797.+Up*225.,FVector(13.,830.,293.),Steel,X);
        for(int32 I=0;I<4;++I)
            B.Box(P+X*808.+Y*(I*68.-628.)+Up*290.,FVector(12.,52.,91.),Paint(0x3b4d5c),X);
        B.Pole(P+Up*430.,P+Up*1910.,225.,207.,Paint(0xb2b8ba),30);
        for(int32 I=0;I<6;++I)
            B.Pole(P+Up*(500.+193.*I),P+Up*(506.+193.*I),228.-2.3*I,228.-2.3*I,Grey,30);
        B.Pole(P+Up*1670.,P+Up*1908.,210.,228.,Steel,28);
        B.Pole(P+Up*1660.,P+Up*1690.,322.,322.,Steel,28,true);
        for(int32 I=0;I<22;++I)
        {
            const FVector R=Radial(I*Turn/22.)*311.,Next=Radial((I+1)*Turn/22.)*311.;
            B.Pole(P+R+Up*1680.,P+R+Up*1804.,3.,3.,Grey,5);
            for(double H:{1740.,1805.})B.Pole(P+Up*H+R,P+Up*H+Next,3.,3.,Grey,5);
        }
        B.Pole(P+Up*1880.,P+Up*1930.,330.,389.,White,32,true);
        B.Pole(P+Up*1920.,P+Up*1955.,398.,391.,Grey,32,true);
        Oval(P+Up*2258.,X,495.,495.,498.,White,36,22);
        B.Pole(P+Up*2741.,P+Up*2895.,4.,2.,Grey,6);
    }

    void Mast() const
    {
        // Approximate public-facing silhouette with a flared lattice base,
        // several sizes of white microwave drums and a corrugated service shed.
        const FVector P=W.Ground(9494.,35.7);
        const FColor Dark=Paint(0x344049), Silver=Paint(0x9ea8ac),White=Paint(0xf5f7f4);
        const FColor Red=Paint(0xcc372c), Ochre=Paint(0xb08b51);
        const FVector X=Radial(.2), Y=FVector::CrossProduct(Up,X);
        const FVector Shed=W.Surface(P-X*1050.+Y*210.);
        B.Box(Shed-Up*150.,FVector(1140.,1700.,920.),Paint(0x9b9d92),X);
        B.Box(Shed+Up*442.,FVector(1070.,1570.,334.),Ochre,X);
        B.Box(Shed+Up*615.,FVector(1140.,1620.,36.),Dark,X);
        B.Box(Shed+Up*317.,FVector(1170.,1750.,27.),Silver,X);
        for(int32 I=0;I<46;++I)
            B.Box(Shed-X*537.+Y*(I*34.-765.)+Up*465.,FVector(8.,6.,275.),Shade(Ochre,.72),X);
        for(int32 I=-1;I<=1;++I)
        {
            const FVector Frame=Shed-X*546.+Y*(I*139.)+Up*442.;
            B.Box(Frame,FVector(16.,96.,139.),Paint(0xe5d7b7),X);
            B.Box(Frame-X*10.,FVector(11.,82.,119.),Dark,X);
        }
        B.Box(Shed-X*573.+Y*355.+Up*148.,FVector(19.,290.,289.),Dark,X);
        B.Box(Shed-X*586.+Y*355.+Up*142.,FVector(15.,255.,274.),White,X);
        constexpr int32 Levels=26;
        const auto Corner=[&](int32 Layer,int32 Leg)
        {
            const double R=Layer<4 ? 253.-39.*Layer : 97.-2.12*(Layer-4);
            return P+Radial(.54+Turn*Leg/4.)*R+Up*(288.*Layer);
        };
        for(int32 I=0;I<Levels;++I)
        {
            const FColor Frame=I<6?Dark:((I/4)%2?Red:White);
            for(int32 J=0;J<4;++J)
            {
                const FVector A=Corner(I,J),C=Corner(I,J+1);
                const FVector D=Corner(I+1,J),E=Corner(I+1,J+1);
                if(I==0)
                {
                    B.Pole(W.Surface(A)-Up*165.,A+Up*39.,45.,37.,Silver,9,true);
                    B.Pole(A-Up*40.,A+Up*51.,14.,13.,Dark,7);
                }
                B.Pole(A,D,I<5?14.:8.3,I<5?14.:8.3,Frame,6);
                B.Pole(A,C,5.8,5.8,Frame,5);
                B.Pole(A,E,4.8,4.8,Frame,5);
                B.Pole(D,C,4.8,4.8,Frame,5);
            }
            if(I==4 || I==11 || I==21)
            {
                const double R=I==4?380.:201.;
                const FVector Platform=P+Up*(I*288.);
                B.Pole(Platform-Up*23.,Platform+Up*16.,R,R,Dark,12,true);
                B.Pole(Platform+Up*16.,Platform-Up*23.,R,R,Dark,12,true);
                for(int32 J=0;J<12;++J)
                {
                    const FVector A=Platform+Radial(Turn*J/12.)*R,C=Platform+Radial(Turn*(J+1)/12.)*R;
                    B.Pole(A,A+Up*117.,4.,4.,Silver,4);
                    B.Pole(A+Up*114.,C+Up*114.,4.,4.,Silver,4);
                }
            }
        }
        for(int32 J=0;J<3;++J)
        {
            const FVector D=Radial(Turn*J/3.+.6);
            const FVector Anchor=W.Surface(P+D*2230.);
            if(W.Clearance(Anchor)>5.)
            {
                B.Pole(Anchor-Up*78.,Anchor+Up*77.,26.,17.,Silver,6,true);
                B.Pole(Anchor+Up*60.,P+Up*4450.,2.4,2.4,Dark,4);
                B.Pole(Anchor+Up*60.,P+Up*6650.,2.4,2.4,Dark,4);
            }
            const FVector Upper=P+D*119.+Up*6340.;
            B.Box(Upper,FVector(32.,44.,337.),White,D);
            B.Pole(Upper-Up*112.,Upper-Up*112.-D*93.,8.,8.,Dark,5);
            B.Pole(Upper+Up*112.,Upper+Up*112.-D*93.,8.,8.,Dark,5);
        }
        struct FDrum { double H,A,R; };
        constexpr FDrum Dishes[]={{495.,2.45,86.},{690.,3.69,112.},{745.,1.56,93.},{712.,.35,72.},
           {920.,2.32,91.},{1330.,2.9,82.},{1556.,1.6,116.},{1838.,3.32,132.},
           {2320.,2.24,76.},{2700.,1.89,146.},{2920.,3.96,87.},{4800.,2.3,74.}};
        for(const auto& Dish:Dishes)
        {
            const FVector Axis=Radial(Dish.A), Root=P+Up*Dish.H;
            const FVector Q=Root+Axis*(Dish.H<1100.?304.:173.);
            B.Pole(Root,Q,18.,18.,Dark,8);
            B.Pole(Q-Axis*48.,Q,25.,Dish.R,Silver,18);
            B.Pole(Q,Q+Axis*54.,Dish.R,Dish.R,Shade(White,.87),20,true);
            B.Pole(Q+Axis*53.,Q+Axis*56.,Dish.R*.96,Dish.R*.96,White,20,true);
        }
        B.Pole(P+Up*7390.,P+Up*7970.,14.,9.,White,9,true);
        B.Pole(P+Up*7465.,P+Up*7495.,58.,62.,Red,8,true);
        B.Pole(P+Up*7970.,P+Up*8030.,13.,9.,Paint(0xff3c24),8,true);
    }
};

// In-game trail sign. The altitude refers to the peak, not the road deck.
static void SummitBoard(const FScene& W)
{
    const FVector T=W.ForwardAt(9528.),R=W.Right(9528.);
    const FVector Foot=W.Surface(W.Path.Last()+T*285.-R*387.);
    const HallStart::FSet A=HallStart::FSet{W.Batch,Foot,R,T}.At(0,0,0,-.36);
    for(double Side:{-1.,1.})
    {
        A.Block(Side*78.,0,78.,14.,14.,245.,0x755236);
        A.Block(Side*78.,0,194.,14.4,14.4,8.,0x996d42);
    }
    A.Block(0,-12.,168.,264.,10.,47.,0x52341f);
    A.Block(0,-12.,121.,210.,10.,43.,0x65422a);
    A.Block(0,-12.,193.,272.,15.,5.,0x956239);
    HallStart::TextLine(A,TEXT("KOPPAREN"),0,-18.,156.,231.,25.,0xfff5ce,.73);
    HallStart::TextLine(A,TEXT("483 moh"),0,-18.,111.,168.,21.,0xfff5ce,.68);
    for(double Side:{-1.,1.})
        for(double H:{121.,168.})
            A.Bar(A.P(Side*(H>140.?123.:95.),-17.,H),A.P(Side*(H>140.?123.:95.),-19.,H),2.,0xb6afa1);
}

static void BuildDetails(const FScene& W)
{
    SummitBoard(W);
    const FKopparenProps Props{W,W.Batch};
    Props.Mast();
    Props.Dome();
    Props.Cairn();
    Props.Shelter();
    Props.Barrier();
    Props.Pasture(4040.,1.,1);
    Props.Pasture(4390.,1.,2);
    Props.Pasture(4750.,-1.,3);
    Props.Pasture(2350.,1.,0);
}
