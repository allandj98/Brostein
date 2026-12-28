// Detached Oslo villas. Coordinates in cm, +Y points away from the street.
// The same local facade code works on both sides of the road and on garages.
// Use the existing terrain batch so a whole village costs one draw section.
struct FDrivVilla
{
    FBatch& Mesh;
    FVector Origin, Axis, Back;
    double W, Depth, Eaves, Pitch, Seed;
    FColor Wall, Roof, Trim;
    int32 Style;

    FVector P(double X,double Y,double Z) const { return Origin+Axis*X+Back*Y+Up*Z; }
    void Block(double X,double Y,double Z,double A,double B,double C,FColor Colour) const
    {
        Mesh.Box(P(X,Y,Z),FVector(A,B,C),Colour,Axis);
    }
    // Explicit normals keep both lots lit from the street. Colour gradients
    // represent overhang shade on timber and reflected sky on glazing.
    void Panel(FVector A,FVector B,FVector C,FVector D,const FVector& Facing,FColor Low,FColor High) const
    {
        if(!Mesh.Fits(2)) return;
        const FVector Normal=FVector::CrossProduct(C-A,D-B).GetSafeNormal();
        if(Normal.IsNearlyZero()) return;
        const bool Reverse=FVector::DotProduct(Normal,Facing)<0.;
        const FVector N=Reverse ? -Normal : Normal;
        const int32 I=Mesh.Vertex(A,N,Low);
        Mesh.Vertex(B,N,Low); Mesh.Vertex(C,N,High); Mesh.Vertex(D,N,High);
        Mesh.Face(I,I+(Reverse?2:1),I+(Reverse?1:2));
        Mesh.Face(I,I+(Reverse?3:2),I+(Reverse?2:3));
    }
    void Facade(int32 End,double X,double Y,double Z,double Width,double Height,
                FColor Bottom,FColor Top) const
    {
        const FVector Out=End ? Axis*End : -Back;
        const FVector Along=End ? Back:Axis;
        const FVector Mid=(End ? P(End*(W+Y),X,Z) : P(X,-Depth-Y,Z));
        const FVector H=Up*(Height*.5), R=Along*(Width*.5);
        Panel(Mid-R-H,Mid+R-H,Mid+R+H,Mid-R+H,Out,Bottom,Top);
    }
    void Window(int32 End,double X,double Z,double Width,double Height) const
    {
        const bool Modern=Style==2 || Style==4;
        const double T=std::sin(Seed*.93+X*.0942+End*.81+Z*.013);
        const FColor Frame=Modern ? Paint(0x363c3d):Trim;
        const FColor Liner=Shade(Wall,.55);
        const FColor Sky=Mix(Paint(0x38516b),Paint(0x91c9cd),.51+.34*T);
        const FColor Blind=T>.83?Paint(0xe5b375):Mix(Paint(0x1c2736),Paint(0x314757),.5+.25*T);
        const FColor Mullion=Shade(Frame,.79);
        const double Border=Modern?6.:9., GlassW=Width-2.*Border,GlassH=Height-2.*Border;
        const double Sill=Z-Height*.5;
        Facade(End,X,2.5,Z,Width+7.,Height+6.,Liner,Liner);
        Facade(End,X,4.,Z,Width,Height,Frame,Shade(Frame,.88));
        Facade(End,X,5.,Z,GlassW,GlassH,Blind,Sky);
        const double Divider=Width>173.?GlassW*(T>0.?.218:-.218):0.;
        if(Width>112.)
            Facade(End,X+Divider,6.,Z,Modern?5.:6.,GlassH,Mullion,Frame);
        if(!Modern && Height>110.)
            Facade(End,X,6.8,Z+GlassH*.19,GlassW,5.,Mullion,Frame);
        if(T>.28)
        {
            // Half-lowered cream blinds, at a different height in each room.
            const double Drop=GlassH*(.15+.17*T);
            Facade(End,X,5.55,Z+(GlassH-Drop)*.5,GlassW-2.,Drop,
                   Mix(Blind,Paint(0xd4cbbb),.43),Mix(Sky,Paint(0xb7b1a6),.42));
        }
        else if(T<-.22)
            Facade(End,X+GlassW*.36,5.6,Z,GlassW*.22,GlassH-3.,
                   Shade(Blind,1.23),Shade(Sky,1.09));
        Facade(End,X,2.8,Sill-5.,Width+12.,8.,Shade(Wall,.81),Liner);
        Facade(End,X,9.,Sill+1.,Width+13.,6.,Shade(Frame,.78),Frame);
        const FVector Out=End ? Axis*End:-Back, R=(End?Back:Axis)*(Width*.5+6.5);
        const FVector A=End ? P(End*(W+2.),X,Sill+5.) : P(X,-Depth-2.,Sill+5.);
        Panel(A-R,A+R,A+R+Out*11.,A-R+Out*11.,Up,Frame,Mullion);
        // Sloped, stitched sunshades on selected south-facing end bays.
        if(End!=0 && Height>=140. && Z<220. && X<0. && std::cos(Seed+End)>.02 && Mesh.Fits(40))
        {
            const FVector Pole=End*Axis;
            const FVector Anchor=A+Up*(Height+15.);
            const FVector Over=Pole*(Modern?88.:73.)-Up*44.;
            const FColor Dye=Modern ? Paint(0x28546a) :
                (Style==1 ? Paint(0x2d645e):Paint(0xad4733));
            for(int32 I=0;I<9;++I)
            {
                const FVector L=Anchor+R*((I-4.5)/4.5), H=Anchor+R*((I-3.5)/4.5);
                const FColor Fabric=(I%2==0||Modern)?Dye:Paint(0xeee1bf);
                Panel(L,H,H+Over,L+Over,Up,Shade(Fabric,.72),Fabric);
                Panel(L+Over-Up*14.,H+Over-Up*14.,H+Over,L+Over,Pole,Shade(Fabric,.79),Fabric);
            }
        }
    }
    void Shell(bool Garage) const
    {
        const bool Hip=!Garage && (Style==1||Style==4);
        const bool Modern=!Garage && (Style==2||Style==4);
        const FColor Concrete=Mix(Paint(0x898985),Paint(0xb7b3a7),.43+.21*std::sin(Seed));
        const FColor Eave=Modern?Paint(0x414546):Shade(Trim,.89);
        const FColor Metal=Paint(0x414747), Under=Shade(Wall,.62);
        const double Skirt=Garage?17.:49.;
        Block(0.,0.,(Skirt-355.)*.5,2.*W+6.,2.*Depth+6.,Skirt+355.,Concrete);
        Block(0.,0.,(Eaves+Skirt)*.5,2.*W,2.*Depth,Eaves-Skirt,Wall);
        for(int32 End : {-1,1})
        {
            const FVector Out=Axis*End;
            if(!Hip)
            {
                const FVector A=P(W*End,-Depth,Eaves),B=P(W*End,Depth,Eaves),C=P(W*End,0.,Eaves+Pitch);
                if(FVector::DotProduct(FVector::CrossProduct(B-A,C-A),Out)>0.)Mesh.Tri(A,B,C,Shade(Wall,.93));
                else Mesh.Tri(B,A,C,Shade(Wall,.93));
            }
            Block(End*(W-5.),-Depth-1.,(Eaves+Skirt)*.5,14.,10.,Eaves-Skirt,Eave);
            Block(End*(W+1.),Depth-5.,(Eaves+Skirt)*.5,10.,14.,Eaves-Skirt,Eave);
        }
        // Strong board lines do not read as timber at bike speeds. Use low
        // contrast strips with irregular weathering under real shadow lines.
        for(int32 End=-1; End<=1; ++End)
        {
            const double Span=End?Depth:W;
            const bool Horizontal=(Style==1 || Style==3);
            if(Horizontal)
            {
                const int32 N=FMath::Max(5,FMath::RoundToInt32((Eaves-Skirt)/22.));
                const double Height=(Eaves-Skirt)/N;
                for(int32 I=0;I<N;++I)
                {
                    const double K=.96+.029*std::cos(Seed+I*4.12);
                    Facade(End,0.,1.15,Skirt+(I+.5)*Height,2.*Span,Height,
                           Shade(Wall,K),Shade(Wall,.918*K));
                }
            }
            else
            {
                const int32 N=FMath::RoundToInt32(Span/(Modern?11.2:15.2));
                const double Board=2.*Span/N;
                for(int32 I=0;I<N;++I)
                {
                    const double X=-Span+Board*(I+.5);
                    const double Top=Eaves+((!End || Hip)?0.:Pitch*(1.-(std::abs(X)+Board*.5)/Span));
                    const double Gain=.985+.043*std::sin(.38*Seed+I*5.8);
                    Facade(End,X,1.15,(Top+Skirt)*.5,Board,Top-Skirt,
                           Shade(Wall,Gain),Shade(Wall,.92*Gain));
                    Facade(End,X-Board*.5,1.67,(Top+Skirt)*.5,2.5,Top-Skirt,
                           Shade(Wall,.77),Shade(Wall,.80));
                }
            }
            Facade(End,0.,2.2,Eaves-16.,Span*2.,31.,Shade(Wall,.85),Under);
            Facade(End,0.,2.2,Skirt+5.,2.*Span,10.,Shade(Wall,.74),Shade(Wall,.86));
        }

        const double Over=Garage?24.:(Modern?27.:48.);
        const double Ext=W+Over, Slope=Depth+Over, Peak=Eaves+Pitch;
        const double Ridge=Hip?Ext-FMath::Min(Depth*.67,W*.55):Ext;
        const double Lip=Eaves-Pitch*Over/Depth;
        for(int32 K : {-1,1})
        {
            const double Y=K*Slope;
            const FVector A=P(-Ext,Y,Lip), B=P(Ext,Y,Lip);
            const FVector C=P(Ridge,0.,Peak),D=P(-Ridge,0.,Peak);
            Panel(A,B,C,D,Up,Shade(Roof,.84),Shade(Roof,1.08));
            Panel(A-Up*13.,B-Up*13.,C-Up*13.,D-Up*13.,-Up,Under,Under);
            Block(0.,Y,Lip-7.5,2.*Ext+8.,8.,16.,Eave);
            Mesh.Pole(A+Back*(K*7.)-Up*9.,B+Back*(K*7.)-Up*9.,5.5,5.5,Metal,5);
            if(!Hip)
            {
                const FVector End=Axis*K;
                for(int32 M : {-1,1})
                {
                    const FVector Low=P(K*Ext,Slope*M,Lip),High=P(K*Ext,0.,Peak);
                    Panel(Low-Up*15.,High-Up*15.,High+Up*2.,Low+Up*2.,End,Eave,Shade(Eave,1.05));
                    Mesh.Pole(Low+Up*2.,High+Up*2.,3.4,3.4,Roof,4);
                }
            }
            else
            {
                const FVector Left=P(K*Ext,-Slope,Lip),RightEdge=P(K*Ext,Slope,Lip);
                const FVector Top=P(K*Ridge,0.,Peak);
                const double Orient=FVector::DotProduct(FVector::CrossProduct(RightEdge-Left,Top-Left),Up);
                if(Orient>0.)Mesh.Tri(Left,RightEdge,Top,Roof);else Mesh.Tri(RightEdge,Left,Top,Roof);
                Mesh.Pole(Left+Up*2.,Top+Up*2.,6.,6.,Shade(Roof,1.13),4);
                Mesh.Pole(RightEdge+Up*2.,Top+Up*2.,6.,6.,Shade(Roof,1.13),4);
                Block(K*Ext,0.,Lip-7.,9.,2.*Slope,17.,Eave);
            }
        }
        Mesh.Pole(P(-Ridge,0.,Peak+2.),P(Ridge,0.,Peak+2.),8.,8.,Shade(Roof,1.09),6,true);

        // Standing seams on metal sheets or overlapping courses on tile roofs.
        if(Style==2 || Garage)
        {
            const int32 Lines=FMath::RoundToInt32(Ext/31.);
            for(int32 I=-Lines+1;I<Lines;++I)
            {
                const double X=Ext*I/Lines;
                const FVector A=P(X,-Slope,Lip+1.), B=P(X,0.,Peak+1.);
                Panel(A-Axis*1.9,A+Axis*1.9,B+Axis*1.9,B-Axis*1.9,Up,
                      Shade(Roof,.74),Shade(Roof,1.18));
            }
        }
        else
        {
            const int32 Rows=FMath::Max(7,FMath::RoundToInt32(Slope/32.));
            for(int32 I=1;I<Rows;++I)
            {
                const double T=double(I)/Rows, A=Ext+(Ridge-Ext)*T;
                const double Y=-Slope*(1.-T), Z=Lip+(Peak-Lip)*T+1.2;
                const FVector Step=Back*4.+Up*((Peak-Lip)*4./Slope);
                const FVector L=P(-A,Y,Z), R=P(A,Y,Z);
                Panel(L,R,R+Step,L+Step,Up,Shade(Roof,.67),Shade(Roof,.86));
            }
        }
        const double X=(std::sin(Seed)>.2 ? -1.:1.)*(W-25.);
        const FVector Drain=P(X,-Depth-9.,Lip-42.);
        Mesh.Pole(P(X,-Slope-6.,Lip-9.),Drain,5.,5.,Metal,5);
        Mesh.Pole(Drain,P(X,-Depth-9.,-30.),5.,5.,Metal,5);
        if(Garage) return;
        const double ChimneyX=Ridge*(std::sin(Seed*.59)>.0?.47:-.59);
        const double ChimneyY=-Depth*.255;
        const FColor Brick=Style==1 ? Paint(0x785246):Paint(0x4f4c49);
        Block(ChimneyX,ChimneyY,Peak-36.,68.,58.,205.,Brick);
        Block(ChimneyX,ChimneyY,Peak+65.,79.,69.,9.,Metal);
        Block(ChimneyX,ChimneyY,Peak+75.,48.,39.,14.,Shade(Brick,.56));
    }

    void Residence(bool Tall) const
    {
        Shell(false);
        const bool Modern=Style==2 || Style==4;
        const bool Hip=Style==1 || Style==4;
        const FColor Hand=Modern ? Paint(0x44494a) : Shade(Trim,.9);
        const FColor Stain=Paint(0x71513a), Shadow=Shade(Wall,.56);
        const FColor Entry=Modern ? Paint(0x866044) : (Style==1?Paint(0x354d4c):Paint(0x38434a));
        if(!Hip)
            for(int32 End : {-1,1}) Window(End,0.,Eaves+Pitch*.32,Modern?171.:105.,100.);
        for(int32 F=0; F<(Tall?2:1); ++F)
        {
            const double Z=181.+F*258.;
            const bool Wide=Modern||Style==1;
            // Group living-room windows; the opposite side has smaller bays.
            Window(0,-W*.55,Z,Wide ? 286.:174.,Modern?173.:145.);
            if(Wide || F==0)
            {
                Window(0,W*.446,Z+6.,128.,145.);
                Window(0,W*.767,Z+6.,102.,145.);
            }
            else Window(0,W*.59,Z,188.,149.);
            if(F==1 && Style!=2) Window(0,0.,Z+9.,111.,130.);
            for(int32 End : {-1,1})
            {
                const bool Picture=Modern && !F;
                Window(End,-Depth*.45,Z,Picture?231.:(Style==3?104.:151.),Picture?177.:148.);
                Window(End,Depth*(End==1?.44:.37),Z+(Style==1?14.:0.),
                       Style==1?107.:133.,Style==1?119.:152.);
            }
        }
        // Shadowed entry with a two-step plinth, glazed side light, handle,
        // and a supported canopy. The threshold stays aligned with the path.
        Facade(0,0.,2.5,145.,189.,235.,Shadow,Shade(Wall,.47));
        Block(0.,-Depth-6.,139.,158.,16.,229.,Trim);
        Block(-13.,-Depth-17.,138.,109.,9.,213.,Entry);
        Facade(0,56.,17.,151.,22.,172.,Paint(0x25343d),Paint(0x7a8e98));
        if(Modern)
        {
            for(int32 I=0;I<5;++I)
                Facade(0,-13.,23.,65.+33.*I,101.,3.7,Shade(Entry,.79),Shade(Entry,.68));
        }
        else Facade(0,-13.,23.,182.,69.,65.,Paint(0x344552),Paint(0x69808a));
        Block(25.,-Depth-25.,125.,5.,10.,Modern?66.:24.,Paint(0xb6ad94));
        Block(0.,-Depth-71.,-61.,216.,150.,186.,Paint(0x86837a));
        Block(0.,-Depth-162.,-83.,211.,42.,201.,Paint(0x7c7a72));
        Block(0.,-Depth-191.,-83.,200.,26.,181.,Paint(0x908e85));
        Block(0.,-Depth-70.,32.,222.,154.,5.,Stain);
        const bool Balcony=Tall && (Style==1 || Style==3);
        const double Awning=Balcony ? 177.:136.;
        Block(0.,-Depth-82.,269.,2.*Awning,179.,17.,Shade(Roof,.78));
        Block(0.,-Depth-170.,269.,Awning*2.+5.,10.,20.,Hand);
        for(int32 K : {-1,1})
        {
            const double X=K*(Awning-18.);
            Block(X,-Depth-143.,138.,12.,14.,252.,Hand);
            if(!Modern)
                Mesh.Pole(P(X,-Depth-143.,200.),P(X,-Depth-76.,267.),7.,7.,Hand,4);
        }
        if(Balcony)
        {
            // Real porch supports rather than a floating floor slab.
            Block(0.,-Depth-170.,364.,2.*Awning,9.,9.,Hand);
            Block(0.,-Depth-170.,297.,2.*Awning,7.,7.,Hand);
            for(int32 I=-8;I<=8;++I)
            {
                const FVector A=P(Awning*I/8.,-Depth-170.,297.);
                Panel(A-Axis*3.,A+Axis*3.,A+Axis*3.+Up*66.,A-Axis*3.+Up*66.,
                      -Back,Shade(Hand,.76),Hand);
            }
            for(int32 K : {-1,1}) Block(K*Awning,-Depth-85.,364.,9.,170.,9.,Hand);
        }
        if(Style==0 && Eaves>390.)
        {
            const FVector Peak=P(0.,-Depth-178.,346.);
            const FVector A=P(-Awning,-Depth-178.,277.),B=P(Awning,-Depth-178.,277.);
            if(FVector::DotProduct(FVector::CrossProduct(B-A,Peak-A),Back)<0.)
                Mesh.Tri(A,B,Peak,Shade(Wall,.85));
            else Mesh.Tri(B,A,Peak,Shade(Wall,.85));
            for(int32 K : {-1,1})
            {
                const FVector Edge=P(K*(Awning+11.),-Depth-178.,275.);
                Panel(Edge,Peak,Peak+Back*178.,Edge+Back*178.,Up,Roof,Roof);
                Mesh.Pole(Edge,Peak,6.,6.,Hand,4);
            }
        }
    }
    void GarageFront() const
    {
        Shell(true);
        const FColor Door=(Style==2 || Style==4) ? Paint(0x535656) : Shade(Trim,.88);
        Facade(0,0.,5.,128.,424.,261.,Shade(Wall,.5),Shade(Wall,.53));
        Facade(0,0.,7.,125.,408.,248.,Shade(Door,.86),Door);
        for(int32 J=1;J<6;++J)
            Facade(0,0.,9.,J*41.,408.,3.8,Shade(Door,.66),Shade(Door,.78));
        if(Style==0 || Style==2)
            for(int32 J=-2;J<=2;++J)
                Facade(0,J*74.,10.,215.,58.,17.,Paint(0x333a3f),Paint(0x647983));
        for(int32 K : {-1,1})
        {
            Block(K*215.,-Depth-8.,134.,12.,15.,267.,Trim);
            Window(K,95.,173.,119.,78.);
        }
        Block(0.,-Depth-8.,260.,438.,15.,14.,Trim);
        Block(0.,-Depth-12.,89.,25.,5.,5.,Paint(0x303539));
    }
};

// Park a compact estate only on a driveway long enough for both bumpers.
// Reconstruct the same ramp as DrivAccess and seat all four tyres on its
// plane. Do not let the nose or its shadow protrude onto the pavement.
static void DrivDrivewayCar(FWorld& W,const FDrivVilla& Garage,
                             double Station,int32 Side,double Offset,const FVector& Threshold)
{
    const double Inner=Side>0?5.65:3.69;
    const double Run=Offset-Inner;
    if(Run<5.93 || Run>12. || (Side<0 && std::abs(std::remainder(Station-7.,42.))<2.5))return;
    const FVector X=Garage.Axis, Y=-Garage.Back;
    auto Surface=[&](double L,double T)
    {
        const FVector A=W.Ground(Station+L,Side*Inner)+Up*(Side>0?11.:1.8);
        const FVector B=Threshold+X*(L*100.);
        FVector V=A+(B-A)*T;
        const FVector Bank=W.Ground(Station+L,(Inner+Run*T)*Side);
        V.Z=FMath::Max(V.Z,Bank.Z+2.8);
        return V;
    };
    const FVector Base=Surface(0.,.53);
    const double Slope=(Surface(0.,.53-1.4/Run).Z-Surface(0.,.53+1.4/Run).Z)/280.;
    const double Camber=(Surface(.86,.53).Z-Surface(-.86,.53).Z)/172.;
    if(std::abs(Slope)>.188 || std::abs(Camber)>.134 ||
       std::abs(FVector::DotProduct(Base-Threshold,X))>33.)return;
    const auto P=[&](double Width,double Length,double Height)
    {
        return Base+X*Width+Y*Length+Up*(Height+Slope*Length+Camber*Width);
    };
    const uint32 Tones[]={0xc5c6c2,0x3b4a56,0xe1dfd8,0x525858,0x71493f};
    const int32 Tone=FMath::RoundToInt32(std::abs(Station*3.))%5;
    const FColor Paintwork=Paint(Tones[Tone]),Bumper=Paint(0x282e31),Rubber=Paint(0x272827);
    const FColor Glass=Paint(0x344047),Sky=Paint(0x647781),Rim=Paint(0x858b91);
    const auto Skin=[&](FVector A,FVector B,FVector C,FVector D,FVector Out,FColor Low,FColor High)
    { Garage.Panel(A,B,C,D,Out,Low,High); };
    // Lower sill, shoulder line, bonnet and short tapered tail.
    constexpr double L[]={-222.,-196.,-98.,102.,196.,222.};
    constexpr double H[]={75.,92.,94.,88.,74.,61.};
    constexpr double Half[]={80.,91.,91.,91.,88.,76.};
    for(int32 J=0;J<5;++J)
    {
        const double A=L[J],B=L[J+1],F=Half[J],G=Half[J+1];
        for(int32 K : {-1,1})
        {
            Skin(P(F*K,A,20.),P(G*K,B,20.),P(G*K,B,H[J+1]-11.),P(F*K,A,H[J]-11.),
                 X*K,Shade(Paintwork,.60),Paintwork);
            Skin(P(F*K,A,H[J]-11.),P(G*K,B,H[J+1]-11.),P((G-5.)*K,B,H[J+1]),P((F-5.)*K,A,H[J]),
                 X*K,Paintwork,Shade(Paintwork,1.13));
        }
        Skin(P(5.-F,A,H[J]),P(F-5.,A,H[J]),P(G-5.,B,H[J+1]),P(5.-G,B,H[J+1]),Up,
             Shade(Paintwork,1.08),Paintwork);
    }
    for(int32 K : {-1,1})
    {
        const int32 J=K<0?0:5;
        const double End=K*222., V=Half[J];
        Skin(P(-V,End,20.),P(V,End,20.),P(V,End,H[J]-11.),P(-V,End,H[J]-11.),Y*K,
             Shade(Paintwork,.61),Paintwork);
        Skin(P(-V,End,H[J]-11.),P(V,End,H[J]-11.),P(V-5.,End,H[J]),P(5.-V,End,H[J]),Y*K,
             Paintwork,Shade(Paintwork,1.07));
        Skin(P(-V,End+K,19.),P(V,End+K,19.),P(V,End+K,31.),P(-V,End+K,31.),Y*K,Bumper,Bumper);
        const double ES=End+K*2.;
        Skin(P(-26.,ES,33.),P(26.,ES,33.),P(26.,ES,44.),P(-26.,ES,44.),Y*K,Rim,Paint(0xe2e5dd));
        for(int32 M : {-1,1})
        {
            const FColor Lamp=K<0 ? Paint(0x922e24) : Paint(0xd7daca);
            Skin(P(M*36.,ES,49.),P(M*74.,ES,48.),P(M*72.,ES,60.),P(M*36.,ES,55.),Y*K,
                 Shade(Lamp,.65),Lamp);
        }
        Skin(P(85.*K,-180.,92.),P(85.*K,109.,87.),P(67.*K,36.,144.),P(69.*K,-146.,144.),
             X*K,Glass,Sky);
        Skin(P(86.*K,-29.,89.),P(86.*K,-18.,89.),P(68.*K,-25.,145.),P(68.*K,-36.,145.),
             X*K,Bumper,Bumper);
        Skin(P(85.*K,-180.,92.),P(85.*K,-155.,92.),P(68.*K,-134.,144.),P(69.*K,-146.,144.),
             X*K,Paintwork,Paintwork);
        W.Batch.Pole(P(K*86.,109.,87.),P(K*67.,36.,144.),4.,4.,Paintwork,4);
        W.Batch.Pole(P(K*85.,-180.,92.),P(K*69.,-146.,144.),5.,5.,Paintwork,4);
        for(double Wheel : {-137.,138.})
        {
            const FVector Hub=P(K*91.,Wheel,32.);
            W.Batch.Pole(Hub-X*(K*16.),Hub+X*(K*3.),32.,32.,Rubber,11,true);
            W.Batch.Pole(Hub+X*(K*3.),Hub+X*(K*4.),19.,19.,Rim,9,true);
        }
    }
    Skin(P(-85.,109.,87.),P(85.,109.,87.),P(67.,36.,144.),P(-67.,36.,144.),Y,Glass,Sky);
    Skin(P(-85.,-180.,92.),P(85.,-180.,92.),P(69.,-146.,144.),P(-69.,-146.,144.),-Y,Glass,Sky);
    Skin(P(-69.,-146.,144.),P(69.,-146.,144.),P(67.,36.,144.),P(-67.,36.,144.),Up,
         Shade(Paintwork,.94),Shade(Paintwork,1.1));
}
