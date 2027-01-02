// Valid only for the verified 23,563-vertex rig. Face offsets name original
// surface strips, not packed vertex ranges. Bind once, animate by reference.
inline void FDrivOutfit::Bind(const FDrivMotion& Clip,TArray<FVector>* P,TArray<FVector>* N,
              TArray<FVector2D>* UV,TArray<FColor>* Swatches,TArray<int32>* Faces)
{
    Read();
    if(!Enabled || Clip.Verts!=23563) { Enabled=false; return; }
    auto& C=Swatches[0];
    const FSwatch Frame(BikePalette[Bike]);
    if(Persona) { Helmet=0; Glasses=0; Jersey=0; Bibs=0; Gloves=0; Socks=0; Shoes=0; }
    HelmetFinish.Resolve(Helmet);
    ShirtFinish.Resolve(Jersey);
    BibFinish.Resolve(Bibs);
    const FSwatch Lid=HelmetFinish.Palette(HelmetPalette[Helmet>=10?0:Helmet]);
    const FSwatch Shirt=ShirtFinish.Palette(JerseyPalette[Jersey]);
    const FSwatch Shorts=BibFinish.Palette(BibsPalette[Bibs],true);
    const FSwatch Lens(GlassesPalette[Glasses]),Hands(GlovesPalette[Gloves]),
        Knitwear(SocksPalette[Socks]),Feet(ShoesPalette[Shoes]);
    const auto Id=[&](int32 I){return int32(Clip.Index(I));};
    const auto Rest=[&](int32 I)
    {
        const auto* V=Clip.Samples+9*I;
        return .01*FVector(FDrivMotion::Coord(V),FDrivMotion::Coord(V+2),FDrivMotion::Coord(V+4));
    };
    auto Zone=[&](int32 Start,int32 End,auto Func)
    {
        std::vector<bool> Done(Clip.Shirt,false);
        for(int32 K=Start;K<End;++K)
        {
            const int32 I=Id(K);
            if(!Done[I]){Done[I]=true; Func(I,Rest(I));}
        }
    };
    auto Paint=[&](int32 Start,int32 End,FColor Ink)
    {
        for(int32 K=Start;K<End;++K) C[Id(K)]=Ink;
    };
    auto Grid=[&](int32 Start,int32 Count,int32 Last,auto Func)
    {
        for(int32 Row=0;Row<=Last;++Row)
        for(int32 Q=0;Q<Count;++Q)
        {
            const int32 K=Start+6*(Count*std::min(Row,Last-1)+Q)+(Row==Last?2:0);
            Func(Id(K),Row,Q);
        }
    };

    for(int32 Base:{0,16674})
    {
        // The six rim graphics are separate mouldings, three per side.
        // Use a subdued carbon panel, a team colour and a fine finish mark.
        for(int32 Strip=Base+14772;Strip<Base+16644;Strip+=312)
        {
            Paint(Strip,Strip+192,Mix(FColor(43,48,57),Frame.Main,.29));
            Paint(Strip+192,Strip+264,Mix(Frame.Trim,Frame.Main,.13));
            Paint(Strip+264,Strip+312,Mix(FColor(85,92,98),Frame.Trim,.31));
        }
        if(Bike==2)
        {
            // A darker spoke bed and bright bead line accent the deep rims.
            Paint(Base+3168,Base+3696,Mix(FColor(56,62,72),Frame.Main,.11));
            Paint(Base+7920,Base+8448,Mix(FColor(56,62,72),Frame.Main,.11));
        }
        const FColor Sidewall=Bike==1 ? FColor(180,129,81) : FColor(33,33,36);
        Paint(Base+2112,Base+3168,Sidewall);
        Paint(Base+8448,Base+9504,Sidewall);
    }
    // Cross sections vary independently of paint. Resize the down tube
    // and the raised lettering about the same axle to avoid floating marks.
    constexpr double Width[]={.93,1.02,1.14};
    const FVector BB(-10.5,0.,27.2),Axis=FVector(49.2,0.,47.8).GetSafeNormal();
    auto Resize=[&](int32 I,FVector)
    {
        const FVector Rel=P[0][I]-BB;
        const double L=FVector::DotProduct(Rel,Axis);
        Shell.push_back({I,(Rel-Axis*L)*(Width[Bike]-1.)});
    };
    Zone(33348,34188,Resize);
    Zone(50070,51798,Resize);
    Zone(33348,35196,[&](int32 I,FVector)
    {
        const auto& V=P[0][I];
        const double L=FVector::DotProduct(V-BB,Axis);
        const double Split=25.+Bike*7.;
        C[I]=L<Split?Frame.Dark:Frame.Main;
        if(V.Z>75.) C[I]=V.X<-16.?Frame.Dark:(V.X>24.?Frame.Trim:Frame.Main);
        if(L>19. && L<22.) C[I]=Frame.Trim;
    });
    Paint(50070,51798,FColor(240,239,236));
    Paint(46860,47028,Frame.Main); Paint(48144,48312,Frame.Trim);
    for(int32 Offset:{0,1296})
    {
        Zone(35868+Offset,36534+Offset,[&](int32 I,FVector V)
        {
            C[I]=V.Z>52.?Frame.Main:(V.Z>44.?Frame.Trim:Frame.Dark);
        });
    }

    // Textile on top of the handlebar makes one continuous overlapping
    // wrap. Colour the existing 22 ring sections so they still steer with
    // the grips and the computer in FDrivCockpit.
    for(int32 Start:{40752,42900})
    {
        Grid(Start,12,22,[&](int32 I,int32 R,int32 Q){
            const double Turn=R*.57+Q/12.;
            const double Lap=Turn-std::floor(Turn);
            const FColor Tape=Mix(FColor(23,27,34),Frame.Dark,.38);
            C[I]=R==1 ? Frame.Trim : R==2 ? Frame.Main :
                Mix(Tape,FColor(108,116,127),.31*std::exp(-Square((Lap-.54)/.13)));
            C[I].A=96;
        });
    }
    Zone(45804,46476,[&](int32 I,FVector V){
        const double Fade=Sat((V.Z-85.98)*2.);
        C[I]=Mix(FColor(19,26,35),FColor(85,159,173),Fade*Sat(1.18-.08*std::abs(V.X-55.)));
        C[I].A=192;
    });
    // Two opposing bottle bands, a drop shadow under the cap and a
    // contrasting pull valve. Use the actual bottle bases, not world Z.
    for(int32 Side=0;Side<2;++Side)
    {
        Zone(Side?47808:46524,Side?49044:47760,[&](int32 I,FVector){
            const FVector D=Side ? FVector(-.28,0.,.96):Axis;
            const FVector Origin=Side ? FVector(-8.55,0.,43.6) :
                BB+Axis*22.1+FVector::CrossProduct(Axis,FVector::RightVector)*7.26;
            const double A=FVector::DotProduct(P[0][I]-Origin,D);
            const double L=A+.37*P[0][I].Y;
            const FColor Frost=Mix(Frame.Trim,FColor(226,240,239),.74);
            C[I]=A>19. ? Frame.Trim : A>16.75 ? Frame.Dark :
                 L>10.3 ? Frost : L>9.4 ? Frame.Dark : L>6. ? Frame.Main : Frost;
            C[I].A=160;
        });
    }
    for(int32 Base:{0,16674})
    {
        for(int32 R:{7,8,9,13,14,15})for(int32 Q=0;Q<88;++Q)
        {
            const int32 I=Id(Base+6*(R*88+Q));
            const int32 Grain=(3*Q+R)%11;
            const double Layer=R==7 || R==15 ? .19 : .035;
            C[I]=Mix(FColor(24,28,35),Frame.Main,Layer+.044*std::sin(Grain*.81));
            C[I].A=160;
        }
    }

    // Keep the helmet liner, crown and reflectors together while changing
    // the rear taper. Vents retain their recessed original surface values.
    constexpr double Tail[]={-.4,.3,2.8,1.4,1.1,-.2,3.6,.7,1.9,2.3};
    constexpr double Crown[]={0.,-.3,.2,-.7,.4,-.2,-.4,.6,.25,-.5};
    if(Helmet<10) Zone(65718,86898,[&](int32 I,FVector V)
    {
        const double Aft=Sat((39.-V.X)/15.),High=Sat((V.Z-151.)/10.);
        Shell.push_back({I,FVector(-Aft*Aft*Tail[Helmet],0.,High*Crown[Helmet])});
        const double Y=std::abs(V.Y+1.2);
        if(C[I].R>160 && C[I].G<110) C[I]=Lid.Trim;
        else if(C[I].G>44)
        {
            const FColor Stripe=Helmet==4 || Helmet==8?Lid.Main:Lid.Dark;
            const bool Mark=Helmet==8?std::abs(Y-3.2)<1.2:
                (Helmet==5?High<.21:(Helmet==4?Y<2.:Y>8.6-.4*(Helmet%4)));
            C[I]=Dim(Mark?(Helmet==8 || Helmet==4?Lid.Dark:Lid.Trim):Mix(Lid.Main,Stripe,Y*.027),C[I].G/238.);
        }
    });
    constexpr double Visor[]={1.,.81,.94,.85,1.06,.9,1.10,.88,.77,1.13};
    Zone(63846,65502,[&](int32 I,FVector V)
    {
        const double T=Sat((V.Z-144.5)/5.7);
        Shell.push_back({I,FVector(0.,0.,(V.Z-149.9)*(Visor[Glasses]-1.))});
        C[I]=Mix(Mix(Lens.Dark,Lens.Main,T*1.35),Lens.Trim,.76*Sat(1.-std::abs(T-.78)*6.));
    });
    Paint(65502,65718,Lens.Dark);

    // Fit the upper body from the saddle to the shoulder and continue the
    // same transform across the neck. The wrist and cleat anchors stay fixed.
    const double Scale=std::clamp((Height-185.)/30.,-1.25,1.25);
    Reach=Scale*3.25; Lift=Scale*7.9;
    TorsoWidth=1.+(Build-1)*.105+Scale*.032;
    if(Persona) TorsoWidth*=Shape[Persona-1];
    auto Size=[&](int32 I,double Amount,double WidthWeight)
    {
        Body.push_back({I,float(Reach*Amount),float(Lift*Amount),float(1.+(TorsoWidth-1.)*WidthWeight)});
    };
    Zone(55050,86898,[&](int32 I,FVector){Size(I,1.,0.);});
    Zone(96450,96774,[&](int32 I,FVector){Size(I,1.,.25);});
    Grid(93378,32,16,[&](int32 I,int32 Row,int32 Q)
    {
        Size(I,0.,1.);
        const double T=std::abs(std::sin(Q*6.283185307179586/32.));
        C[I]=Mix(Shorts.Main,Shorts.Dark,T*T*T*.84);
        if(Row==13 && T>.78) C[I]=Mix(Shorts.Dark,Shorts.Trim,.28);
    });
    for(int32 Side=0;Side<2;++Side)
    {
        const int32 Shoe=86898+3240*Side,Leg=96774+10938*Side,Arm=102054+10938*Side;
        const int32 Glove=Arm+3456;
        Paint(Shoe+720,Shoe+1392,Feet.Dark);
        Grid(Shoe+1392,14,10,[&](int32 I,int32 Row,int32 Q)
        {
            C[I]=Row<1+Shoes%3?Feet.Trim:(Row==10 && Shoes%2?Feet.Dark:Feet.Main);
            if(Row==6 && Q%7<2) C[I]=Mix(Feet.Main,Feet.Dark,.38);
        });
        Paint(Shoe+2232,Shoe+2292,Feet.Trim);
        Paint(Shoe+2292,Shoe+2532,Feet.Dark);
        Paint(Shoe+2532,Shoe+2700,Feet.Trim);
        Grid(Leg,22,40,[&](int32 I,int32 Row,int32 Q)
        {
            Size(I,0.,1.-Sat(Row/24.));
            const double SidePanel=(Side?-1.:1.)*std::sin(Q*6.283185307179586/22.);
            const int32 Hem=Bibs==2?7:(Bibs==4?11:9);
            const int32 Top=Socks==2 || Socks==7?30:(Socks==3 || Socks==6?24:26);
            if(Row<=Hem)
            {
                if(BibFinish.Pattern)
                {
                    const double Rise=double(Row)/Hem;
                    const double Panel=Bibs==1?.85:Bibs==3?.52+.3*Rise:
                        Bibs==4?.81-.33*Rise:Bibs==7?.64:.5+.35*Square(Rise);
                    C[I]=SidePanel>Panel || Row>=Hem-1?Shorts.Dark:Shorts.Main;
                    if(((Bibs==2 || Bibs==5 || Bibs==6) && Row==Hem-1) ||
                       (Bibs==1 && SidePanel>.93 && Row==Hem-2) ||
                       (Bibs==3 && SidePanel>.63 && Row==Hem-1) ||
                       (Bibs==4 && SidePanel>.92 && Row>=Hem-4 && Row<Hem-2) ||
                       (Bibs==7 && SidePanel>.75 && Row==Hem) ||
                       (Bibs==8 && SidePanel>.91 && Row>0 && Row<4)) C[I]=Shorts.Trim;
                }
                else
                {
                    C[I]=SidePanel>(Bibs==9?.3:.65)?Shorts.Dark:Shorts.Main;
                    if(Row==Hem || Row==Hem-1) C[I]=SidePanel>.86 || Bibs==1 || Bibs==8?Shorts.Trim:Shorts.Dark;
                }
            }
            else if(Row>=Top)
            {
                const int32 H=Row-Top;
                C[I]=H==0 || (H==6 && Socks==1)?Knitwear.Trim:(H<4 || (Socks==5 && H<9)?Knitwear.Dark:Knitwear.Main);
                if(Row>=36) C[I]=Dim(C[I],.9);
            }
            else if(Row<10 || Row>25) C[I]=C[Id(Leg+6*(22*14+Q))];
        });
        Grid(Arm,18,32,[&](int32 I,int32 Row,int32 Q)
        {
            const double T=1.-Sat((Row-4.)/24.);
            Size(I,T,T);
            if(Row<16)
            {
                if(ShirtFinish.Pattern)
                {
                    const int32 Edge=Jersey==1?14:Jersey==3?12:Jersey==7?11:13;
                    C[I]=Row>=Edge?Shirt.Dark:Shirt.Main;
                    if(Jersey!=1 && Row==Edge-1) C[I]=Shirt.Trim;
                    if(Jersey==2 || Jersey==5 || Jersey==6) C[I]=Row==13?Shirt.Trim:Shirt.Main;
                    if(Jersey==4 && Row<5) C[I]=Mix(Shirt.Main,Shirt.Dark,.6);
                }
                else
                {
                    C[I]=Row>=10?Shirt.Dark:Shirt.Main;
                    if((Row==12 || Row==13) && Jersey!=1) C[I]=Shirt.Trim;
                    if(Jersey==2 && Q<4 && Row<7) C[I]=Shirt.Trim;
                }
            }
            if(Row>=(Gloves==4?27:29)) C[I]=Row==31?Hands.Trim:Hands.Dark;
        });
        Paint(Glove,Glove+360,Hands.Main);
        Paint(Glove+360,Glove+630,Hands.Dark);
        Paint(Glove+1782,Glove+2142,Hands.Main);
        Paint(Glove+2142,Glove+2202,Hands.Trim);
    }
    Knit(Clip,P[1],N[1],Swatches[1],UV[1],Faces[1]);
    if(Persona){
        DressPersona(Clip,UV,Swatches,Faces,P,N);
        BindPortrait(Clip,P,N,UV,Swatches,Faces);
    }else if(Helmet>=10) BindTeamHelmet(Clip,P,N,UV,Swatches,Faces);
    BindContour(Clip,Swatches[0]);
}

inline void FDrivOutfit::Fit(TArray<FVector>* P) const
{
    if(!Enabled) return;
    for(const auto& D:Shell) P[0][D.I]=P[0][D.I]+D.Delta;
    for(const auto& D:Body)
    {
        FVector& V=P[0][D.I];
        V.X+=D.Reach; V.Z+=D.Lift; V.Y*=D.Width;
    }
    for(int32 I=0;I<ShirtCount;++I)
    {
        FVector& V=P[1][I];
        const double Amount=Torso[I];
        V.X+=Reach*Amount; V.Z+=Lift*Amount; V.Y*=TorsoWidth;
    }
}

inline void FDrivOutfit::ApplyKnit(TArray<FVector>* P,TArray<FVector>* N) const
{
    if(!Enabled) return;
    for(const auto& D:Threads)
    {
        const auto Blend=[&](const TArray<FVector>& A)
        {
            return A[D.A]*(1.-D.X-D.Y)+A[D.B]*D.X+A[D.C]*D.Y;
        };
        P[1][D.I]=Blend(P[1]);
        N[1][D.I]=Blend(N[1]).GetSafeNormal();
    }
    if(Persona) Sculpt(P,N);
    else PoseContour(P[0],N[0]);
    if(!Persona || Persona>5) for(const auto& S:Seams)
        P[1][S.I]=P[1][S.I]+N[1][S.I]*S.HeightCm;
    if(Persona) PosePortrait(P,N);
    else if(Helmet>=10) PoseTeamHelmet(P,N);
    if(!Persona || Persona>5) for(const auto& S:Seams)
    {
        FVector& Normal=N[1][S.I];
        const FVector Cross=FVector::CrossProduct(P[1][S.Right]-P[1][S.Left],
            P[1][S.Upper]-P[1][S.Lower]).GetSafeNormal();
        Normal=(Normal+Cross*(FVector::DotProduct(Cross,Normal)<0.?-1.5:1.5)).GetSafeNormal();
    }
}
