// Included inside ValleyArt. Kind 31 uses metres and the full, clear site
// rectangle, with X pointing from the centre of the plot towards the road.
namespace OsloStoreArt
{
static const Tint Ivory=Col(0xfbf9ed),Coal=Col(0x253039),Zinc=Col(0x879397);

// Local signwriting. Geometry follows the face normal on all three street
// approaches. Stroke joins cost considerably less than individual pixels.
static const char* PathFor(TCHAR C)
{
    switch(C){
    case 'A': case 0xc5: case 0xc4:return "003960/1454";
    case 'B':return "00094968655404/5463614000";
    case 'C':return "681909010160";
    case 'D':return "00094967624000";
    case 'E': case 0xc9:return "69090060/0454";
    case 'F':return "000969/0454";
    case 'G':return "681907021050616434";
    case 'H':return "0009/6069/0464";
    case 'I':return "3039";
    case 'J':return "196961501001";
    case 'K':return "0900/0369/2460";
    case 'L':return "090060";
    case 'M':return "0009346960";
    case 'N':return "00096069";
    case 'O': case 0xd8: case 0xd6:return "0219596762501002";
    case 'P':return "00095968655404";
    case 'Q':return "0219596762501002/3360";
    case 'R':return "00095968655404/3460";
    case 'S':return "681908065463615001";
    case 'T':return "0969/3930";
    case 'U': case 0xdc:return "090210506269";
    case 'V':return "093069";
    case 'W':return "0910355069";
    case 'X':return "0960/0069";
    case 'Y':return "093469/3430";
    case 'Z':return "09690060";
    case 0xc6:return "003930/1444/3969/3464/3060";
    case '0':return "0119596861501001";
    case '1':return "173930/1050";
    case '2':return "07195968660060";
    case '3':return "095968655434/5463615000";
    case '4':return "5950/390363";
    case '5':return "6909055564615000";
    case '6':return "5919070110506164551504";
    case '7':return "096920";
    case '8':return "145468591908061404011050616454";
    case '9':return "016267591908051564";
    case '-': case 0x2013:return "1464";
    case '&':return "6060191829541401106064";
    case '/':return "0069";
    case '+':return "0464/3731";
    case '.':return "2030";
    case ':':return "2122/2627";
    case '\'': case 0x2019:return "3927";
    case '(':return "49171240";
    case ')':return "19575210";
    default:return "";
    }
}

static void Line(Batch& G,V O,V N,const FString& Caption,double Width,double Height,Tint Ink,bool Bold=false)
{
    const V R=V::CrossProduct(N,Z);
    auto Advance=[](TCHAR C){return C=='I'||C=='.'||C==' '||C=='\''?4.9:9.7;};
    double Length=0.;
    for(TCHAR C:Caption)Length+=Advance(C);
    if(Length<=0.)return;
    const double Unit=FMath::Min(Width/Length,Height/11.8);
    double Pos=-Length*.5;
    for(TCHAR C:Caption){
        // ToUpper() can leave lower-case Latin-1 letters untouched on
        // Windows. Use the same glyphs for ø, å and æ in every locale.
        if(C>=0xe0 && C<=0xfe && C!=0xf7)C=TCHAR(C-0x20);
        const double W=Advance(C);
        auto Pt=[&](double U,double H){return O+(R*(Pos+W*.5+U-3.)+Z*(H-4.5))*Unit;};
        auto Join=[&](V A,V D){
            const V Along=(D-A).GetSafeNormal();
            const double H=(Bold?1.10:.84)*Unit;
            if(!Along.IsNearlyZero())G.Panel((A+D)*.5,(D-A)*.5+Along*(H*.74),V::CrossProduct(N,Along)*H,Ink);
        };
        const char* Strokes=PathFor(C);
        for(int J=0;Strokes[J];){
            if(Strokes[J]=='/'){++J;continue;}
            if(Strokes[J+2] && Strokes[J+2]!='/')
                Join(Pt(Strokes[J]-'0',Strokes[J+1]-'0'),Pt(Strokes[J+2]-'0',Strokes[J+3]-'0'));
            J+=2;
        }
        if(C==0xd8)Join(Pt(-.3,-.3),Pt(6.3,9.3));
        if(C==0xc5)for(int K=0;K<8;++K){
            auto Ring=[&](int I){return Pt(3.+1.34*std::cos(I*UE_TWO_PI/8.),12.+1.34*std::sin(I*UE_TWO_PI/8.));};
            Join(Ring(K),Ring(K+1));
        }
        if(C==0xc4 || C==0xd6 || C==0xdc)for(int J:{1,5})Join(Pt(J,11.6),Pt(J,12.));
        if(C==0xc9)Join(Pt(2.,11.3),Pt(4.,12.7));
        Pos+=W;
    }
}

struct Shop
{
    FString Name;
    bool School=false,Civic=false,Store=false,Kiwi=false,Rema=false,Fuel=false;
    Tint Main=Col(0x15685f),Trim=Col(0xf2b64d),Wall=Col(0x997460),Print=Ivory;
    explicit Shop(const FString& Label)
    {
        Name=Label.TrimStartAndEnd().ToUpper();
        School=Name.StartsWith(TEXT("SK:"));
        Civic=Name.StartsWith(TEXT("SV:"));
        Store=Name.StartsWith(TEXT("ST:"));
        if(School || Civic || Store)Name=Name.Mid(3).TrimStartAndEnd();
        Kiwi=Name.StartsWith(TEXT("KIWI"));
        Rema=Name.StartsWith(TEXT("REMA"));
        Fuel=!(Kiwi || Rema || Store || Civic || School);
        if(Kiwi){Name=TEXT("KIWI");Main=Col(0x087834);Trim=Col(0xbde537);Wall=Col(0x485048);}
        else if(Rema){Name=TEXT("REMA 1000");Main=Col(0x063b92);Trim=Col(0xe92934);Wall=Col(0xd8d6c9);}
        else if(Store && Name.StartsWith(TEXT("EXTRA"))){Main=Col(0xcb1920);Trim=Print=Col(0xffde27);Wall=Col(0x514b48);}
        else if(Store && Name.StartsWith(TEXT("SPAR"))){Main=Col(0xce2337);Trim=Col(0x008545);Wall=Col(0xd8d6cb);}
        else if(Store && Name.StartsWith(TEXT("JOKER"))){Main=Col(0x058052);Trim=Col(0xa7cf38);Wall=Col(0xbf9f76);}
        else if(Store && Name.StartsWith(TEXT("MENY"))){Main=Col(0xa80822);Trim=Ivory;Wall=Col(0x515253);}
        else if(Store && Name.StartsWith(TEXT("EUROPRIS"))){Main=Col(0x17458c);Trim=Col(0xf1cc24);Wall=Col(0xcfcfc6);}
        else if(Store && Name.StartsWith(TEXT("FELLESKJ"))){Main=Col(0x147840);Trim=Col(0xf5d644);Wall=Col(0x7a8986);}
        else if(School){Main=Col(0x273e4e);Trim=Col(0xe7ad46);Wall=Col(0xb37253);}
        else if(Civic){Main=Col(0x1a526f);Trim=Col(0x76c3ba);Wall=Col(0xd9c9ad);}
        else if(Fuel){
            Main=Col(0xb6192a);Trim=Col(0xffb32d);Wall=Col(0x53565c);
            if(Name.Contains(TEXT("CIRCLE")))Name=TEXT("CIRCLE K");
            else if(Name.Contains(TEXT("SHELL"))){Name=TEXT("SHELL");Main=Col(0xffd324);Trim=Print=Col(0xb8151c);}
            else if(Name.Contains(TEXT("ESSO"))){Name=TEXT("ESSO");Main=Col(0x18448b);Trim=Col(0xe72a36);}
            else if(Name.StartsWith(TEXT("YX"))){Name=TEXT("YX");Main=Col(0x99232b);Trim=Col(0xea8629);}
            else if(Name.Contains(TEXT("UNO"))){Name=TEXT("UNO-X");Main=Col(0xffcc1f);Trim=Print=Col(0xc52325);}
            else if(Name==TEXT("ST1")){Main=Col(0xdd251c);Trim=Col(0xffc027);}
            else if(Name.IsEmpty() || Name==TEXT("-"))Name=TEXT("BENSIN");
        }
        if(Name.IsEmpty())Name=School?TEXT("SKOLE"):TEXT("OSLO");
    }

    void Sign(Batch& G,V O,V N,double W,double H)const
    {
        const V R=V::CrossProduct(N,Z);
        G.Panel(O,Z*(H*.5),R*(W*.5),Main);
        const V Face=O+N*.025;
        if(Fuel && Name==TEXT("ESSO")){
            const double Radius=FMath::Min(W*.45,H*.72);
            auto Rim=[&](double Angle){return R*(Radius*std::cos(Angle))+Z*(H*.473*std::sin(Angle));};
            for(int K=0;K<16;++K)
                G.Tri(Face,Face+Rim((K+1)*UE_TWO_PI/16.),Face+Rim(K*UE_TWO_PI/16.),Ivory);
            Line(G,Face+N*.014,N,Name,Radius*1.57,H*.615,Trim,true);
            return;
        }
        if(Rema){
            const double D=FMath::Min(W*.45,H*1.44);
            G.Panel(Face,Z*(H*.39),R*D,Ivory);
            const bool Narrow=W<3.4*H;
            if(Narrow){
                Line(G,Face+N*.015+Z*(H*.19),N,TEXT("REMA"),D*1.88,H*.36,Main,true);
                Line(G,Face+N*.015-Z*(H*.19),N,TEXT("1000"),D*1.84,H*.34,Trim,true);
            }else{
                Line(G,Face+N*.015-R*(D*.47),N,TEXT("REMA"),D*.96,H*.65,Main,true);
                Line(G,Face+N*.015+R*(D*.5),N,TEXT("1000"),D*.96,H*.65,Trim,true);
            }
            return;
        }
        int Cut=-1;
        if(Name.Len()>10 || (Name.Len()>5 && W<2.6*H)){
            for(int I=1;I<Name.Len()-1;++I)if(Name[I]==' ' && (Cut<0 || FMath::Abs(I*2-Name.Len())<FMath::Abs(Cut*2-Name.Len())))Cut=I;
        }
        if(Cut<0)Line(G,Face,N,Name,W*.91,H*.77,Print,Kiwi||Fuel);
        else{
            Line(G,Face+Z*(H*.211),N,Name.Left(Cut),W*.91,H*.355,Print,Fuel);
            Line(G,Face-Z*(H*.211),N,Name.Mid(Cut+1),W*.91,H*.355,Print,Fuel);
        }
    }
};

#ifndef DRIV_STORE_SIGNS_ONLY
// The pumps share a shallow plinth. The hose hangs away from the cabinet
// and returns to the nozzle. The numbers identify the grade, never prices.
static void Forecourt(Batch& G,const Shop& S,V P,V X,V Y,double W,double D)
{
    const double H=4.65;
    const V T=P+Z*H;
    G.Box(T,X*(D*.5),Y*(W*.5),Z*.39,S.Main);
    G.Box(T-Z*.35,X*(D*.503),Y*(W*.503),Z*.094,S.Trim);
    G.Box(T-Z*.46,X*(D*.488),Y*(W*.492),Z*.07,Ivory);
    G.Box(T+Z*.412,X*(D*.496),Y*(W*.496),Z*.043,Zinc);
    for(int K:{-1,1}){
        S.Sign(G,T+X*(D*.5+.018)+Y*(K*W*.268),X,W*.43,.67);
        S.Sign(G,T+Y*((W*.5+.018)*K),Y*K,D*.88,.67);
    }
    // Narrow border lights and end guards under the canopy.
    if(S.Name==TEXT("CIRCLE K") || S.Name==TEXT("ST1"))
        G.Box(T-Z*.284,X*(D*.5+.048),Y*(W*.5+.05),Z*.034,Ivory);
    const int Rows=W>16.?3:2;
    for(int I=0;I<Rows;++I){
        const V A=P+Y*(W*((I+.5)/Rows-.5));
        G.Box(A+Z*.10,X*(D*.396),Y*.57,Z*.117,Col(0xb7b3a7));
        G.Box(A-X*.42+Z*2.16,X*.18,Y*.22,Z*2.16,Zinc);
        G.Box(A+X*.13+Z*.79,X*.308,Y*.374,Z*.62,S.Main);
        G.Box(A+X*.13+Z*1.54,X*.34,Y*.403,Z*.36,Ivory);
        G.Panel(A+X*.48+Z*1.55,Y*.337,Z*.252,Coal);
        Line(G,A+X*.50+Z*1.56,X,I==0?TEXT("95"):TEXT("D"),.57,.34,Ivory,true);
        for(double K:{-1.,1.}){
            G.Panel(A+Y*K+Z*(H-.543),Y*.165,X*(D*.26),Col(0xfffada));
            const V U=A+Y*(K*.382)+Z*1.73;
            const V L=U+Y*(K*.25)-Z*1.27;
            G.Pole(U,L,.022,.022,Coal,5);
            G.Pole(L,U+X*.336-Z*.45,.022,.022,Coal,5);
            G.Pole(U+X*.311-Z*.36,U+X*.38-Z*.676,.057,.042,K>0.?Col(0x287458):Coal);
            const V Guard=A+X*(D*.332)+Y*(K*.414);
            G.Pole(Guard,Guard+Z*.88,.061,.061,S.Trim);
            G.Pole(Guard+Z*.67,Guard+Z*.78,.064,.064,Ivory);
        }
    }
}

// Span the measured plot without increasing its recorded height. The
// curved metal roof at Mjærhallen and pitched roofs on older buildings
// have closed gables. Roof panels share straight seams along the ridge.
static void HallRoof(Batch& G,V Mid,V X,V Y,double HalfWidth,double Depth,double Rise,bool Barrel,Tint End)
{
    const V Span=(Barrel?X:Y)*((Barrel?Depth*.5:HalfWidth)+.17);
    const V Cross=Barrel?Y:-X;
    const double Radius=Barrel?HalfWidth:Depth*.5;
    const int Segments=Barrel?16:2;
    auto Arc=[&](int I){
        const double Angle=UE_PI*I/Segments;
        return Mid-Cross*(Radius*std::cos(Angle))+Z*(Rise*std::sin(Angle));
    };
    for(int I=0;I<Segments;++I){
        const V L=Arc(I),R=Arc(I+1);
        G.Quad(L-Span,L+Span,R+Span,R-Span,Col(Barrel?0x6b717c:0x494540,I%2?.96:1.));
        if(Barrel || I)G.Panel(L+Z*.027,Span,Cross*.041,Col(0x9b9c9b));
        for(double K:{-1.,1.}){
            const V Offset=Span*K;
            if(K<0.)G.Tri(Mid+Offset,L+Offset,R+Offset,End);
            else G.Tri(Mid+Offset,R+Offset,L+Offset,End);
            const V Edge=(R-L)*.5;
            G.Panel((L+R)*.5+Offset+Span.GetSafeNormal()*(.012*K),Edge,
                    V::CrossProduct(Span*K,Edge).GetSafeNormal()*.089,Zinc);
        }
    }
}

static void Site(Batch& G,const Prop& A)
{
    Shop S(A.Label);
    const V X=Dir(A.Yaw),Y=V::CrossProduct(Z,X),P=A.P;
    const double W=A.A,D=A.B,Total=FMath::Clamp(A.C,3.85,23.);
    if(W<4. || D<4.)return;
    const bool Campus=S.School || S.Civic;
    const bool Marikollen=S.School && S.Name.StartsWith(TEXT("MARIKOLLEN"));
    const bool Ytre=S.School && S.Name.StartsWith(TEXT("YTRE ENEBAKK"));
    const bool Ravinen=S.Civic && (S.Name.Contains(TEXT("RAVINEN")) || S.Name.Contains(TEXT("LINGEN BIBLIOTEK")));
    const bool Deichman=S.Civic && S.Name.StartsWith(TEXT("DEICHMAN"));
    const bool Sports=S.Civic && (S.Name.Contains(TEXT("HALLEN")) || S.Name.Contains(TEXT("BRUKSHALL")) || S.Name.Contains(TEXT("TENNISHALL")));
    const bool Barrel=Sports && S.Name.StartsWith(TEXT("MJ")) && S.Name.Contains(TEXT("RHALL"));
    const bool Country=S.Name.Contains(TEXT("RKEDALEN")) || S.Name.Contains(TEXT("MARIDALEN")) ||
                       S.Name.Contains(TEXT("BEDEHUS")) || S.Name.Contains(TEXT("HESTESENTER"));
    const bool Pitched=Country || (S.School && (S.Name.StartsWith(TEXT("LJAN ")) || S.Name.StartsWith(TEXT("BEKKELAGET"))));
    const bool Bakery=S.Store && (S.Name.Contains(TEXT("BAKER")) || S.Name.Contains(TEXT("GRILL")) ||
                      S.Name.Contains(TEXT("PIZZA")) || S.Name.Contains(TEXT("KAFFE")) || S.Name.Contains(TEXT("BURGER")));
    const bool Grocery=S.Kiwi || S.Rema || (S.Store && (S.Name.StartsWith(TEXT("EXTRA")) ||
                       S.Name.StartsWith(TEXT("SPAR")) || S.Name.StartsWith(TEXT("JOKER")) || S.Name.StartsWith(TEXT("MENY"))));
    const bool SelfService=S.Fuel && D>=8. && (S.Name==TEXT("UNO-X") || S.Name==TEXT("AUTOMAT1"));
    const double Rise=Barrel?Total*.55:Pitched?FMath::Min(Total-3.40,FMath::Clamp(Total*.254,1.38,3.4)):0.;
    const double H=Total-Rise;
    if(Marikollen){S.Wall=Col(0xd1ccc2);S.Main=Coal;S.Trim=Col(0xf1b42c);}
    else if(Ravinen || Ytre){S.Wall=Col(Ravinen?0xe0bf92:0xae9476);S.Main=Col(0x4d3f35);S.Trim=Col(0xb6462b);}
    else if(Deichman){S.Wall=Col(0x457082);S.Main=Col(0x304b57);S.Trim=Ivory;}
    else if(Sports){S.Wall=Col(0x74787e);S.Main=Col(0x994134);S.Trim=Col(0xc25239);}
    else if(Bakery){S.Wall=Col(0xdfc2a1);S.Main=Col(0x742a27);S.Trim=Col(0xe4cba6);}
    else if(Country){S.Wall=Col(0xbe8660);S.Main=Col(0x532f26);S.Trim=Ivory;}
    else if(S.Civic && S.Name.Contains(TEXT("APOTEK"))){S.Main=Col(0x176544);S.Trim=Col(0xb4df73);}
    const bool Pumps=S.Fuel && D>=8.;
    const double Yard=SelfService?D:Pumps?D*.635:FMath::Min(9.,D*(Campus?.26:.327));
    const double Front=D*.5-Yard,Depth=FMath::Max(0.,D-Yard-.25);
    const double HW=W*.5-.24;
    const V Wall=P+X*Front,Mid=Wall-X*(Depth*.5);
    // A deep foundation supports the forecourt where the road is banked.
    G.Box(P-Z*7.485,X*(D*.5),Y*(W*.5),Z*7.502,Col(0x66696a));
    const int Floors=Sports?1:(Campus || H>7.8)?FMath::Max(1,int(H/3.15)):1;
    const double FH=(H-.46)/Floors;
    const double GlassH=FMath::Min(2.57,FH-.883);
    const int Bays=FMath::Clamp(int(HW*.50),2,13);
    const double Bay=(HW-.378)/Bays;
    const double Awning=FMath::Min(Yard*.36,Pumps?Yard*.213:1.9);
    if(!SelfService){
        // A sheltered vestibule with a real setback. The upper floors span
        // the gap, while the ground-level plinth stops short of the doors.
        const double Recess=FMath::Min(Depth*.26,Campus?1.38:Grocery?1.05:.76);
        const double Head=GlassH+.31;
        G.Box(Mid-X*(Recess*.5)+Z*(H*.5),X*((Depth-Recess)*.5),Y*HW,Z*(H*.5),S.Wall);
        G.Panel(Wall-X*(Recess-.01)+Z*(Head*.5),Y*Bay,Z*(Head*.5),Coal);
        G.Panel(Wall+Z*((H+Head)*.5),Y*Bay,Z*((H-Head)*.5),S.Wall);
        G.Panel(Wall-X*(Recess*.5)+Z*Head,Y*Bay,X*(Recess*.5),Coal);
        for(double K:{-1.,1.}){
            const V Edge=Wall+Y*(K*(HW+Bay)*.5);
            G.Panel(Edge+Z*(H*.5),Y*((HW-Bay)*.5),Z*(H*.5),S.Wall);
            G.Panel(Edge+X*.02+Z*.22,Y*((HW-Bay)*.5),Z*.22,Coal);
            G.Panel(Wall-X*(Recess*.5)+Y*(K*HW)+Z*(H*.5),X*(-K*Recess*.5),Z*(H*.5),S.Wall);
            G.Panel(Wall-X*(Recess*.5)+Y*(K*Bay)+Z*(Head*.5),X*(K*Recess*.5),Z*(Head*.5),Col(0x494644));
            G.Panel(Wall-X*.35+Y*(K*(Bay-.025))+Z*(Head*.5),X*(K*.12),Z*(Head*.5),S.Trim);
        }
        G.Box(Mid+Z*(H-.235),X*(Depth*.5+.114),Y*(HW+.118),Z*.241,Coal);
        G.Box(Mid+Z*(H+.023),X*(Depth*.5+.15),Y*(HW+.16),Z*.066,Zinc);
        if(Ravinen){
            for(double K:{-1.,1.}){
                G.Panel(Mid+Y*((HW+.01)*K)+Z*(FH*.5),X*(-K*Depth*.5),Z*(FH*.5),Col(0x955b48));
                G.Panel(Wall+X*.007+Y*(K*(HW+Bay)*.5)+Z*(FH*.5),Y*((HW-Bay)*.5),Z*(FH*.5),Col(0x955b48));
            }
        }
        if(Rise>0.)HallRoof(G,Mid+Z*(H+.08),X,Y,HW,Depth,Rise,Barrel,S.Wall);
        else G.Box(Mid+Z*(H+.099),X*(Depth*.47),Y*(HW-.18),Z*.018,Col(0x4c5357));
        if(Rise==0. && Depth>5. && W>8.){
            const V U=Mid+Y*(HW*.48)+Z*(H+.49);
            G.Box(U,X*.74,Y*1.22,Z*.409,Zinc);
            for(int I=-2;I<=2;++I)G.Panel(U+X*.752+Z*(I*.127),Y*.97,Z*.034,Coal);
        }
        const Tint Glass=Col(0x293e4a),Sky=Col(0x83acbe),Warm=Col(0xffe6a9);
        auto Pane=[&](V Centre,V Across,double HalfH,Tint Low,Tint High){
            const V Up=Z*HalfH,N=V::CrossProduct(Across,Z).GetSafeNormal();
            const int Id=G.Vertex(Centre-Across-Up,N,Low);
            G.Vertex(Centre+Across-Up,N,Low);
            G.Vertex(Centre+Across+Up,N,High);
            G.Vertex(Centre-Across+Up,N,High);
            G.Face(Id,Id+1,Id+2);G.Face(Id,Id+2,Id+3);
        };
        const double Ribs=(Ytre || Ravinen)?.39:Country?.31:0.;
        if(Ribs>0.)for(double U=-HW+.16;U<HW-.12;U+=Ribs)
            if(std::abs(U)>Bay+.06)
                G.Panel(Wall+X*.012+Y*U+Z*(H*.5),Y*.023,Z*(H*.5-.41),Col(Country?0x77543f:0x816854));
        for(int K=0;K<Floors;++K){
            const bool Ribbon=Marikollen || Deichman;
            const double StandardH=K && !Ribbon?GlassH*.371:GlassH*.49;
            const double Base=K*FH+(K?FH*.51:GlassH*.5+.319);
            if(Ribbon && K)G.Panel(Wall+X*.021+Z*Base,Y*HW,Z*(StandardH+.04),Coal);
            for(int I=-Bays;I<Bays;++I){
                const bool Door=!K && (I==-1 || I==0);
                const bool Sash=Country && !Door;
                const double PaneH=Sash?StandardH*.71:StandardH;
                const V Q=Wall+X*(Door?.041-Recess:.041)+Y*((I+.5)*Bay)+Z*(Base+(Sash && !K?.25:0.));
                const double Half=Bay*(Sash?.31:K && !Ribbon?.373:.462);
                if(Sports && std::abs(I+.5)>2.){
                    G.Panel(Q-X*.019,Y*.038,Z*(Base-.30),Coal);
                    continue;
                }
                G.Panel(Q-X*.012,Y*(Half+.05),Z*(PaneH+.056),Country?Ivory:Coal);
                Pane(Q,Y*Half,PaneH,Door?Col(0x483c29):Glass,(K+I)%5?Sky:Col(0x6990a2));
                G.Panel(Q+X*.018+Z*(PaneH*.36),Y*Half,Z*.036,Country?Ivory:Coal);
                if(Door){
                    G.Panel(Q+X*.029-Z*.231,Y*Half,Z*.062,S.Trim);
                    G.Box(Q+X*.061+Y*(I?-.80*Half:.80*Half)-Z*.17,X*.047,Y*.021,Z*.27,Ivory);
                }else if(K || Campus){
                    G.Panel(Q+X*.023,Y*.036,Z*PaneH,Country?Ivory:Coal);
                    if(!Ribbon){
                        const V Sill=Q+X*.122-Z*(PaneH+.056);
                        G.Panel(Sill,Y*(Half+.083),Z*.036,Zinc);
                        G.Panel(Sill+Z*.036-X*.053,X*.053,Y*(Half+.083),Ivory);
                    }
                }else{
                    G.Panel(Q+X*.026+Z*(PaneH*.74),Y*(Half*.75),Z*.028,(I+K)%3==0?Warm:Ivory);
                    if(Grocery){
                        G.Panel(Q+X*.019-Z*(PaneH*.71),Y*Half,Z*(PaneH*.267),S.Main);
                        G.Panel(Q+X*.024-Z*(PaneH*.49),Y*Half,Z*.041,S.Trim);
                        if(std::abs(I+.5)<3.){
                            // Hanging promotional cards behind the mullions.
                            G.Panel(Q+X*.03-Z*.16,Y*(Half*.49),Z*.424,Ivory);
                            G.Panel(Q+X*.04+Z*.116,Y*(Half*.46),Z*.13,S.Main);
                            G.Panel(Q+X*.045-Z*.276,Y*(Half*.35),Z*.147,S.Trim);
                        }
                    }
                }
            }
            for(int J:{-1,1}){
                const int Count=FMath::Clamp(int(Depth/2.),1,13);
                for(int I=0;I<Count;++I){
                    const V T=Wall+Y*((HW+.022)*J)-X*(Depth*(I+.5)/Count)+Z*(K*FH+FH*.526);
                    if(Sports || Campus || Floors>1 || I<2){
                        const V Across=X*(-Depth*(Ribbon?.475:.344)*J/Count);
                        Pane(T,Across,Sports?.43:GlassH*.346,Glass,Sky);
                        G.Panel(T+Y*(J*.018),Across,Z*.026,Coal);
                    }else G.Panel(T,Z*(FH*.43),X*(.045*J),Col(0x595955));
                }
            }
        }
        const double Band=FMath::Min(2.30,FH-GlassH-.25);
        const double SignBase=Sports || Marikollen?GlassH+.58:FH-Band;
        const V Header=Wall+Z*(SignBase+Band*.5);
        const double BandHalf=Campus && !Sports?FMath::Min(HW,5.6):HW;
        G.Box(Header+X*.131,X*.143,Y*BandHalf,Z*(Band*.5),S.Main);
        G.Box(Header+X*.14-Z*(Band*.461),X*.143,Y*BandHalf,Z*.047,S.Trim);
        const double LogoH=FMath::Max(Band*.928,Campus?1.09:1.26);
        const double LogoW=FMath::Min(BandHalf*1.90,FMath::Max(4.72,LogoH*S.Name.Len()*.76));
        const V Logo=Header+X*.322+Z*(LogoH-Band)*.5;
        G.Box(Logo,X*.071,Y*(LogoW*.5+.025),Z*(LogoH*.5+.026),Coal);
        S.Sign(G,Logo+X*.088,X,LogoW,LogoH);
        const double Canopy=FMath::Min(HW-.175,Bay*(Marikollen?2.54:Campus?1.6:Grocery?1.87:1.24));
        G.Box(Wall+X*(Awning*.5)+Z*(GlassH+.25),X*(Awning*.5),Y*Canopy,Z*.082,Coal);
        G.Box(Wall+X*Awning+Z*(GlassH+.25),X*.033,Y*Canopy,Z*.069,S.Trim);
        for(int K:{-1,1}){
            const V Q=Wall+X*(Awning*.86)+Y*((Canopy-.17)*K);
            G.Box(Q+Z*((GlassH+.25)*.5),X*.075,Y*.075,Z*((GlassH+.25)*.5),Ravinen?S.Trim:Zinc);
            G.Panel(Wall+X*(Awning*.5)+Y*(Canopy*.48*K)+Z*(GlassH+.153),Y*.071,X*(Awning*.31),Warm);
        }
        G.Box(Wall+X*((Awning-Recess)*.5)+Z*.07,X*((Awning+Recess)*.5),Y*(HW+.055),Z*.056,Col(0xb4b1a7));
        if(Grocery && Depth>4.){
            // Upper signs wrap the projecting fascia on both approaches.
            for(double K:{-1.,1.}){
                const V N=Y*K,Face=Header+N*(HW+.081)-X*(Depth*.293);
                const double Half=Depth*.28;
                G.Box(Face,X*Half,Y*.088,Z*(Band*.5),S.Main);
                Shop SideMark=S;
                if(!S.Rema){
                    int32 Space=0;
                    if(S.Name.FindChar(' ',Space))SideMark.Name=S.Name.Left(Space);
                }
                SideMark.Sign(G,Face+N*.105,N,Half*1.92,Band*.94);
                G.Panel(Face+N*.101-Z*(Band*.474),X*(-K*Half),Z*.041,S.Trim);
            }
        }
        if(Marikollen || Ytre || Ravinen || Deichman){
            // Project the upper volume over an actual colonnade. Deichman
            // has a glazed corner with vertical white fins. The timber wings
            // at Ravinen and Ytre Enebakk sit on a darker ground floor.
            const double Edge=Deichman?-HW:FMath::Min(HW*.63,FMath::Max(BandHalf+.48,HW*.30));
            const double Reach=FMath::Min(Yard*.62,Marikollen?1.28:3.15);
            const double Sill=Deichman?H*.61:FH+.57;
            const double HalfH=(H-Sill)*.5;
            const V Wing=Wall+Y*((Edge+HW)*.5)+Z*(Sill+HalfH);
            const double HalfW=(HW-Edge)*.5;
            const Tint Cladding=Marikollen?Col(0xbe772d):Deichman?Glass:S.Wall;
            G.Box(Wing+X*(Reach*.5-.02),X*(Reach*.5+.02),Y*HalfW,Z*HalfH,Cladding);
            const V FrontFace=Wing+X*(Reach+.026);
            G.Panel(FrontFace-Z*(HalfH-.078),Y*HalfW,Z*.078,Deichman?Ivory:Coal);
            if(Deichman){
                Pane(FrontFace+X*.01,Y*HalfW,HalfH-.16,Glass,Sky);
                for(double U=-HW+.097;U<HW;U+=.59){
                    const V Fin=Wall+Y*U;
                    G.Box(Fin+X*(Reach+.101)+Z*(H-HalfH),X*.141,Y*.064,Z*HalfH,Ivory);
                    G.Box(Fin+X*.086+Z*((Sill+FH)*.5),X*.116,Y*.064,Z*((Sill-FH)*.5),Ivory);
                }
                G.Box(FrontFace-X*(Reach*.49)-Z*HalfH,X*(Reach*.52),Y*HalfW,Z*.086,Ivory);
            }else{
                for(double U=-HalfW+.14;U<HalfW;U+=.30)
                    G.Panel(FrontFace+Y*U,Y*.02,Z*HalfH,Col(Marikollen?0x945826:0x75563b));
                const int Lights=Marikollen?10:FMath::Max(3,int(HalfW*.71));
                const double Step=(HalfW-.79)/Lights;
                for(int I=0;I<Lights;++I){
                    const V Light=FrontFace+X*.056+Y*((2*I+1-Lights)*Step);
                    const double PanelW=Step*(Marikollen?.93:.76);
                    G.Panel(Light-X*.014,Y*(PanelW+.044),Z*.894,Coal);
                    Pane(Light,Y*PanelW,.834,Glass,Marikollen?Warm:Sky);
                    G.Panel(Light+X*.012,Y*.034,Z*.84,Coal);
                }
                const V Pier=Wall+X*(Reach-.18)+Z*(Sill*.5);
                for(double U:{Edge+.14,HW-.24}){
                    G.Box(Pier+Y*U,X*.132,Y*.116,Z*(Sill*.5),Ravinen?S.Trim:Marikollen?Cladding:Coal);
                }
                if(Marikollen){
                    // Deep yellow entrance frame against the dark horizontal window bands.
                    G.Box(Wall+X*(Awning*.55)+Z*(Head+.069),X*(Awning*.56),Y*Canopy,Z*.151,S.Trim);
                    for(double K:{-1.,1.})
                        G.Box(Wall+Y*((Canopy-.12)*K)+X*(Awning*.86)+Z*(Head*.5),X*.17,Y*.148,Z*(Head*.5),S.Trim);
                }
            }
        }
        if(Bakery && HW>Canopy+.98){
            // Sloping fabric over the two display windows, with a short valance.
            const double Out=Awning*.91;
            for(double K:{-1.,1.}){
                const double Width=HW-Canopy-.43;
                const int Stripes=FMath::Max(3,int(Width/.39)|1);
                const double HalfStripe=.5*Width/Stripes;
                for(int I=0;I<Stripes;++I){
                    const V Tip=Wall+X*Out+Y*(K*(Canopy+.16+(2*I+1)*HalfStripe))+Z*(Head-.413);
                    const Tint Cloth=I%2?S.Trim:S.Main;
                    const V Slope=(Z*.453-X*Out)*.5;
                    G.Panel(Tip+Slope,Y*HalfStripe,Slope,Cloth);
                    G.Panel(Tip+Slope,Slope,Y*HalfStripe,Cloth);
                    G.Panel(Tip-Z*.083,Y*HalfStripe,Z*.083,Cloth);
                }
            }
        }
    }
    if(Pumps)Forecourt(G,S,Wall+X*(Yard*.548),X,Y,W*.731,Yard*.62);
    else{
        for(int J=0;J<6;++J)
            G.Panel(Wall+X*(Awning*1.02+(Yard-Awning*1.02)*(J+.5)/6.)+Z*.029,
                    X*((Yard-Awning*1.02)/22.),Y*(Bay*.75),Ivory);
        const double Length=FMath::Min(4.92,Yard-Awning-.18);
        if(Length>1.)for(double Side:{-1.,1.}){
            for(double U=Bay*1.48;U<HW-.4;U+=2.62)
                G.Panel(Wall+X*(Awning+Length*.5+.11)+Y*(Side*U)+Z*.032,X*(Length*.5),Y*.047,Ivory);
        }
    }

    // A two-sided blade addresses cyclists approaching in either direction.
    // Wider school signs sit lower, on two posts next to the pedestrian gate.
    const double Width=FMath::Min(Yard*.655,Campus||S.Store?3.94:2.10);
    const double Tall=Campus?1.36:Pumps?1.72:1.53;
    const double BaseH=Campus?2.08:Pumps?4.52:3.62;
    const V Stand=Wall+X*(Yard-Width*.55)+Y*(HW-.375),Top=Stand+Z*BaseH;
    G.Box(Stand+Z*.184,X*(Width*.48),Y*.278,Z*.17,Col(0x9e9b90));
    for(double Side:{-1.,1.})
        G.Box(Stand+Z*(BaseH*.5)+X*(Side*.38*Width),X*.067,Y*.066,Z*(BaseH*.5),Coal);
    G.Box(Top,X*(Width*.5),Y*.134,Z*(Tall*.5),S.Main);
    G.Box(Top-Z*(Tall*.5),X*(Width*.5),Y*.139,Z*.067,S.Trim);
    for(int J:{-1,1}){
        const V N=Y*J;
        S.Sign(G,Top+N*.15,N,Width*.963,Tall*.91);
        if(Pumps){
            const V Q=Top-Z*1.58+N*.111;
            G.Panel(Q,Z*.583,X*(J*Width*.48),Coal);
            Line(G,Q+Z*.263+N*.022,N,TEXT("95"),Width*.69,.39,Ivory,true);
            Line(G,Q-Z*.246+N*.022,N,TEXT("D"),Width*.69,.39,S.Trim,true);
        }
    }
    if(!Pumps && Yard>2.6){
        // Galvanised bicycle stands at the opposite end of the pavement.
        for(int I=0;I<3;++I){
            const V Foot=Wall+X*(.42+.61*I)-Y*(HW-.89);
            for(int J:{-1,1})G.Pole(Foot+Y*(.405*J),Foot+Y*(.405*J)+Z*.857,.027,.027,Zinc,5);
            G.Pole(Foot-Y*.405+Z*.857,Foot+Y*.405+Z*.857,.027,.027,Zinc,5);
        }
    }
}
#endif
}

#ifndef DRIV_STORE_SIGNS_ONLY
static void OsloMarket(Batch& B,const Prop& A)
{
    OsloStoreArt::Site(B,A);
}
#endif
