// Original DRV2 garment artwork for the men's Tour de France 2026 field.
// Source references for the 23 teams, six switch-out kits and road champions:
// cyclingnews.com/pro-cycling/racing/tour-de-france-bikes-2026/
// domestiquecycling.com/en/news/tour-de-france-2026-the-six-special-edition-jerseys-set-to-light-up-the-peloton/
// domestiquecycling.com/en/news/12-national-jerseys-in-the-tour-de-france/
// Each team uses six anonymous ambient riders, with no race number or user identity.
#pragma once
#include <cstring>

struct FCalpeArt
{
    enum EChamp : uint8 { Club, Mexico, Worlds, Norway, Denmark, USA, Czechia, France, Colombia,
                          NewZealand, Britain, Germany, Kazakhstan };
    static constexpr int32 TeamCount=23;
    static constexpr uint32 Snow=0xfffefa, Black=0x11131b, Gold=0xffc318, Red=0xe50930, Royal=0x094c9f;
    struct FStrip
    {
        const char *Title,*Sponsor,*Bike;
        uint32 Main,Accent,ArmL,ArmR,Ink,Bib,Frame;
        EChamp Champion=Club, Second=Club;
    };
    // Keep IDs stable for photo previews. All colours are local to the camp.
    static const FStrip& Squad(int32 ID)
    {
        static constexpr FStrip Teams[]={
            {"UAE","EMIRATES XRG","COLNAGO",Snow,Red,Black,Black,Black,Black,0x252830,Mexico,Worlds},
            {"VISMA","LEASE A BIKE","CERVELO",0x191925,0xffd426,0x161825,0x161825,Snow,0x13151b,0x24242a},
            {"ALPECIN","PREMIER TECH","CANYON",0x0857b0,0xd8143b,0x0755b7,0x0755b7,Snow,0x0a1532,0x1b2981},
            {"UNO-X","MOBILITY","RIDLEY",0xe51320,0xffd000,0xe5141c,0xe5141c,Black,Black,0xce1723,Norway,Denmark},
            {"LIDL","TREK","TREK",0x074cb4,0xffd500,0xdd101b,0x1566cd,Snow,0x071c4b,0xe43326,USA,Czechia},
            {"BAHRAIN","VICTORIOUS","BIANCHI",0x112638,0x86e0d4,0x64ded0,0x64ded0,Snow,0x101925,0x6bdbcd},
            {"CAJA RURAL","SEGUROS RGA","MMR",Snow,0x078646,0x078646,0x078646,0x006f35,Black,0x0c6c4b},
            {"COFIDIS","LOOK","LOOK",0xc71127,0xffd31e,0xde1021,0xde1021,Snow,0x211720,0xce1731},
            {"DECATHLON","CMA CGM","VAN RYSEL",0x103aac,0xef2845,0x1cd6ce,0x122340,Snow,0x101725,0x182947},
            {"EF","EASYPOST","CANNONDALE",0xf7449b,0xd8deee,0xff70bf,0xfa57b0,0x1c1422,Black,0xdc528e},
            {"GROUPAMA","FDJ UNITED","WILIER",0x0b50ba,0xed203a,0x0b50ba,0xe91b31,Snow,0x091d42,0x1052b3,France},
            {"LOTTO","INTERMARCHE","ORBEA",0xc40e28,0x2c1122,0xba0e1f,0xd81930,Snow,Black,0xaf1631},
            {"M","MOVISTAR","CANYON",0x0078df,0x29c5ff,0x007bdc,0x007bdc,Snow,0x091f4b,0x025ac9},
            {"NETCOMPANY","INEOS","PINARELLO",0x657974,0xb8c6b5,0x687b76,0x687b76,Snow,Black,0x465b57,Colombia},
            {"NSN","SCOTT","SCOTT",0x75cfff,0xff701e,0x36b4ec,0xff681b,0x101932,0x151831,0x3b8ac3,NewZealand},
            {"PINARELLO","Q36.5","PINARELLO",0xb6e2f4,0xca9a43,0xc3daeb,0xc3daeb,0x102545,0x14203a,0x83b1be,Britain},
            {"RED BULL","BORA HANSGROHE","SPECIALIZED",Snow,0xeb1a37,0x1b47ae,0x1b47ae,0x10265f,0x101b3d,0x153b91},
            {"SOUDAL","QUICK-STEP","SPECIALIZED",0x0052b6,0xccff36,0x073d95,0x0857be,Snow,0x061f50,0x0f3895},
            {"JAYCO","ALULA","GIANT",0x7b3ac6,0xb8ff28,0x7e56d2,0x9f55cc,Snow,0x292738,0x702ab8,Germany},
            {"PICNIC","POSTNL","LAPIERRE",0x151622,0xff7418,0x222633,0x222633,Snow,0x101520,0x273145},
            {"TOTAL","ENERGIES","CUBE",Snow,0x0054bd,0xf7273f,0x21b6e3,0x063fa0,0x102d68,0x0045a6},
            {"TUDOR","BMC","BMC",0x15161b,0xdf1028,0x16181a,0x16181a,Snow,Black,0x171718},
            {"XDS","ASTANA","X-LAB",0x4ad0ed,0xebd154,0x47c9ed,0x47c9ed,0x0a2852,0x132137,0x157491,Kazakhstan}
        };
        static_assert(sizeof(Teams)/sizeof(Teams[0])==TeamCount);
        return Teams[ID-1];
    }
    static bool Dark(uint32 C)
    {
        return (((C>>16)&255)*3 + ((C>>8)&255)*6 + (C&255)) < 1350;
    }
    static uint32 Contrast(uint32 C){return Dark(C)?Snow:Black;}
    static uint32 Field(const FStrip& S,EChamp C)
    {
        switch(C){
            case Club:return S.Main;
            case Norway:case Denmark:return 0xdb1028;
            case Kazakhstan:return 0x13bdd5;
            default:return Snow;
        }
    }
    static FColor Colour(uint32 Hex,double Light=1.)
    {
        const auto Channel=[Light](uint32 Value){return uint8(FMath::Min(255.,(Value&255)*Light));};
        return FColor(Channel(Hex>>16),Channel(Hex>>8),Channel(Hex));
    }
    TArray<FColor> Body[6],Jersey,Print;
    TArray<FVector> DyeP,DyeN;
    TArray<FVector2D> DyeUV;
    TArray<int32> DyeI;

    // Each decal triangle lives in a *single* animated triangle of the DRV2
    // garment. Clip once per kit and just apply three weights per vertex in
    // the ride, even on the seams of the arm, pocket and moving bib panels.
    struct FPin { int32 Surface,A,B,C; double W0,W1,W2,Height; };
    TArray<FPin> Pins;
    struct Dot { double X,Y; };
    struct Patch { int32 A,B,C; Dot D,E,F; };
    TArray<Patch> Cloth;
    int32 Surface=1;
    void Fit(const FDrivRiders& Rig)
    {
        int32 Index=0;
        for(const FPin& Pin:Pins)
        {
            const auto& P=Rig.Positions[Pin.Surface];
            const auto& N=Rig.Normals[Pin.Surface];
            const FVector Unit=(N[Pin.A]*Pin.W0+N[Pin.B]*Pin.W1+N[Pin.C]*Pin.W2).GetSafeNormal();
            DyeN[Index]=Unit;
            DyeP[Index++]=P[Pin.A]*Pin.W0+P[Pin.B]*Pin.W1+P[Pin.C]*Pin.W2+Unit*Pin.Height;
        }
    }
    void Panel(int32 L,int32 R,int32 Rows,int32 Stride,int32 Origin,double Centre,double Span,
               const double* Y)
    {
        Cloth.SetNumUninitialized(0);
        for(int32 J=0;J<Rows;++J)for(int32 I=L;I<R;++I)
        {
            const int32 A=Origin+J*Stride+I,B=A+1,C=A+Stride,D=C+1;
            const double X0=(I-Centre)/Span,X1=(I+1.-Centre)/Span;
            const Dot Q0{X0,Y[J]},Q1{X1,Y[J]},Q2{X0,Y[J+1]},Q3{X1,Y[J+1]};
            Cloth.Add({A,B,C,Q0,Q1,Q2});
            Cloth.Add({B,D,C,Q1,Q3,Q2});
        }
    }
    static double Edge(Dot A,Dot B,Dot D)
    {
        return (B.X-A.X)*(D.Y-A.Y)-(B.Y-A.Y)*(D.X-A.X);
    }
    void Strip(double X0,double Y0,double X1,double Y1,double X2,double Y2,double X3,double Y3,
               uint32 Ink,double Height=.12)
    {
        for(const Patch& Q:Cloth)
        {
            // Garment strips and ink quads both wind clockwise in UV space.
            Dot A[10]={{X0,Y0},{X1,Y1},{X2,Y2},{X3,Y3}},B[10];
            const Dot Bounds[4]={Q.D,Q.E,Q.F,Q.D};
            int32 Count=4;
            for(int32 K=0;K<3 && Count>=3;++K)
            {
                int32 Next=0;
                const Dot P=Bounds[K],R=Bounds[K+1];
                for(int32 I=0;I<Count;++I)
                {
                    const Dot From=A[I],To=A[(I+1)%Count];
                    const double F=Edge(P,R,From),T=Edge(P,R,To);
                    if(F<=0.)B[Next++]=From;
                    if((F<0. && T>0.) || (F>0. && T<0.)){
                        const double H=F/(F-T);
                        B[Next++]={From.X+(To.X-From.X)*H,From.Y+(To.Y-From.Y)*H};
                    }
                }
                Count=Next;
                for(int32 I=0;I<Count;++I)A[I]=B[I];
            }
            if(Count<3)continue;
            const int32 First=Pins.Num();
            const double Inv=1./Edge(Q.D,Q.E,Q.F);
            for(int32 I=0;I<Count;++I)
            {
                const double W0=Edge(Q.E,Q.F,A[I])*Inv,W1=Edge(Q.F,Q.D,A[I])*Inv;
                Pins.Add({Surface,Q.A,Q.B,Q.C,W0,W1,1.-W0-W1,Height});
                Print.Add(Colour(Ink));
                DyeUV.Add(FVector2D(A[I].X+.5,A[I].Y));
                if(I<2)continue;
                const double Area=Edge(A[0],A[I-1],A[I]);
                if(std::abs(Area)<1.e-11)continue;
                DyeI.Add(First);
                DyeI.Add(First+I-(Area<0.?1:0));
                DyeI.Add(First+I-(Area<0.?0:1));
            }
        }
    }
    void Rect(double Left,double Top,double Right,double Bottom,uint32 Ink,double Depth=.12)
    {
        Strip(Left,Top,Left,Bottom,Right,Bottom,Right,Top,Ink,Depth);
    }
    // A narrow, legible block face. Each stroke occupies a 10 by 14 grid.
    void Word(const char* S,double Centre,double Top,double Width,double Height,uint32 Ink,double Weight=2.3)
    {
        const double Step=Width/(double(std::strlen(S))*13.-3.);
        for(double Left=Centre-Width*.5;*S;++S,Left+=Step*13.)
        {
            const auto Line=[&](double X,double Y,double EndX,double EndY)
            {
                const double U=EndX-X,V=EndY-Y,R=Weight*.5/std::sqrt(U*U+V*V),DX=-V*R,DY=U*R;
                const auto Px=[&](double K){return Left+K*Step;};
                const auto Py=[&](double K){return Top+K*Height/14.;};
                Strip(Px(X-DX),Py(Y-DY),Px(X+DX),Py(Y+DY),Px(EndX+DX),Py(EndY+DY),Px(EndX-DX),Py(EndY-DY),Ink,.21);
            };
            auto TopBar=[&](){Line(0,1,10,1);};
            auto Stem=[&](){Line(1,0,1,14);};
            auto End=[&](){Line(9,0,9,14);};
            auto Foot=[&](){Line(0,13,10,13);};
            auto Bar=[&](){Line(1,7,9,7);};
            auto Bowl=[&](){Stem();TopBar();Line(9,0,9,8);Bar();};
            switch(*S)
            {
                case 'A':Line(1,14,4.7,0);Line(9,14,5.3,0);Line(2,9,8,9);break;
                case 'B':Bowl();End();Foot();break;
                case 'C':Stem();TopBar();Foot();break;
                case 'D':Stem();TopBar();Foot();Line(9,1,9,13);break;
                case 'E':Stem();TopBar();Bar();Foot();break;
                case 'F':Stem();TopBar();Bar();break;
                case 'G':Stem();TopBar();Line(5,7,10,7);Line(9,7,9,14);Foot();break;
                case 'H':Stem();Bar();End();break;
                case 'I':Line(5,0,5,14);break;
                case 'J':TopBar();End();Foot();Line(1,9,1,14);break;
                case 'K':Stem();Line(1,8,9,0);Line(4,6,9,14);break;
                case 'L':Stem();Foot();break;
                case 'M':Stem();End();Line(1,1,5,9);Line(9,1,5,9);break;
                case 'N':Stem();End();Line(1,1,9,13);break;
                case 'O':Stem();End();TopBar();Foot();break;
                case 'P':Bowl();break;
                case 'R':Bowl();Line(5,7,9.4,14);break;
                case 'S':TopBar();Line(1,0,1,8);Bar();Line(9,6,9,14);Foot();break;
                case 'T':TopBar();Line(5,0,5,14);break;
                case 'U':Stem();End();Foot();break;
                case 'V':Line(1,0,4.7,14);Line(9,0,5.3,14);break;
                case 'Q':Stem();End();TopBar();Foot();Line(5,8,10,14);break;
                case 'X':Line(1,0,9,14);Line(9,0,1,14);break;
                case 'Z':TopBar();Line(9,1,1,13);Foot();break;
                case '-':Bar();break;
                case '.':Line(4,12,6,12);break;
                case '3':TopBar();End();Bar();Foot();break;
                case '6':TopBar();Stem();Bar();Line(9,7,9,14);Foot();break;
                case '5':TopBar();Line(1,1,1,7);Bar();Line(9,7,9,13);Foot();break;
                case 'Y':Line(1,0,5,8);Line(9,0,5,8);Line(5,7,5,14);break;
                case 'W':Stem();End();Line(1,14,5,7);Line(9,14,5,7);break;
            }
        }
    }
    void Championship(const FStrip& S,EChamp C)
    {
        const uint32 Base=Field(S,C);
        uint32 Ink=Contrast(Base);
        if(C==Norway || C==Denmark){
            Rect(-.572,.292,.572,.505,Snow,.07);
            Rect(-.311,.057,-.101,.97,Snow,.074);
            if(C==Norway){
                Rect(-.572,.344,.572,.453,0x03245e,.108);
                Rect(-.259,.057,-.153,.97,0x03245e,.112);
            }
            Word(S.Title,.155,.586,.494,.107,Snow,2.7);
            Word(S.Sponsor,.155,.721,.418,.045,Snow);
            return;
        }
        if(C==Mexico){
            Rect(-.572,.06,-.196,.969,0x00804b);
            Rect(.196,.06,.572,.969,0xd8142c);
            Word("UAE",0.,.25,.331,.102,Black);
            // Copper seal against the white centre panel.
            for(int32 I=0;I<8;++I){
                const double X=-1.+I*.25,Y=X+.25;
                const double H=.062*std::sqrt(1.-X*X),J=.062*std::sqrt(1.-Y*Y);
                Strip(X*.071,.475-H,X*.071,.475+H,Y*.071,.475+J,Y*.071,.475-J,0xab712e);
            }
            Word("MEXICO",0.,.68,.33,.043,0x00593b);
            return;
        }
        if(C==USA){
            Rect(-.572,.057,.572,.38,0x14347b,.078);
            for(int32 Row=0;Row<2;++Row)for(int32 J=0;J<7;++J){
                const double X=-.45+.14*J+.064*Row,Y=.166+.108*Row;
                Strip(X-.037,Y,X,Y+.04,X+.037,Y,X,Y-.04,Snow);
                Rect(X-.04,Y-.007,X+.04,Y+.007,Snow,.13);
            }
            for(int32 J=0;J<7;++J)Rect(-.566+.166*J,.381,-.48+.166*J,.966,0xd60c28,.078);
            Rect(-.36,.45,.36,.608,0x14347b);
            Word(S.Sponsor,0.,.475,.59,.098,Snow);
            return;
        }
        if(C==NewZealand){
            Strip(-.391,.786,-.37,.812,.396,.188,.375,.174,Black);
            for(int32 J=0;J<9;++J){
                const double X=-.31+J*.077,Y=.742-J*.0625,R=.125-.009*J;
                Strip(X,Y,X+.022,Y-.017,X+R,Y-.198+J*.009,X+.029,Y-.108,Black);
                Strip(X,Y+.009,X+.106,Y-.007,X+R+.099,Y-.063,X+.032,Y-.021,Black);
            }
            Word(S.Title,0.,.114,.41,.076,Black);
            return;
        }
        if(C==Kazakhstan){
            for(int32 J=0;J<20;++J){
                const double Angle=J*6.283185307/20.,X=std::cos(Angle),Y=std::sin(Angle);
                Strip(.117*X+.018*Y,.407+.117*Y-.018*X,.137*X+.01*Y,.407+.137*Y-.01*X,
                      .193*X,.407+.193*Y,.117*X-.018*Y,.407+.117*Y+.018*X,Gold);
            }
            Rect(-.095,.313,.095,.501,Gold);
            Word("ASTANA",0.,.641,.64,.096,0x05285a);
            return;
        }
        if(C==Worlds){
            constexpr uint32 Stripes[]={0x0070bd,0xe21627,0x17171d,0xfccb13,0x0a9a47};
            for(int32 I=0;I<5;++I)Rect(-.572,.302+.054*I,.572,.356+.054*I,Stripes[I]);
        }else if(C==Czechia){
            Rect(-.572,.467,.572,.97,0xd71a34);
            Strip(-.572,.062,-.572,.97,.055,.485,.055,.474,0x123c84,.16);
        }else{
            const uint32 A=C==France?0x0b43a2:C==Germany?Black:C==Britain?0xd7192d:0xffce09;
            const uint32 B=C==Colombia?0x0e49ac:C==Germany?0xdc1933:Snow;
            const uint32 D=C==Germany?Gold:C==Britain?0x10368b:0xe31e36;
            const double Top=C==France || C==Colombia?.057:.292;
            const double Bottom=C==France || C==Colombia?.969:.595;
            Rect(-.572,Top,.572,.39,A);
            Rect(-.572,.39,.572,.515,B);
            Rect(-.572,.515,.572,Bottom,D);
            if(C==Colombia || C==France)Ink=Snow;
        }
        Word(S.Title,0.,.15,.52,.07,Ink);
        Word(S.Sponsor,0.,.704,.494,.059,(C==Czechia)?Snow:Ink);
    }

    void Pattern(int32 Team,EChamp C,bool Front)
    {
        const FStrip& S=Squad(Team);
        if(C!=Club){Championship(S,C);return;}
        const uint32 A=S.Accent;
        if(Team==1){
            Word("UAE",0.,.183,.645,.153,Black,2.35);
            Rect(-.283,.35,-.082,.382,Red);
            Rect(-.082,.35,.283,.359,0x007d43); Rect(-.082,.373,.283,.382,Black);
            Rect(-.537,.397,.537,.51,0xe30b1e);Word("EMIRATES",0.,.414,.713,.077,Snow);
            Word("XRG",0.,.535,.317,.068,Black);
            for(int32 I=0;I<6;++I){
                const double X=-.479+I*.16;
                Strip(X,.883,X+.078,.966,X+.211,.681,X+.149,.726,0xb8babe);
            }
            return;
        }
        if(Team==2){
            // Barcelona mosaic, dark Tour edition.
            for(int32 Row=0;Row<3;++Row)for(int32 I=0;I<7;++I){
                const double X=-.48+.15*I+.054*(Row%2),Y=.732+.076*Row;
                const uint32 Stone=(Row+I)%3?0x61502a:0xd0a235;
                Strip(X-.066,Y,X,Y+.047,X+.066,Y,X,Y-.047,Stone);
            }
            Strip(-.558,.254,-.558,.288,.558,.20,.558,.164,A);
            Word(S.Title,0.,.316,.766,.128,Snow,2.56);Word(S.Sponsor,0.,.482,.762,.051,A);
            return;
        }
        if(Team==3){
            Rect(-.384,.23,.384,.442,Snow,.07); Rect(-.366,.247,.366,.425,A);
            Word(S.Title,0.,.281,.625,.106,Snow,2.52);
            Word(S.Sponsor,0.,.523,.771,.061,Snow);
            Word("CANYON",0.,.769,.306,.032,Snow);
            return;
        }
        if(Team==4){
            Rect(-.572,.218,.572,.511,A);
            Word(S.Title,0.,.275,.817,.165,Black,2.8);
            Word("MOBILITY",0.,.559,.562,.063,Snow);
            Rect(-.572,.843,.572,.884,A);
            return;
        }
        if(Team==5){
            Rect(-.572,.061,.572,.154,Red);
            Rect(-.572,.164,-.255,.795,0x0795d0);
            Rect(-.572,.69,.572,.88,Red);
            Rect(-.205,.202,.205,.46,A);
            Word("LIDL",0.,.281,.357,.096,0x034893);
            Word("TREK",0.,.501,.707,.124,Snow,2.77);
            return;
        }
        switch(Team){
            case 6:
                Strip(-.55,.062,-.55,.163,.55,.859,.55,.771,0x275165);
                Strip(.55,.062,-.55,.771,-.55,.859,.55,.163,0x2b5063,.104);
                break;
            case 7:
                Rect(-.57,.06,.57,.236,A);Rect(-.57,.62,.57,.975,A);break;
            case 8:case 22:
                Rect(-.55,.173,.55,.198,A);
                if(Team==8)Strip(-.55,.744,-.55,.827,.55,.913,.55,.838,A);
                else { Rect(-.094,.679,.094,.855,A);Rect(-.072,.699,.072,.798,Black,.153); }
                break;
            case 9:case 15:
                Strip(-.56,.076,-.56,.932,-.162,.932,.242,.076,Team==9?0x0087ae:0x52b9e8);
                Strip(.293,.057,.16,.957,.531,.957,.56,.057,A);
                if(Team==9)Rect(-.437,.438,.437,.564,A,.154);
                break;
            case 10:
                for(int32 J=0;J<5;++J){
                    const double Y=.582+.074*J;
                    Strip(-.56,Y,-.56,Y+.037,.56,Y+.149,.56,Y+.125,A);
                }
                break;
            case 11:case 12:case 16:case 23:
                Rect(-.54,.741,.54,.766,A);
                Rect(-.54,.782,.54,.791,A);
                if(Team==23)Rect(-.565,.849,.565,.969,0x132344);
                break;
            case 13:
                for(int32 J=0;J<8;++J){
                    const double X=-.51+.133*J;
                    Strip(X,.95,X+.046,.95,X+.161,.202,X+.121,.149,0x118eea);
                }
                break;
            case 14:
                Rect(-.259,.69,.259,.788,Snow);
                Word("TOTAL",0.,.709,.375,.047,0x163b72);break;
            case 17:
                Strip(-.54,.05,-.23,.254,-.157,.254,-.478,.05,0x2251a5);
                Strip(-.56,.688,-.56,.961,.56,.961,.56,.601,0x14367d);
                Rect(-.089,.145,.089,.268,Gold);
                Rect(-.226,.169,.226,.24,A,.171);break;
            case 18:case 19:
                for(int32 J=0;J<6;++J){
                    const double X=-.54+.187*J,Y=.498+.056*(J%3);
                    Strip(X,.949,X+.154,.949,X+.207,Y,X+.108,Y+.171,A);
                }
                break;
            case 20:
                for(double X:{-.091,.032}){Rect(X,.061,X+.058,.276,A);Rect(X,.579,X+.058,.96,A);}
                break;
            case 21:
                for(int32 J=0;J<5;++J){
                    constexpr uint32 Colours[]={0xff3a23,Gold,0x32c865,0x07a6df,0x064e98};
                    Rect(-.432+.173*J,.644,-.259+.173*J,.714,Colours[J]);
                }
                break;
        }
        const bool Large=Team==10 || Team==13;
        Word(S.Title,0.,Large?.216:.302,Large?.411:.797,Large?.201:.094,S.Ink,2.45);
        Word(S.Sponsor,0.,.456,.654,.066,S.Ink);
        if(!Front && (Team==6 || Team==11 || Team==12 || Team==16 || Team==23))
            Word(S.Bike,0.,.648,.35,.044,S.Ink);
    }
    bool Build(const FDrivRiders& Rig,int32 Team,EChamp C)
    {
        const auto& Clip=Rig.Clip;
        if(Clip.Verts!=6164 || Clip.Shirt!=5954 || Clip.Split!=30000 || Clip.Indices!=31092 ||
           Clip.Front!=1400 || Team<1 || Team>TeamCount)return false;
        const FStrip& S=Squad(Team);
        const uint32 Bib=S.Bib,Frame=S.Frame,Base=Field(S,C);
        const auto SleeveColour=[&](int32 Side){
            if(C==Norway || C==Denmark || C==Kazakhstan)return Base;
            if(C==Mexico)return Side?0xdb1032u:0x00834du;
            if(C==USA || C==France)return 0x123f8bu;
            if(C==Colombia)return Gold;
            return C!=Club?Snow:(Side?S.ArmR:S.ArmL);
        };
        for(int32 I=0;I<210;++I){
            const int32 Ring=I/15;
            uint32 Shade=Ring<2?Bib:Base;
            if(C==Club && Team==3 && Ring>2 && (Ring<5 || Ring>9))Shade=0x123d87;
            if(C==Club && Team==13 && Ring>10)Shade=0x004eab;
            if(C==France && Ring>8)Shade=0x0b43a2;
            if(C==Colombia && Ring>8)Shade=Gold;
            if((C==France || C==Colombia || C==Czechia) && Ring>=2 && Ring<6)Shade=0xe31e36;
            Jersey.Add(Colour(Shade,(Ring==3 || Ring==5)?.94:1.));
        }
        for(int32 K=0;K<6;++K)
        {
            const double Skin[]={.94,.81,1.,.77,.97,.89};
            const uint32 Visor[]={0x8ccff1,0xdb6e27,0x2356b7,0x169ea7,0xbd3b28,0x4d5fab};
            Body[K].Reserve(int32(Clip.Shirt));
            for(int32 I=0;I<int32(Clip.Shirt);++I)
            {
                const uint8* RGB=Clip.RGB+3*I;
                const uint32 Original=(uint32(RGB[0])<<16)|(uint32(RGB[1])<<8)|RGB[2];
                uint32 Shade=Original;
                double Light=1.;
                if((I>=1400 && I<1582) || (I>=1617 && I<1693) || (I>=1753 && I<1829)){
                    Shade=Frame;
                    if((I>=1665 && I<1693) || (I>=1801 && I<1829)){
                        const double Z=FDrivMotion::Coord(Clip.Samples+9*I+4)*.01;
                        Shade=Z>56.?S.Main:Z>43.?S.Accent:Frame;
                    }
                    else if(Team==1 && I>=1554 && I<1582)Shade=Snow;
                }
                if((I>=2863 && I<3013) || (I>=3083 && I<3139) || (I>=3215 && I<3235) ||
                   (I>=5012 && I<5048))Light=Skin[K];
                if(I>=3311 && I<3381){Shade=Visor[K];Light=.59+.41*RGB[1]/172.;}
                if(I>=3593 && I<4178){
                    const int32 Rib=(I-3593)/65;
                    Shade=(Rib==2 || Rib==6)?S.Accent:(Team==4?Gold:Team==3?Snow:Base);
                    Light=.56+.44*RGB[0]/255.;
                }
                if(I>=4398 && I<4446)Shade=S.Accent;
                if(I>=4886 && I<5012){Shade=Bib;Light=.75+RGB[0]*.009;}
                if(I>=5048){
                    const int32 Limb=(I-5048)%453;
                    if(Limb<50){Shade=Bib;Light=.73+RGB[0]*.012;}
                    else if(Limb<140)Light=Skin[K];
                    else if(Limb<220)Shade=(Limb>=150 && Limb<160)?S.Accent:Snow;
                    else if(Limb<301){
                        Shade=SleeveColour((I-5048)/453);
                        if(Limb>=283 && Limb<292)Shade=C==Club?S.Accent:Contrast(Shade);
                        if(C==Worlds && Limb>=274){
                            constexpr uint32 Bands[]={0x0070bd,0xe21627,0x17171d,0xfccb13,0x0a9a47};
                            Shade=Bands[FMath::Min((Limb-274)/5,4)];
                        }
                    }
                    else if(Limb<364)Light=Skin[K];
                }
                Body[K].Add(Colour(Shade,Light));
            }
        }
        // V runs from collar to hem. DRV2 ring spacing is deliberately
        // non-uniform at the waistband and at the pocket edge.
        constexpr double Back[]={.966,.810,.663,.649,.531,.331,.175,.124,.059};
        Surface=1;
        Panel(4,10,8,15,2*15,7.,5.26,Back);
        Pattern(Team,C,false);
        // The chest closes on the UV seam. Clip each half separately.
        for(int32 Half=0;Half<2;++Half){
            Panel(Half?11:0,Half?14:3,8,15,2*15,Half?14.:0.,5.26,Back);
            Pattern(Team,C,true);
        }
        Surface=0;
        for(int32 Side=0;Side<2;++Side){
            constexpr double Arm[]={0.,.185,.526,.810,1.};
            Panel(Side?5:1,Side?8:4,4,9,5268+Side*453+18,Side?6.63:2.37,-2.6,Arm);
            Word(S.Title,0.,.31,.826,.18,Contrast(SleeveColour(Side)));
            constexpr double Thigh[]={0.,.303,.72,1.};
            Panel(Side?6:1,Side?9:4,3,10,5048+Side*453,Side?7.52:2.48,-2.94,Thigh);
            Word(S.Title,0.,.408,.753,.206,Contrast(Bib));
            // Down-tube wordmarks. Each side follows the frame taper and
            // uses the true ring positions, including the paint breaks.
            Cloth.SetNumUninitialized(0);
            constexpr double Along[]={0.,.144,.247,.302,.312,.332,.343,.732,.762,.812,1.};
            for(int32 J=0;J<10;++J)for(int32 I=Side?4:1;I<(Side?6:3);++I){
                const int32 A=1400+7*J+I;
                const double Sense=Side?1.:-1.;
                const double X0=Sense*(Along[J]-.546),X1=Sense*(Along[J+1]-.546);
                const double Y0=.50+Sense*(I-(Side?5:2))*.64,Y1=Y0+Sense*.64;
                const Dot Q0{X0,Y0},Q1{X0,Y1},Q2{X1,Y0},Q3{X1,Y1};
                Cloth.Add({A,A+1,A+7,Q0,Q1,Q2});Cloth.Add({A+1,A+8,A+7,Q1,Q3,Q2});
            }
            Word(S.Bike,0.,.052,.583,.896,Contrast(Frame),2.99);
        }
        Cloth.SetNumUninitialized(0);
        DyeP.SetNumUninitialized(Pins.Num());
        DyeN.SetNumUninitialized(Pins.Num());
        return true;
    }
};

struct FCalpeKit
{
    // All six riders share the base art. Only the signed-up road title
    // holders get a second mesh pattern, threaded through the same rig.
    static constexpr int32 TeamCount=FCalpeArt::TeamCount;
    FCalpeArt Variants[3];
    int32 Slots[6]={};
    bool Build(const FDrivRiders& Rig,int32 Team)
    {
        if(Team<1 || Team>TeamCount)return false;
        const auto& S=FCalpeArt::Squad(Team);
        const FCalpeArt::EChamp Patterns[]={FCalpeArt::Club,S.Champion,S.Second};
        for(int32 V=0;V<3;++V){
            Variants[V]=FCalpeArt{};
            if(V!=0 && Patterns[V]==FCalpeArt::Club)continue;
            if(!Variants[V].Build(Rig,Team,Patterns[V]))return false;
        }
        // Place the two distinctive jerseys on opposite sides and rows.
        Slots[4]=S.Champion!=FCalpeArt::Club?1:0;
        Slots[1]=S.Second!=FCalpeArt::Club?2:0;
        return true;
    }
    FCalpeArt& ForRider(int32 K){return Variants[Slots[K]];}
};
