// Head ornaments are a separate set of vertices in the opaque section.
// Build in the authored seated pose, then use three non-collinear landmarks
// on the face, after the pose and look transforms, to drive the whole set.
struct FPortraitFrame
{
    FVector Origin, X, Y, Z;
    FPortraitFrame(FVector Forehead,FVector Rear,FVector Temple)
    {
        Origin=Rear;
        X=(Forehead-Rear).GetSafeNormal();
        Z=FVector::CrossProduct(X,Temple-Rear).GetSafeNormal();
        Y=FVector::CrossProduct(Z,X);
    }
    FVector Project(FVector V) const
    {
        return {FVector::DotProduct(V,X),FVector::DotProduct(V,Y),FVector::DotProduct(V,Z)};
    }
    FVector Rotate(FVector V) const { return X*V.X+Y*V.Y+Z*V.Z; }
};
struct FPortraitPoint { FVector Position, Normal; };
std::vector<FPortraitPoint> Portrait;
int32 PortraitStart=0, PortraitAnchor[3]{};

void PosePortrait(TArray<FVector>* P,TArray<FVector>* N) const
{
    if(Portrait.empty())return;
    const FPortraitFrame Frame(P[0][PortraitAnchor[0]],P[0][PortraitAnchor[1]],P[0][PortraitAnchor[2]]);
    int32 I=PortraitStart;
    for(const FPortraitPoint& Point:Portrait)
    {
        P[0][I]=Frame.Origin+Frame.Rotate(Point.Position);
        N[0][I]=Frame.Rotate(Point.Normal);
        ++I;
    }
}

void BindPortrait(const FDrivMotion& Clip,TArray<FVector>* P,TArray<FVector>* N,
    TArray<FVector2D>* UV,TArray<FColor>* Swatches,TArray<int32>* Faces)
{
    Portrait.clear();
    if(Persona<1 || Persona>8 || Clip.Verts!=23563)return;
    PortraitStart=P[0].Num();
    const int32 Columns[]={0,11,17};
    for(int32 I=0;I<3;++I) PortraitAnchor[I]=int32(Clip.Index(55050+6*(11*22+Columns[I])));
    auto RestPoint=[&](int32 I)
    {
        const auto* D=Clip.Samples+9*PortraitAnchor[I];
        return .01*FVector(FDrivMotion::Coord(D),FDrivMotion::Coord(D+2),FDrivMotion::Coord(D+4));
    };
    const FPortraitFrame Frame(RestPoint(0),RestPoint(1),RestPoint(2));
    const FVector XAxis(1.,0.,0.),YAxis(0.,1.,0.),ZAxis(0.,0.,1.);
    auto Vertex=[&](FVector V,FVector Normal,FColor Colour)
    {
        // The centre line at eye height is 1.19 cm left of the bike.
        V.Y-=1.19;
        P[0].Add(V); N[0].Add(Normal); UV[0].Add(FVector2D(0.,0.)); Swatches[0].Add(Colour);
        Portrait.push_back({Frame.Project(V-Frame.Origin),Frame.Project(Normal)});
    };
    auto Face=[&](int32 A,int32 B,int32 C)
    {
        Faces[0].Add(A); Faces[0].Add(B); Faces[0].Add(C);
    };

    // A tapered sweep with closed ends, elliptical stations and coloured
    // longitudinal ridges. Poles use single vertices to avoid zero-area faces.
    struct FSection {FVector Centre; double A,B; uint32 Tint;};
    auto Sweep=[&](FVector Guide,const std::vector<FSection>& Sections,int32 Count=9,double Groove=.04)
    {
        constexpr double Turn=6.283185307179586;
        const int32 Last=int32(Sections.size())-1;
        const FSection* Knot=Sections.data();
        const int32 First=P[0].Num();
        auto Offset=[&](int32 Row,int32 Q)
        {
            if(Row==0)return First;
            if(Row==Last)return First+1+(Last-1)*Count;
            return First+1+(Row-1)*Count+(Q+Count)%Count;
        };
        for(int32 Row=0;Row<=Last;++Row)
        {
            const FSection& K=Knot[Row];
            const FVector Axis=(Knot[std::min(Row+1,Last)].Centre-Knot[std::max(Row-1,0)].Centre).GetSafeNormal();
            const FVector B=FVector::CrossProduct(Axis,Guide).GetSafeNormal();
            const FVector A=FVector::CrossProduct(B,Axis);
            const FColor Tint=FSwatch::Colour(K.Tint);
            if(Row==0 || Row==Last)
                Vertex(K.Centre,Row==0?-Axis:Axis,Tint);
            else for(int32 Q=0;Q<Count;++Q)
            {
                const double T=Turn*Q/Count;
                const FVector Delta=A*(K.A*std::cos(T))+B*(K.B*std::sin(T));
                Vertex(K.Centre+Delta,Delta.GetSafeNormal(),Dim(Tint,1.-Groove*(Q%2)));
            }
        }
        for(int32 Row=1;Row<Last;++Row)
        for(int32 Q=0;Q<Count;++Q)
        {
            const int32 I=Offset(Row,Q),J=Offset(Row,Q+1);
            const FVector Around=P[0][J]-P[0][Offset(Row,Q-1)];
            const FVector Along=P[0][Offset(Row+1,Q)]-P[0][Offset(Row-1,Q)];
            const FVector Out=FVector::CrossProduct(Around,Along).GetSafeNormal();
            if(FVector::DotProduct(Out,N[0][I])>0.)
            {
                N[0][I]=Out;
                Portrait[I-PortraitStart].Normal=Frame.Project(Out);
            }
            if(Row==1)Face(First,I,J);
            if(Row+1==Last)Face(Offset(Last,0),J,I);
            else
            {
                const int32 U=Offset(Row+1,Q),V=Offset(Row+1,Q+1);
                Face(I,U,J); Face(U,V,J);
            }
        }
    };
    auto Orb=[&](FVector V,double A,double B,double H,uint32 Low,uint32 High,int32 Count=10)
    {
        const int32 Rows=std::max(6,Count/2);
        std::vector<FSection> Rings;
        for(int32 Row=0;Row<=Rows;++Row)
        {
            const double T=3.141592653589793*Row/Rows;
            Rings.push_back({V-ZAxis*(std::cos(T)*H),std::sin(T)*A,std::sin(T)*B,2*Row<Rows?Low:High});
        }
        Sweep(XAxis,Rings,Count,.0);
    };
    auto Lock=[&](FVector Root,FVector Bend,FVector Tip,double Radius,uint32 Low,uint32 High,FVector Guide)
    {
        Sweep(Guide,{{Root,0,0,Low},{Root*.43+Bend*.57,Radius,.82*Radius,Low},
            {Bend,Radius,.9*Radius,High},{Bend*.47+Tip*.53,.57*Radius,.43*Radius,High},
            {Tip,0,0,High}},8,.15);
    };
    auto Disc=[&](FVector V,double S,double R,double D,uint32 Low,uint32 High)
    {
        const FVector Axis=YAxis*(D*S);
        Sweep(XAxis,{{V-Axis,0,0,Low},{V-Axis*.75,.93*R,.93*R,Low},{V,R,R,Low},
            {V+Axis*.62,R,R,High},{V+Axis*.94,.86*R,.86*R,High},{V+Axis,0,0,High}},16,0.);
    };

    auto Strand=[&](const std::vector<FVector>& Path,FVector Guide,double R,uint32 Colour,int32 Count=6)
    {
        std::vector<FSection> Points;
        Points.push_back({Path.front()+(Path.front()-Path[1]).GetSafeNormal()*R*.5,0,0,Colour});
        for(FVector V:Path) Points.push_back({V,R,R,Colour});
        Points.push_back({Path.back()+(Path.back()-Path[Path.size()-2]).GetSafeNormal()*R*.5,0,0,Colour});
        Sweep(Guide,Points,Count,.0);
    };
    auto Rim=[&](FVector V,double S,double W,double H,double R,uint32 Colour,double Wrap,double Dip)
    {
        std::vector<FVector> Circle;
        for(int32 I=0;I<=28;++I)
        {
            const double T=I*6.283185307179586/28.;
            const double Q=std::cos(T);
            Circle.push_back(V+FVector(-Wrap*Q,W*S*Q,H*std::sin(T)*(1.-Dip*Q)+Dip*Q));
        }
        Strand(Circle,XAxis,R,Colour);
    };
    if(Persona==1)
    {
        #include "DrivAllan.inl"
    }
    if(Persona==2)
    {
        // White cowl wrapping the back of the head, flush temple plates
        // and a continuous, low-profile mirrored lens.
        Orb({38.97,0.,150.5},11.34,8.57,9.24,0xd2dfed,0xf5fcff,22);
        Orb({34.17,0.,146.8},5.94,8.38,6.11,0xc3d6e4,0xe4f3fc,18);
        for(double S:{-1.,1.})
        {
            Orb({38.21,7.52*S,146.7},3.72,1.65,4.74,0xbfcfdd,0xe8f2ff,14);
            Disc({38.52,8.45*S,147.33},S,2.79,.95,0x9eb1cb,0xf4fbff);
            Lock({38.3,6.3*S,151.},{41.97,7.2*S,146.4},
                {41.3,5.35*S,140.51},1.94,0xedf7ff,0xd2e2f4,YAxis);
        }
        for(int32 Layer=0;Layer<3;++Layer)
        {
            std::vector<FSection> Lens;
            const double Angle=Layer==0?1.64:Layer==1?1.35:1.27;
            const double Radius=Layer==0?12.2:Layer==1?12.82:13.;
            const double H=Layer==0?2.72:Layer==1?1.14:.57;
            const int32 From=P[0].Num();
            for(int32 I=0;I<=28;++I)
            {
                const double T=(I/14.-1.)*Angle,Side=std::sin(T);
                const double Hump=std::sqrt(Sat(1.-std::pow((I-14.)/14.,6.)));
                Lens.push_back({{39.7+Radius*std::cos(T),(9.54+Layer*.25)*Side,147.34+.52*Side*Side},
                    H*Hump,.64*Hump,Layer==0?0xf5faffu:Layer==1?0x123552u:0x0eb4f8u});
            }
            Sweep(ZAxis,Lens,12,.0);
            if(Layer==2)for(int32 I=From;I<P[0].Num();++I)
            {
                const double T=(P[0][I].Z-146.7)/1.7;
                Swatches[0][I]=Mix(FColor(0,29,52),FColor(8,117,162),T);
            }
        }
    }

    if(Persona==3)
    {
        // Yellow profile, rounded cranium, prominent muzzle and two hairs.
        const uint32 Gold=0xffdb24,Shade=0xe6ac12;
        Sweep(XAxis,{{{38.,0.,136.1},0,0,Shade},{{38.2,0.,137.2},7.48,7.1,Shade},
            {{38.9,0.,140.2},10.64,8.71,Gold},{{39.,0.,145.2},10.54,9.41,Gold},
            {{38.7,0.,151.1},10.94,10.44,Gold},{{38.3,0.,155.19},11.5,10.83,Gold},
            {{38.,0.,159.36},10.94,10.58,Gold},{{38.,0.,162.65},9.22,9.1,Gold},
            {{38.,0.,165.27},6.03,5.9,Gold},{{38.,0.,166.32},3.22,3.08,Gold},
            {{38.,0.,166.84},0,0,Gold}},28,.0);
        Orb({47.78,0.,140.66},6.83,8.51,5.41,0xa27143,0xce9e66,26);
        Orb({49.65,0.,142.45},5.55,7.91,3.37,0xbb874f,0xd3a366,24);
        Orb({51.83,0.,146.58},4.6,2.17,1.95,0xf6bd17,0xffdf30,20);
        for(double S:{-1.,1.})
        {
            Orb({36.05,9.1*S,146.},2.14,1.63,2.84,Shade,Gold,14);
            Disc({36.4,10.47*S,146.1},S,1.14,.32,0xbd8118,0xe9ac1c);
            // Raised white eyes with aligned pupils.

            Orb({49.73,4.53*S,151.2},4.51,4.65,4.75,0xe5ecf3,0xfcffff,20);
            Orb({54.,4.26*S,150.97},.49,.79,.81,0x18101a,0x211c1a,12);
            Strand({{54.89,0.,141.2},{54.48,2.8*S,141.29},{53.2,5.12*S,141.52},
                {51.53,6.65*S,141.85},{50.67,7.41*S,142.33}},ZAxis,.17,0x573e23);
            Strand({{28.71,6.51*S,149.72},{31.03,8.48*S,154.4},
                {32.78,9.53*S,150.01},{35.34,10.53*S,154.47},
                {37.1,10.61*S,149.6}},YAxis,.17,0x342718);
        }
        for(double X:{35.27,40.14})
        {
            std::vector<FVector> Hair;
            for(int32 I=0;I<=16;++I)
            {
                const double T=I*3.141592653589793/16.;
                Hair.push_back({X-1.73*std::sin(T),8.22*std::cos(T),161.24+7.53*std::sin(T)});
            }
            Strand(Hair,XAxis,.156,0x291e16);
        }
    }
    if(Persona==4)
    {
        // Large cheek line, lobed chin, round wire frames and parted hair.
        const uint32 Peach=0xffc5a2,Shadow=0xd88a63,Brown=0x6a3618;
        Sweep(XAxis,{{{39.71,0.,134.69},0,0,Shadow},{{39.96,0.,135.63},8.61,8.73,Shadow},
            {{40.31,0.,138.6},10.72,10.52,Peach},{{40.51,0.,142.54},11.6,11.38,Peach},
            {{40.64,0.,146.47},11.74,11.2,Peach},{{40.52,0.,151.76},11.79,10.67,Peach},
            {{40.3,0.,156.04},10.93,9.74,Peach},{{39.69,0.,159.87},8.44,8.73,Peach},
            {{39.73,0.,162.64},4.91,4.68,Peach},{{39.7,0.,163.11},0,0,Peach}},28,.0);
        Orb({36.1,0.,154.87},8.35,10.61,8.92,0x542612,Brown,24);
        Orb({40.9,0.,160.11},10.68,9.95,4.62,0x653116,0x894822,24);
        Lock({47.,-6.38,160.44},{50.03,-2.04,159.72},{48.47,8.28,157.96},
            2.15,0x5c2c16,0x73391a,ZAxis);
        Orb({53.25,0.,146.72},4.95,2.65,2.37,0xe89b72,Peach,20);
        for(double S:{-1.,1.})
        {
            Orb({36.25,10.68*S,146.65},2.42,1.38,3.07,Shadow,Peach,14);
            Disc({36.45,11.72*S,146.58},S,1.38,.25,0xd28d68,0xe7a17b);
            Orb({49.38,2.25*S,137.59},4.51,4.01,3.87,0xe49d72,Peach,20);

            Orb({50.47,4.37*S,151.53},3.04,3.79,3.19,0xe1e8e9,0xf8ffff,18);
            Orb({53.5,4.17*S,151.21},.39,.67,.7,0x161522,0x121220,12);
            Rim({53.19,4.57*S,151.45},S,4.34,4.59,.184,0x31262a,1.,0.);
            Strand({{52.23,8.88*S,151.33},{47.,10.44*S,151.15},
                {40.31,11.*S,150.06},{36.28,10.91*S,149.14}},ZAxis,.18,0x3c2525);
            Lock({45.,3.86*S,156.82},{49.84,4.71*S,156.24},
                {47.8,8.34*S,155.79},.42,0x3b2118,0x362016,ZAxis);
            Strand({{52.29,0.,142.2},{51.98,2.88*S,142.24},
                {51.21,4.92*S,142.56},{50.23,6.42*S,143.11}},ZAxis,.15,0x793924);
        }
        Strand({{54.,-.85,151.08},{54.19,0.,151.52},{54.,.85,151.08}},XAxis,.19,0x35202a);
    }
    if(Persona==5)
    {
        // Long honey-blonde waves, curtain fringe and rose earrings.
        const uint32 Honey=0xeab574,Lemon=0xffdc98;
        Orb({38.35,0.,154.92},11.05,9.4,7.03,0xc18449,0xf2c382,22);
        Orb({33.,0.,150.1},7.67,9.89,9.37,0xc28a4c,Honey,20);
        for(double S:{-1.,1.})
        {
            for(int32 I=0;I<5;++I)
            {
                const double Y=(.79+I*1.42)*S;
                Lock({42.06,Y*.62,160.07},{48.37-.22*I,Y,155.24},
                    {50.7-.21*I*I,Y*1.18,150.13+.4*std::sin(3.1*I)},
                    1.55,I%2?Honey:0xe0a566,I%2?Lemon:0xf5c881,YAxis);
            }
            for(int32 I=0;I<7;++I)
            {
                const double T=I/6.,Y=S*(1.8+9.5*std::sin(T*1.63)),X=28.44+11.25*T*T;
                const double F=I%2?1.37:-.72;
                const uint32 Dye=I%2?0xe5a563:0xc9914e;
                const uint32 Gleam=I%2?0xffda92:0xf6c983;
                Sweep(YAxis,{{{39.,Y*.36,159.36},0,0,Dye},
                    {{.38*39.+.62*X,Y*.71,156.75},2.3,2.82,Gleam},
                    {{X,Y*.92,152.4},2.39,2.44,Dye},
                    {{X-.94,Y,148.8+F},2.43,2.51,Gleam},
                    {{X-3.45,Y+S,146.62+F+3.3*(1.-T)},2.1,2.21,Dye},
                    {{X-6.91,Y+S,144.18+F+6.18*(1.-T)},2.3,2.2,Gleam},
                    {{X-9.34,Y,142.26+F+6.84*(1.-T)},1.86,1.97,Dye},
                    {{X-12.82,Y+1.77*S,141.86+F+7.12*(1.-T)},1.14,1.45,Gleam},
                    {{X-14.7+T*1.2,Y+S,143.11+F+5.1*(1.-T)},0,0,Lemon}},10,.12);
            }
            Lock({43.,5.1*S,156.32},{46.16,7.02*S,152.12},{44.85,7.98*S,145.54},
                1.72,Honey,Lemon,YAxis);
            Sweep(YAxis,{{{45.15,6.11*S,152.48},0,0,Honey},{{43.17,7.68*S,148.52},1.78,1.42,0xffdf96},
                {{41.42,8.04*S,145.12},1.55,1.12,Honey},{{41.81,8.4*S,141.71},1.4,1.22,Lemon},
                {{42.83,8.6*S,138.11},1.02,.92,Honey},{{41.69,8.8*S,135.96},.67,.67,Lemon},
                {{39.26,8.61*S,136.7},0,0,Honey}},10,.09);
            Disc({39.39,9.02*S,144.3},S,.71,.46,0xe76295,0xffc3d8);
            Orb({39.43,9.57*S,142.33},.75,.75,1.27,0xc23670,0xff80bc);
            // Lash line, iris, pupil, catchlight and brow on each side.
            Orb({48.81,3.06*S,147.3},.94,1.88,.94,0x884f44,0x502b26,16);
            Orb({48.92,3.*S,147.24},1.05,1.81,.82,0xebded3,0xfff8ea,16);
            Orb({49.74,2.77*S,147.17},.51,.69,.68,0x4194b3,0x1b394c,14);
            Orb({50.04,2.77*S,147.17},.28,.4,.52,0x102334,0x15131c,10);
            Orb({50.26,2.62*S,147.38},.12,.14,.14,0xfffaf3,0xffffff,8);
            Lock({49.41,1.45*S,149.16},{48.77,3.69*S,149.77},
                {46.88,5.58*S,149.24},.26,0x805039,0x94613c,ZAxis);
            Lock({49.62,2.13*S,147.89},{49.25,3.76*S,147.91},
                {48.29,5.67*S,147.92},.19,0x2e1517,0x2c1921,ZAxis);

            Orb({49.61,.64*S,141.87},.64,1.03,.34,0xab3048,0xdf4764,12);
        }
        Orb({49.51,0.,141.16},.76,1.56,.39,0xce344e,0xf5727f,14);
    }

    if(Persona==6)
    {
        // Two long carbon ear housings. The front panel glows orange,
        // with a narrower strip on the back for the chase camera.
        for(double S:{-1.,1.})
        {
            Disc({38.,10.25*S,152.4},S,3.35,1.41,0x180e36,0x6045cb);
            Disc({38.,11.6*S,152.4},S,2.37,.36,0xff4f19,0xffa931);
            Disc({38.,11.97*S,152.4},S,1.55,.22,0x302052,0x2a1c46);
            const FVector Base(39.,6.02*S,157.),End(29.,12.78*S,181.4);
            const FVector D=End-Base;
            Sweep(YAxis,{{Base-D*.12,0,0,0x251b38},{Base,2.51,2.8,0x33204b},
                {Base+D*.17,2.78,2.5,0x7557ed},{Base+D*.31,3.12,2.45,0x9268ff},
                {Base+D*.77,3.39,2.,0x8051ef},{Base+D*.94,2.9,1.6,0x6741bf},
                {End+D*.015,1.82,1.1,0x462d81},{End+D*.039,0,0,0x23173e}},12,.06);
            for(double E:{-1.,1.})
            {
                const FVector Out=FVector(.92,0.,.39)*E;
                const double R=E<0.?.82:1.85;
                Sweep(YAxis,{{Base+D*.14+Out*1.86,0,0,0x2e1955},
                    {Base+D*.26+Out*2.28,R*.73,.67,0xf7470e},
                    {Base+D*.67+Out*1.95,R,.62,0xffad23},
                    {Base+D*.84+Out*1.71,R*.97,.59,0xff7b12},
                    {Base+D*.92+Out*1.55,R*.72,.54,0xff471e},
                    {Base+D*.98+Out*1.23,0,0,0x9b2e2c}},10,0.);
            }
            Orb({49.83,3.09*S,141.69},3.3,3.91,2.91,0x331c65,0x9f81ff,14);
            for(int32 J=0;J<3;++J)
                Strand({{51.3-J*.45,5.6*S,142.23-J*.86},
                    {48.1-J*.49,8.3*S,142.7-J*.86}},ZAxis,.182,0xff8829);
        }
        Orb({45.38,0.,141.24},6.9,7.7,4.65,0x1b1532,0x5b37a4,18);
        Orb({52.36,0.,143.69},1.55,1.89,1.11,0xd4321d,0xff952a,12);
    }
    if(Persona==7)
    {
        // Paired swept gold fins, stepped down in three blades.
        for(double S:{-1.,1.})
        {
            for(int32 I=0;I<3;++I)
            {
                const FVector A(43.1,8.74*S,151.93-I*.31);
                const FVector B(34.02,(10.6+.12*I)*S,156.01-I*2.47);
                const FVector C(16.58+3.4*I,(12.41-.62*I)*S,164.62-I*5.12);
                Sweep(YAxis,{{A,0,0,0x753a19},{A*.38+B*.62,.99,1.82,0xd17a1e},
                    {B,.99,1.61,0xffdc6b},{B*.42+C*.58,.81,1.29,0xffb627},
                    {C,0,0,0xfff2aa}},8,.18);
                Strand({A*.45+B*.55+YAxis*(S*.83),B+YAxis*(S*1.01),
                    B*.45+C*.55+YAxis*(S*.79)},YAxis,.15,0xffedac);
            }
            Disc({40.35,10.18*S,152.2},S,3.03,1.2,0x1b1724,0x191a25);
            Disc({40.35,11.4*S,152.2},S,2.52,.44,0x7f4917,0xffc74b);
            Disc({40.35,11.82*S,152.2},S,1.64,.22,0x0e131b,0x423b32);
            Disc({40.35,12.03*S,152.2},S,.73,.18,0xffaf29,0xffee91);
        }
    }
    if(Persona==8)
    {
        // A three-strand plait sweeps out from a cream tie at the nape.
        for(double S:{-1.,1.})
        {
            Lock({37.,6.21*S,151.18},{33.,7.32*S,146.72},
                {30.04,7.72*S,141.67},1.43,0x752c16,0xbc521d,YAxis);
            Disc({38.81,8.42*S,144.33},S,.48,.36,0x738479,0xffe5b2);
            Lock({34.47,5.61*S,148.76},{29.94,6.65*S,147.87},
                {23.27,9.16*S,148.66},1.45,0x892915,0xe67d32,YAxis);
        }
        auto Braid=[&](double T){return FVector(31.-32.12*T,6.12+6.2*std::sin(T*2.1),147.64+3.03*std::sin(T*3.9));};
        for(int32 I=0;I<3;++I)
        {
            std::vector<FSection> Coil;
            for(int32 J=0;J<=38;++J)
            {
                const double T=J/38.,Angle=15.1*T+I*2.0943951;
                const double Radius=(1.75-.86*T)*Sat((1.-T)*6.);
                const FVector Shift(0.,std::cos(Angle)*1.75,std::sin(2.*Angle)*.9);
                Coil.push_back({Braid(T)+Shift*(1.-T*.7),Radius,Radius,
                    I==0?0xb44218u:(I==1?0xe1581cu:0x8d2c0eu)});
            }
            Sweep(YAxis,Coil,8,.095);
        }
        for(double T:{.12,.81})
        {
            const double R=T<.4?3.43:1.94;
            Sweep(YAxis,{{Braid(T-.046),0,0,0x1c3a27},{Braid(T-.032),R,R*.82,0xffd586},
                {Braid(T-.022),R,R*.82,0xffe8bc},{Braid(T-.02),R,R*.82,0x1a6846},
                {Braid(T+.02),R,R*.82,0x259859},{Braid(T+.023),R,R*.82,0xffe8bc},
                {Braid(T+.032),R,R*.82,0xffd586},{Braid(T+.046),0,0,0x18412b}},12,.015);
        }
    }
}

