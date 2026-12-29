// Enebakk street furniture. Native distance along the two-metre race line,
// signed distances to the road centre. Work in metres until batch submission.
namespace EnebakkLocal
{
using Span=FDrivValley::FSpan;
static const Tint Steel=Col(0x7c8a8d),Dark=Col(0x27343b),White=Col(0xfaf9ef),
    Blue=Col(0x115096),Brick=Col(0xbc251c),Gold=Col(0xffce42),Wood=Col(0xb88047);
static void Text(Batch& B,V P,V N,const FString& S,double W,double H,Tint Ink,bool Bold=false){
    OsloStoreArt::Line(B,P,N,S.ToUpper(),W,H,Ink,Bold);
}
static void Plate(Batch& B,V P,V N,double W,double H,Tint Colour,Tint Edge){
    const V R=V::CrossProduct(N,Z);
    B.Box(P,N*.045,R*(W*.5),Z*(H*.5),Edge);
    B.Panel(P+N*.052,Z*(H*.5-.045),R*(W*.5-.045),Colour);
}
static void Chevron(Batch& B,V P,V N,double S,double D,Tint Ink){
    const V R=V::CrossProduct(N,Z)*D;
    B.Box(P,N*.009,R*(.3*S),Z*(.059*S),Ink);
    for(double K:{-1.,1.}){
        const V A=R*(.27*S),C=Z*(.22*K*S);
        B.Box(P+A*.67+C*.5,N*.014,(C-A)*.54,(A+C)*.14,Ink);
    }
}
// Small original route pictograms inspired by the local history of each
// municipality. Drawn in the plane of the sign, without official artwork.
static void DistrictMark(Batch& G,V M,V N,V Y,const FString& Name){
    const bool Mill=Name==TEXT("Lørenskog"),Fork=Name==TEXT("Rælingen");
    const bool Flowers=Name==TEXT("Enebakk"),Boats=Name==TEXT("Lillestrøm");
    const Tint Ground=Mill?Col(0xffd339):Fork?Col(0x087347):Flowers?Col(0x087643):
        Boats?Col(0x0069a4):Col(0x123c72);
    G.Panel(M+Z*.135,Z*.327,Y*.335,White);
    G.Tri(M-Y*.335-Z*.19,M+Y*.335-Z*.19,M-Z*.495,White);
    const V F=M+N*.008;
    G.Panel(F+Z*.148,Z*.266,Y*.298,Ground);
    G.Tri(F-Y*.298-Z*.117,F+Y*.298-Z*.117,F-Z*.407,Ground);

    const V O=F+N*.008;
    auto Bar=[&](V A,V B,double Width,Tint Paint){
        const V D=(B-A)*.5;
        G.Panel((A+B)*.5,D,V::CrossProduct(N,D).GetSafeNormal()*(Width*.5),Paint);
    };
    auto Ring=[&](V C,double Inner,double Outer,Tint Paint){
        auto At=[&](int I,double R){
            const double Angle=UE_TWO_PI*I/24.;
            return C+(Y*std::sin(Angle)+Z*std::cos(Angle))*R;
        };
        for(int I=0;I<24;++I)
            G.Quad(At(I,Inner),At(I,Outer),At(I+1,Outer),At(I+1,Inner),Paint);
    };
    if(Mill){
        // A paddle wheel above a ripple at Losby.
        const V C=O+Z*.102;
        const Tint Red=Col(0xc52320);
        Ring(C,.151,.204,Red);
        for(int I=0;I<8;++I){
            const double Angle=UE_TWO_PI*I/8.;
            const V D=Z*std::cos(Angle)+Y*std::sin(Angle);
            Bar(C,C+D*.246,.042,Red);
        }
        for(double K:{-1.,1.})Bar(O-Z*.216,O-Z*.167+Y*(K*.17),.039,Red);
    }else if(Fork){
        const V Hub=O-Z*.086;
        Bar(O-Z*.302,Hub,.072,Gold);
        for(int I=-1;I<=1;++I){
            const V D=Y*(I*.176);
            const V Tip=O+D+Z*(I==0?.291:.251);
            Bar(Hub,O+D,.062,Gold);
            Bar(O+D-Z*.011,Tip,.062,Gold);
            G.Tri(Tip-Y*.031,Tip+Z*.078,Tip+Y*.031,Gold);
        }
    }else if(Boats){
        // Three separate stepped hulls on the river.
        for(int I=0;I<3;++I){
            const V C=O+Z*(.258-I*.185)+Y*(.025-I*.025);
            const V A=Y*(.231-I*.018);
            G.Quad(C-A+Z*.058,C+A+Z*.032,C+A*.69-Z*.052,C-A*.68-Z*.052,White);
        }
    }else if(Flowers){
        for(double K:{-1.,1.})for(double J:{-1.,1.}){
            const V C=O+Y*(K*.132)+Z*(.086+J*.143);
            for(const V& Axis:{Y,-Y,Z,-Z}){
                const V Petal=C+Axis*.058;
                auto Rim=[&](int I){
                    const double A=UE_TWO_PI*I/8.;
                    return Petal+(Y*std::sin(A)+Z*std::cos(A))*.048;
                };
                for(int I=0;I<8;++I)G.Tri(Petal,Rim(I),Rim(I+1),White);
            }
            G.Panel(C+N*.006,Z*.022,Y*.022,Ground);
        }
    }else if(Name==TEXT("Nordre Follo")){
        Bar(O-Z*.302,O+Z*.34,.039,White);
        for(double K:{-1.,1.})for(int I=0;I<3;++I){
            const V A=O+Z*(.325-I*.157-.031*K);
            const V B=A+Y*(K*(.127+I*.018))-Z*.062;
            Bar(A,B,.032,White);
            const V D=Y*(K*.027)-Z*.054;
            G.Panel(B+D,D,V::CrossProduct(N,D)*.59,White);
        }
    }else if(Name==TEXT("Oslo")){
        // Hallvard's millstone and three arrows, framed by a gold ring.
        const V C=O+Z*.076;
        Ring(C,.233,.274,Gold);
        for(int I=-1;I<=1;++I){
            const V D=(Z+Y*(I*.71)).GetSafeNormal();
            const V A=C+D*.127,S=V::CrossProduct(N,D)*.041;
            Bar(C-D*.166,A,.032,White);
            G.Tri(A+S,A-S,A+D*.084,White);
        }
        Ring(C+N*.006,.029,.083,Brick);
    }
}
static void District(Batch& G,V P,V X,V Y,const FString& Name,bool Border,bool Park){
    const double W=Park?4.92:FMath::Clamp(.242*Name.Len()+(Border?1.43:.75),2.46,4.37);
    const double H=Border?1.44:Park?1.16:.90;
    const V N=-X,C=P+Z*(2.26+H*.5),F=C+N*.072;
    for(double S:{-1.,1.}){
        const V Q=P+Y*(S*(W*.5-.45));
        G.Pole(Q-Z*.94,Q+Z*(2.24+H),.056,.056,Steel,8);
        G.Pole(Q-Z*.35,Q+Z*.21,.124,.114,Col(0x999893),7);
    }
    Plate(G,C,N,W,H,Park?Col(0x794429):Blue,White);
    if(Border){
        DistrictMark(G,F-Y*(W*.5-.56),N,Y,Name);
        Text(G,F+Y*.432+Z*.206,N,Name,W-1.24,.563,White,true);
        Text(G,F+Y*.432-Z*.302,N,TEXT("KOMMUNE"),W-1.39,.275,White);
    }else if(Park){
        Text(G,F-Y*.40+Z*.206,N,TEXT("MARIKOLLEN"),3.59,.52,White,true);
        Text(G,F-Y*.40-Z*.238,N,TEXT("IDRETTSPARK"),3.52,.332,White);
        Chevron(G,F+Y*1.813,N,1.12,1.,White);
    }else Text(G,F,N,Name,W-.31,.61,White,true);
}

static void BusSymbol(Batch& B,V P,V N){
    const V R=V::CrossProduct(N,Z);
    Plate(B,P,N,.71,.78,Blue,White);
    const V C=P+N*.069+Z*.028;
    B.Box(C,N*.008,R*.238,Z*.15,White);
    for(int I=0;I<4;I++)
        B.Box(C+N*.015+Z*.046+R*(.113*I-.17),N*.008,R*.045,Z*.060,Dark);
    for(double S:{-1.,1.})
        B.Pole(C+R*(S*.148)-Z*.159+N*.012,C+R*(S*.148)-Z*.159+N*.044,.054,.054,White,10);
}
static void Stop(Batch& B,V P,V X,V Y,const FString& Name,bool Bare){
    const V N=-Y;
    const V Sign=P+X*2.91-Y*.88;
    B.Pole(Sign-Z*.86,Sign+Z*3.05,.046,.046,Steel,8);
    BusSymbol(B,Sign+Z*2.77-X*.066,-X);
    BusSymbol(B,Sign+Z*2.77+X*.066,X);
    const V Flag=Sign+Z*2.139-X*.064;
    Plate(B,Flag,-X,1.36,.431,White,Dark);
    Text(B,Flag-X*.069,-X,Name,1.20,.27,Dark,true);
    B.Box(Sign+Z*1.438,X*.077,Y*.192,Z*.344,Brick);
    B.Panel(Sign+Z*1.438-X*.079,Z*.282,Y*.163,White);
    for(int I=0;I<8;I++)B.Panel(Sign+Z*(1.61-.055*I)-X*.085,Z*.008,Y*.135,Steel);
    if(Bare)return;
    // Kerb, tactile strip, steel portal frames and glazed wind screens.
    B.Box(P-Z*.817,X*2.72,Y*1.218,Z*.864,Col(0x8a8c86));
    const V O=P+Z*.051;
    for(int I=-7;I<=7;I++)
        B.Box(O+X*(I*.321)-Y*1.015,X*.158,Y*.132,Z*.012,Col(0xe8ce87));
    const Tint Frame=Col(0x30494b),Glass=Col(0x476974);
    for(double S:{-1.,1.}){
        for(double D:{-.84,.84}){
            const V A=O+X*(S*2.29)+Y*D;
            B.Box(A+Z*1.24,X*.054,Y*.055,Z*1.24,Frame);
        }
        B.Box(O+X*(S*2.28)+Z*1.189,X*.021,Y*.82,Z*.986,Glass);
        for(double H:{.84,1.36})B.Box(O+X*(S*2.28)+Z*H,X*.032,Y*.82,Z*.018,White);
    }
    for(int I=-1;I<=1;I++){
        const V C=O+X*(1.51*I)+Y*.833;
        B.Box(C+Z*1.19,X*.74,Y*.029,Z*.995,Glass);
        B.Box(C+X*.74+Z*1.19,X*.032,Y*.059,Z*1.15,Frame);
        B.Box(C+Z*1.43,X*.75,Y*.042,Z*.017,White);
    }
    B.Box(O+Z*2.435,X*2.48,Y*1.054,Z*.121,Frame);
    B.Box(O+Z*2.575,X*2.52,Y*1.095,Z*.035,Steel);
    B.Box(O+Z*2.298-Y*.942,X*2.49,Y*.119,Z*.146,Brick);
    const V Header=O+Z*2.302-Y*1.069;
    Text(B,Header,N,Name,4.38,.267,White,true);
    const V Map=O+X*1.46+Z*1.24+Y*.763;
    Plate(B,Map,N,1.14,1.42,White,Frame);
    for(int I=0;I<12;I++){
        B.Box(Map+N*.064+Z*(.48-I*.082),X*(I%3?.34:.46),Y*.006,Z*.014,I%4?Blue:Brick);
    }
    for(int I=0;I<4;I++)B.Box(O-X*.58+Y*(.081+I*.104)+Z*.48,X*1.32,Y*.045,Z*.036,Wood);
    for(double S:{-1.,1.})B.Box(O+X*(S*1.04-.58)+Z*.24+Y*.25,X*.048,Y*.203,Z*.224,Frame);
    for(int I=0;I<3;I++)B.Box(O-X*.58+Y*.471+Z*(.72+I*.117),X*1.32,Y*.037,Z*.051,Wood);
}

static void Market(Batch& G,V P,V X,V Y,const FString& Name,double S){
    FString Brand,Site;
    if(Name.StartsWith(TEXT("REMA 1000"))){Brand=TEXT("REMA 1000");Site=Name.Mid(10);}
    else if(!Name.Split(TEXT(" "),&Brand,&Site)){Brand=Name;}
    Tint Main=Brand==TEXT("Extra")?Col(0xcb1920):Brand==TEXT("MENY")?Col(0xa80822):Col(0x007343);
    const Tint Accent=Brand==TEXT("Extra")?Col(0xfde129):White;
    const V C=P+Z*3.26;
    const double W=2.66;
    G.Box(P-Z*.47,X*.329,Y*.91,Z*.78,Col(0x85827e));
    G.Box(P+Z*.317,X*.338,Y*.95,Z*.046,Col(0x989799));
    for(double D:{-.72,.72})G.Box(P+Z*1.824+Y*D,X*.112,Y*.104,Z*2.209,Dark);
    G.Box(C,X*.136,Y*(W*.5),Z*1.13,Dark);
    for(double D:{-1.,1.}){
        const V N=X*D,F=C+N*.152+Z*.302;
        if(Brand.StartsWith(TEXT("REMA")) || Brand==TEXT("KIWI")){
            OsloStoreArt::Shop(Brand).Sign(G,F,N,W-.053,1.56);
        }else{
            Plate(G,F,N,W-.05,1.502,Main,White);
            Text(G,F+N*.076,N,Brand,W-.21,.815,Accent,true);
        }
        Text(G,C+N*.169-Z*.507,N,Site,W-.23,.313,White,true);
        Chevron(G,C+N*.182-Z*.87,N,.66,-D*S,Gold);
    }
}

static void Grill(Batch& B,V P,V X,V Y,const FString& Name,bool Pizza){
    // Single-storey street-facing kiosk with a counter, a lit menu,
    // striped canopy and picnic seating. X points toward the road.
    const V N=X,R=-Y;
    const double W=Pizza?6.38:5.16;
    const Tint Main=Pizza?Col(0x922a21):Col(0x164244),Top=Pizza?Brick:Col(0xee892e);
    B.Box(P-X*3.3-Z*1.84,X*4.53,Y*(W+1.93),Z*1.89,Col(0x8c8476));
    B.Box(P-X*3.48+Z*1.79,X*3.48,Y*W,Z*1.74,Col(Pizza?0xefd8a5:0x384343));
    for(int J=-4;J<=4;J++){
        const V Q=P+R*(W*.21*J);
        B.Box(Q+N*.032+Z*1.645,X*.059,Y*(W*.099),Z*.839,Col(0x254351));
        B.Box(Q+N*.099+Z*2.163,X*.016,Y*(W*.098),Z*.092,Col(0x70939b));
        B.Box(Q+N*.044+Z*.494,X*.058,Y*(W*.096),Z*.353,Main);
        B.Box(Q+N*.114+Z*1.751+R*(W*.101),X*.041,Y*.044,Z*1.024,White);
    }
    B.Box(P+N*.166+Z*.97,X*.20,Y*(W-.19),Z*.056,Wood);
    B.Box(P-X*3.241+Z*3.67,X*3.905,Y*(W+.32),Z*.169,Dark);
    B.Box(P+X*.175+Z*3.151,X*.19,Y*(W+.05),Z*.486,Main);
    Text(B,P+N*.38+Z*3.178,N,Name,2.*W-.4,.852,White,true);
    const V Menu=P+N*.187+R*(W*.65)+Z*1.826;
    Plate(B,Menu,N,2.4,1.20,Dark,White);
    Text(B,Menu+N*.072+Z*.31,N,TEXT("PIZZA"),2.,.34,Gold,true);
    Text(B,Menu+N*.072-Z*.188,N,TEXT("KEBAB"),1.94,.32,White);
    for(int J=0;J<16;J++){
        const V Q=P+Y*((J-7.5)*(W*.12));
        const Tint T=J%2?White:Top;
        B.Box(Q+X*.68+Z*2.613,X*.66-Z*.147,Y*(W*.06),Z*.042,T);
        B.Box(Q+X*1.303+Z*2.387,X*.053,Y*(W*.06),Z*.114,T);
    }
    // Double-sided blade, legible before the rider draws level.
    for(double D:{-1.,1.}){
        const V Q=P+Y*(D*(W+.10))+Z*3.04;
        Plate(B,Q,Y*D,3.96,1.4,Main,Top);
        Text(B,Q+Y*(D*.075)+Z*.284,Y*D,Pizza?TEXT("FJERDINGBY"):TEXT("DR. FOOD"),3.58,.525,White,true);
        Text(B,Q+Y*(D*.075)-Z*.30,Y*D,Pizza?TEXT("PIZZA & GRILL"):TEXT("GATEKJØKKEN"),3.59,.376,Gold,true);
        const V Table=P+Y*(D*(W+1.02))-X*1.65;
        B.Box(Table+Z*.839,X*.984,Y*.43,Z*.058,Wood);
        for(double S:{-1.,1.}){
            B.Box(Table+X*(S*.646)+Z*.44,X*.071,Y*.358,Z*.389,Dark);
            B.Box(Table+Y*(S*.716)+Z*.478,X*.924,Y*.142,Z*.038,Wood);
        }
    }
}

static void Plaza(Batch& B,V P,V X,V Y,const FString& Name){
    // A matched storefront behind the perpendicular sign.
    const bool Mall=Name.Contains(TEXT("Triaden"));
    const double W=Mall?17.:10.8;
    const double H=Mall?10.4:5.74;
    const Tint Colour=Name.Contains(TEXT("MENY"))?Col(0xb21c29):Col(0xd41b14);
    B.Box(P-X*7.+Z*(H*.5-4.),X*7.,Y*W,Z*(H*.5+4.),Col(0xb8a88f));
    B.Box(P-X*6.9+Z*H,X*7.35,Y*(W+.22),Z*.15,Dark);
    B.Box(P+X*.10+Z*4.,X*.135,Y*(W+.019),Z*.89,Colour);
    const V C=P+X*.258+Z*4.04;
    Text(B,C,X,Name,1.8*W,1.31,White,true);
    for(int I=-6;I<=6;I++){
        const V Q=P+Y*(I*W*.148);
        for(int K=0;K<(Mall?2:1);K++){
            B.Box(Q+X*.033+Z*(1.75+K*5.37),X*.09,Y*(W*.070),Z*1.23,Col(0x2c4958));
            B.Box(Q+X*.129+Z*(2.54+K*5.37),X*.014,Y*(W*.070),Z*.161,Col(0x718e98));
        }
    }
    if(Mall)Text(B,P+X*.08+Z*9.28,X,TEXT("TRIADEN"),10.,1.42,Dark,true);
}

static void Build(USceneComponent* Root,UMaterialInterface* Mat,const TArray<V>& Path,
                  const TArray<Span>& Road,TArray<Prop>& Props){
    FString Folder=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData");
    if(!FPaths::FileExists(Folder/TEXT("enebakk-roadside.csv")))Folder=FPaths::ProjectContentDir()/TEXT("DrivData");
    TArray<FString> Lines,Parts;
    TSet<int32> Bare;
    FFileHelper::LoadFileToStringArray(Lines,*(Folder/TEXT("enebakk-stops.csv")));
    for(const FString& S:Lines)Bare.Add(FCString::Atoi(*S));
    if(!FFileHelper::LoadFileToStringArray(Lines,*(Folder/TEXT("enebakk-roadside.csv"))) || Lines.Num()>1500)return;
    struct Clearance{V P;double R;bool Buildings;};
    TMap<FIntPoint,TArray<Clearance>> Plots;
    auto Cell=[](V P){return FIntPoint(FMath::FloorToInt(P.X/65.),FMath::FloorToInt(P.Y/65.));};
    auto KeepOpen=[&](V P,double R,bool Buildings=false){
        const auto C=Cell(P);
        for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J)
            Plots.FindOrAdd(C+FIntPoint(I,J)).Add({P,R,Buildings});
    };
    for(const FString& Line:Lines){
        if(Line.ParseIntoArray(Parts,TEXT(","),false)!=5 || Parts[4].Len()>48)continue;
        const int S=FCString::Atoi(*Parts[1]),I=S/2;
        if(I<1 || I>=Road.Num()-1 || I>=Path.Num()-1)continue;
        const double D=FCString::Atod(*Parts[2]),K=D>0.?1.:-1.;
        if(!FMath::IsFinite(D) || std::abs(D)>60.)continue;
        const FString& Kind=Parts[0];
        const FString& Label=Parts[4];
        const FOsloFrame Frame(Path,I);
        const V Y=Frame.Y,X=V::CrossProduct(Y,Z);
        const Span& A=Road[I];
        const double Tilt=(D>0.?A.Right:A.Left)*FMath::Clamp((std::abs(D)-A.Width-.47)/10.,0.,1.);
        const V P=Frame.Pt(D,FMath::Max(.015,Tilt-.075));
        Batch G;
        if(Kind==TEXT("bus")){
            Stop(G,P,X*K,Y*K,Label,Bare.Contains(S));
            KeepOpen(P,4.6);
        }else if(Kind==TEXT("place") || Kind==TEXT("municipality") || Kind==TEXT("sport")){
            District(G,P,X,Y,Label,Kind==TEXT("municipality"),Kind==TEXT("sport"));
            KeepOpen(P,3.8);
        }else if(Kind==TEXT("shop")){
            Market(G,P,X,Y,Label,K);
            KeepOpen(P,3.7);
        }else if(Kind==TEXT("food")){
            const bool Pizza=S<25400;
            const V Shop=Frame.Pt(Pizza?-28.2:8.76,Pizza?-.91:.06);
            Grill(G,Shop,-Y*K,X*K,Label,Pizza);
            KeepOpen(Shop+Y*K*3.3,9.5,true);
            KeepOpen(P,5.);
            // Shallow forecourt to the shop door, outside the cycle line.
            const V A0=Frame.Pt(5.56*K,.106),B0=Shop-Y*(K*.45)+Z*.082;
            const V Ed=X*(Pizza?3.57:3.91);
            if(Pizza){
                G.Quad(A0-Ed,A0+Ed,B0+Ed,B0-Ed,Col(0x726f68));
                G.Quad(A0-Ed,B0-Ed,B0+Ed,A0+Ed,Col(0x726f68));
                for(int J=0;J<4;J++){
                    const V Q=Shop+Y*(5.2+J*3.1)+X*4.26+Z*.134;
                    G.Box(Q,X*1.98,Y*.044,Z*.017,White);
                }
                const V C=P+Z*2.783;
                G.Pole(P-Z*.61,C+Z*.41,.089,.085,Dark);
                Plate(G,C,-X,3.47,1.40,Brick,White);
                Text(G,C-X*.082+Z*.26,-X,TEXT("FJERDINGBY"),3.22,.448,White,true);
                Text(G,C-X*.082-Z*.254,-X,TEXT("PIZZA & GRILL"),3.12,.367,Gold,true);
                for(int J=1;J<=4;J++)KeepOpen(P-Y*(J*4.),5.4);
            }else{
                G.Box((A0+B0)*.5-Z*.384,Ed,(B0-A0)*.5,Z*.389,Col(0x8c877b));
            }
        }else continue;
        G.Submit(Root,Mat,525.);
    }
    // Remove duplicate service bays and foliage inside named locations.
    for(int S:{7110,15470,15560,18110,22302}){
        const FOsloFrame F(Path,S/2);
        const V Y=F.Y,X=V::CrossProduct(Y,Z);
        Batch G;
        if(S>=18000){
            const V Q=F.Pt(S==18110?-59.3:-74.,S==18110?3.:1.);
            Prop A={20,Q,F.Heading(),22.,10.,7.,TEXT("")};
            Church(G,A);
            KeepOpen(Q,18.,true);
        }else{
            const double K=S==7110?1.:-1.;
            const double D=S==7110?44.9:S==15470?-68.36:-50.35;
            const V Q=F.Pt(D,S==7110?-.4:-1.);
            Plaza(G,Q-Y*(7.*K),-Y*K,X*K,S==7110?TEXT("Extra Haugerud"):S==15470?TEXT("Extra Triaden"):TEXT("MENY Triaden"));
            KeepOpen(Q,16.,true);
        }
        G.Submit(Root,Mat,730.);
    }
    Props.RemoveAll([&](const Prop& A){
        if(A.Kind==17 || A.Kind==24)return true;
        const bool Tree=A.Kind>=1 && A.Kind<=3;
        const bool Building=A.Kind>=4 && A.Kind<=7;
        if(!Tree && !Building && A.Kind!=15)return false;
        if(EnebakkRailClear(A.P,Tree?1.5:Building?4.:0.))return true;
        if((Tree || Building) && EnebakkParkClear(A.P,Tree))return true;
        if(const auto* At=Plots.Find(Cell(A.P)))
            for(const auto& Plot:*At){
                if(Building && !Plot.Buildings)continue;
                const double Margin=Building?.36*FMath::Max(A.A,A.B):A.Kind==15?-.8:1.3;
                if(V::DistSquared2D(A.P,Plot.P)<FMath::Square(Plot.R+Margin))return true;
            }
        return false;
    });
}
}
