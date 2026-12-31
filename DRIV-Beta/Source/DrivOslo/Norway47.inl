namespace Norway47 {
using namespace DrivFlanders::Art;
static Frame FrameAt(const FNetwork47& R,const TArray<V>& Path,double S){
    const int Last=Path.Num()-1;
    int J=FMath::Clamp(int(S*.5),0,Last-1);
    V P=FMath::Lerp(Path[J],Path[J+1],S*.5-J)*.01;
    const int K=FMath::Clamp(FMath::RoundToInt(S*.5),0,Last);
    V X=(Path[FMath::Min(Last,K+1)]-Path[FMath::Max(0,K-1)]).GetSafeNormal2D();
    return {P,X,V::CrossProduct(Up,X),R.Half(S)};
}
static void Pine(Gfx& G,V P,double H,int K){
    Shaft(G,P-Up*1.8,P+Up*(H*.76),H*.021,H*.012,Oak,5);
    const auto Leaf=Tone(K%3==0?0x335f4c:K%3==1?0x4f764c:0x42644b);
    for(int J=0;J<4;J++){
        double Base=(.18+J*.157)*H;
        Shaft(G,P+Up*Base,P+Up*(Base+H*(.46-.032*J)),(.204-.032*J)*H,.019,Multiply(Leaf,.71+.118*J),7,true);
    }
}
static void Norsk(Gfx& G,V O,V Fly,double W){
    V A=O+Up*3.8;
    Shaft(G,O-Up*.12,A+Up*.16,.037,.025,Snow,5);
    V N=V::CrossProduct(Fly,Up);
    for(int J=0;J<5;J++){
        double X0=J/5.,X1=(J+1)/5.;
        auto Q=[&](double X,double H){return A+(Fly*X+N*(.094*std::sin(7.*X))-Up*(H+.12*X*X))*W;};
        for(int S:{-1,1}){
            auto Strip=[&](double Lo,double Hi,C Ink47,double Lift){
                V L=N*(S*Lift);
                G.Quad(Q(X0,Lo)+L,Q(X1,Lo)+L,Q(X1,Hi)+L,Q(X0,Hi)+L,N*S,Ink47,Ink47);
            };
            Strip(0,.72,Red,0.);Strip(.25,.47,Snow,.004);Strip(.30,.42,Tone(0x182e64),.012);
            if(J==1 || J==2){
                const auto Bar=[&](double L,double R,double D,C Col){
                    V B=N*(D*S);
                    G.Quad(Q(L,0)+B,Q(R,0)+B,Q(R,.72)+B,Q(L,.72)+B,N*S,Col,Col);
                };
                if(J==1)Bar(.24,.46,.008,Snow);else Bar(.29,.41,.015,Tone(0x182e64));
            }
        }
    }
}
static void Boat(Gfx& G,V O,V X,double L,bool Cruise){
    V Y=V::CrossProduct(Up,X),A=X*(L*.5),B=Y*(L*(Cruise?.085:.154));
    const int Decks=Cruise?6:1;
    double H=L*(Cruise?.033:.12);
    G.Box(O+Up*(.32*H),A*.83,B,Up*(H*.65),Tone(0x26394a));
    for(int S:{1,-1}){
        V P=O+B*S+A*.83;
        G.Quad(P-Up*H,O+A-Up*H,O+A*1.17+Up*H,P+Up*H,Y*S,Ink,Snow);
        G.Tri(P+Up*H,O+A*1.17+Up*H,O+A*.83+Up*H,Snow,Up);
        G.Quad(O+B*S-A*.68,O+B*S-A*1.15,O+B*S*1.8-A*2.4,O+B*S*1.9-A*2.5,Up,Tone(0x93cbd0),Tone(0x3b8d9a));
    }
    for(int I=0;I<Decks;I++){
        V P=O+Up*(H*(1.28+I*.55))-A*.06;
        G.Box(P,A*(.78-I*.039),B*.99,Up*(H*.30),Snow);
        G.Box(P+Up*(.04*H),A*(.79-I*.039),B,Up*(H*.115),Glass);
    }
    if(Cruise)Shaft(G,O-A*.43+Up*(H*3.5),O-A*.45+Up*(H*5.6),.61*H,.47*H,Red,10,true);
    else {Shaft(G,O,O+Up*L,.04,.024,Steel);for(int S:{1,-1})G.Tri(O+Up*.96*L,O+Up*.32*L,O+Up*.32*L-A*.77,Snow,Y*S);}
}
#include "CitySites.inl"
#include "WestSites.inl"
struct Terrain{
 const int32* Data;
 const int16* Elev;
 int W,H,Step;
 Terrain(const FNetwork47& R){
    Data=(const int32*)R.Relief.GetData();Elev=(const int16*)(Data+5);
    W=Data[0];H=Data[1];Step=Data[4];
 }
 double Z(double X,double Y)const{
    X=FMath::Clamp((X-Data[2])/Step,0.,W-1.);Y=FMath::Clamp((Y-Data[3])/Step,0.,H-1.);
    int I=FMath::Min(int(X),W-2),J=FMath::Min(int(Y),H-2);
    const int16* V0=Elev+J*W+I;
    return .1*FMath::Lerp(FMath::Lerp(double(V0[0]),double(V0[1]),X-I),FMath::Lerp(double(V0[W]),double(V0[W+1]),X-I),Y-J);
 }
};
static bool Region(FNetwork47& N,const FString& Folder){
 if(!FFileHelper::LoadFileToArray(N.Relief,*(Folder/(N.Map+TEXT(".bin")))) || N.Relief.Num()<40)return false;
 Terrain D(N);int64 Remaining=N.Relief.Num()-20-2LL*D.W*D.H;
 if(D.Step<=0 || D.W<2 || D.H<2 || Remaining<8)return false;
 const uint8* P=N.Relief.GetData()+N.Relief.Num()-Remaining;
 auto Read=[&](){int I; FMemory::Memcpy(&I,P,4); P+=4; Remaining-=4;return I;};
 int B=Read(); if(B<0 || B>100000 || Remaining<32LL*B+4)return false;
 P+=B*32; Remaining-=B*32;
 int Edges=Read(); if(Edges<0 || Edges>5000)return false;
 for(int I=0;I<Edges;I++){
    if(Remaining<4)return false;
    int Size=Read();if(Size<0 || Size>250000 || Remaining<12LL*Size)return false;
    N.Cuts.Add(N.Distant.Num());
    for(int J=0;J<Size;J++){
        float F[3];FMemory::Memcpy(F,P,12);P+=12;Remaining-=12;
        N.Distant.Add(V(F[0],F[1],F[2]));
    }
 }
 N.Cuts.Add(N.Distant.Num());return Remaining==0;
}
static void Horizon(FNetwork47& R,UProceduralMeshComponent* Target,V P){
    const int Key=FMath::RoundToInt(P.X/500.)+1000*FMath::RoundToInt(P.Y/500.);
    if(Key==R.PanKey)return;R.PanKey=Key;
    Terrain T(R);
    Gfx G;
    const double X=500.*FMath::RoundToInt(P.X/500.),Y=500.*FMath::RoundToInt(P.Y/500.);
    const double Radius=R.City?2700.:10500.;
    // Match boundary vertices to the coarser grid to avoid skyline holes.
    auto Pt=[&](double A,double B){
        double M=FMath::Max(FMath::Abs(A),FMath::Abs(B));
        double Coarse=M==800.?(R.City?50.:100.):(!R.City && M==4400.?200.:0.);
        if(Coarse<=0.)return V(X+A,Y+B,T.Z(X+A,Y+B));
        bool FixedX=FMath::Abs(A)==M;
        double U=FixedX?B:A;
        double S=std::floor(U/Coarse)*Coarse;
        auto Z=[&](double Q){return FixedX?T.Z(X+A,Y+Q):T.Z(X+Q,Y+B);};
        return V(X+A,Y+B,FMath::Lerp(Z(S),Z(S+Coarse),(U-S)/Coarse));
    };
    const auto Ground=[&](double Step,double Inner,double Outer){
        for(double I=-Outer;I<Outer;I+=Step)for(double J=-Outer;J<Outer;J+=Step){
            if(I>=-Inner && I<Inner && J>=-Inner && J<Inner)continue;
            V A=Pt(I,J),B=Pt(I+Step,J),C1=Pt(I+Step,J+Step),D=Pt(I,J+Step);
            double Slope=FMath::Max(FMath::Abs(A.Z-C1.Z),FMath::Abs(B.Z-D.Z))/Step;
            double U=.55*std::sin(.016*A.X)+.45*std::cos(.029*A.Y);
            double Z=A.Z+U*73.;
            C Col=R.City?Tone(0x738055):Z>1150. && Slope<.95?Tone(0xe7eff3):Z>900. || Slope>1.16?Tone(0x77777a):Z>590. || Slope>.87?Tone(0x727856):Z>300.?Tone(0x3e614d):Tone(0x55764c);
            Col=Multiply(Col,1.+U*.08);
            G.Tri(A,B,C1,Col,Up);G.Tri(A,C1,D,Multiply(Col,.985),Up);
        }
    };
    Ground(R.City?10.:20.,0.,800.);
    Ground(R.City?50.:100.,800.,R.City?2700.:4400.);
    if(!R.City)Ground(200.,4400.,10600.);
    G.Panel(V(X,Y,.13),V(Radius,0,0),V(0,Radius,0),Up,Tone(0x276277),Tone(0x4494a2));
    for(int I=0;I<1060;I++){
        double A=std::sin(I*73.724)*1380.,B=std::cos(I*3.733)*1380.;
        if(T.Z(X+A,Y+B)>.1)continue;
        G.Panel(V(X+A,Y+B,.16),V(1.+I%13,0,0),V(0,.13+I%9*.071,0),Up,Tone(0x7abac0),Tone(0x457d8c));
    }
    if(!R.City)for(int K=0;K<R.Cuts.Num()-1;K++){
        for(int I=R.Cuts[K]+1;I<R.Cuts[K+1];I++){
            V A=R.Distant[I-1],B=R.Distant[I];
            if((B-P).SizeSquared2D()>3500.*3500.)continue;
            V Y1=V::CrossProduct(Up,B-A).GetSafeNormal2D()*3.1;
            A.Z-=.27;B.Z-=.27;
            G.Quad(A-Y1,A+Y1,B+Y1,B-Y1,Up,Slate,Slate);
            for(int Side47:{-1,1}){
                V U=A+Y1*Side47,V1=B+Y1*Side47,C2=U,D2=V1;
                C2.Z=FMath::Min(U.Z-1.,T.Z(U.X,U.Y)-3.);
                D2.Z=FMath::Min(V1.Z-1.,T.Z(V1.X,V1.Y)-3.);
                G.Quad(U,V1,D2,C2,Y1*Side47,Slate,Tone(0x625e52));
            }
        }
    }
    if(R.City){
        const uint8* Data=R.Relief.GetData()+20+2*T.W*T.H;
        int Count;FMemory::Memcpy(&Count,Data,4);Data+=4;
        for(int I=0;I<Count;I++,Data+=32){
            float F[8];FMemory::Memcpy(F,Data,32);
            V O(F[0],F[1],F[2]);if((O-P).SizeSquared2D()>1470.*1470.)continue;
            bool Clear=true;
            const double Rad=FMath::Sqrt(F[3]*F[3]+F[4]*F[4])+10.;
            for(int J=0;J<R.Distant.Num();J+=2)if((R.Distant[J]-O).SizeSquared2D()<Rad*Rad){Clear=false;break;}
            if(!Clear)continue;
            V A=V(std::cos(F[5]),std::sin(F[5]),0.)*F[3];
            V B=V(-std::sin(F[5]),std::cos(F[5]),0.)*F[4];
            C Body=Tone(I%4==1?0xa7684c:I%4==0?0xe2c790:0xcebaa4);
            G.Box(O+Up*(.5*F[6]-2.),A,B,Up*(.5*F[6]+2.),Body);
            G.Box(O+Up*F[6],A*1.01,B*1.01,Up*.64,Slate);
            if((O-P).SizeSquared2D()<540.*540.)
            for(int J=1;J<F[6]/3.;J++) G.Box(O+Up*(3.*J),A*1.012,B*1.012,Up*.52,Glass);
        }
    }
    G.Submit(Target,0,Target->GetMaterial(0));
}
static void Portal(Gfx& G,Frame F,bool City){
    const V A=F.X,B=F.Y,P=F.P;
    const double W=F.W+.5;
    for(int K:{1,-1}){
        V O=P+B*(K*W);
        G.Box(O+Up*2.75,A*.5,B*.38,Up*2.76,Ink);
        for(int J=0;J<4;J++)G.Box(O+Up*(J*.36+.6),A*.513,B*.39,Up*.115,K==1?Red:Snow);
        Norsk(G,O+B*K, B*K,.86);
    }
    G.Box(P+Up*5.27,A*.6,B*(W+.41),Up*.7,Ink);
    G.Box(P+Up*4.60,A*.61,B*(W+.41),Up*.042,Tone(0x40e9d4));
    Label(G,P+Up*5.29-A*.617,B,-A,City?TEXT("BROSTEIN   OSLO"):TEXT("BROSTEIN   NORGE"),2.*W,.74,Snow);
    for(int I=-10;I<10;I++)for(int J=0;J<3;J++){
        Face(G,P+B*((I+.5)*F.W*.1)+A*(J*.202)+Up*.037,A*.102,B*(.05*F.W),Up,(I+J)%2?Snow:Ink);
    }
}
static void Shop(Gfx& G,V O,V N,V Y,int K,double Width,bool Timber,bool Light){
    double D=3.7,H=Timber?4.2+K%3:10.7+3.12*(K%4);
    const uint32 Palette[]={0xd2b37c,0x923f32,0xd5d6bd,0xe7dcc6,0xa59487,0xe9d3af,0xc68562};
    C Wall=Tone(Palette[K%7]);
    V B=O-N*D;
    Ridge(G,B,N,Y,Width,D,H,Timber?1.9:2.1,Wall,K%3?Slate:Tone(0xb15e45));
    for(double Z=Timber?1.4:4.8;Z<H-.66;Z+=Timber?2.5:3.03){
        for(double J=-Width+1.47;J<Width-.5;J+=2.54){
            V P=O+Y*J+Up*Z+N*.08;
            Face(G,P,Y*.65,Up*1.03,N,Snow);
            Face(G,P+N*.025,Y*.56,Up*.935,N,(Light && (K+int(J))%3)?Tone(0xffc370):Glass);
            Face(G,P+N*.055,Y*.032,Up*.94,N,Snow);
            Face(G,P+N*.06,Y*.56,Up*.029,N,Snow);
        }
    }
    for(int Side:{-1,1}){
        const V SideN=Y*Side;
        const V Facade=B+SideN*(Width+.014);
        G.Box(Facade+Up*(H-.27),N*D,SideN*.09,Up*.085,Snow);
        for(double Z=1.72;Z<H-.7;Z+=3.03)for(int J:{-1,0,1}){
            V P=Facade+N*(2.27*J)+Up*Z;
            Face(G,P,N*.59,Up*.94,SideN,Snow);
            Face(G,P+SideN*.027,N*.49,Up*.85,SideN,Light && (K+J)%3==0?Tone(0xffcd93):Glass);
            Face(G,P+SideN*.054,N*.027,Up*.87,SideN,Snow);
        }
    }
    G.Box(O+Up*(H-.28),Y*Width,N*.16,Up*.084,Snow);
    if(Timber)return;
    const TCHAR* Names[]={TEXT("OSLO SYKKEL"),TEXT("KAFFE"),TEXT("BLOMSTER"),TEXT("BRØD"),TEXT("FJORD"),TEXT("APOTEK"),TEXT("GALLERI"),TEXT("KIOSK")};
    C Brand=Tone(K%3==0?0x253e39:K%3==1?0x822e2b:0x2c394e);
    G.Box(O+N*.05+Up*1.59,Y*Width,N*.094,Up*1.59,Brand);
    for(double J=-Width+1.2;J<Width-.5;J+=2.25){
        Face(G,O+Y*J+Up*1.24+N*.16,Y*.99,Up*1.045,N,Light?Tone(0xffbf6a):Glass);
    }
    Label(G,O+Up*2.81+N*.163,-Y,N,Names[K%8],Width*1.74,.41,Snow);
    if(K%4==1){
        for(int J=-5;J<5;J++)G.Box(O+Up*2.37+N*.85+Y*((J+.5)*Width*.2),Y*(Width*.1),N*.9-Up*.24,Up*.037,J%2?Snow:Brand);
        for(int J=-2;J<=2;J+=2){
            V Table=O+N*1.58+Y*(J*1.54);
            Shaft(G,Table,Table+Up*.79,.053,.053,Oak,5);
            Shaft(G,Table+Up*.78,Table+Up*.84,.5,.5,Snow,9,true);
        }
    }
}

static double Margin(const TArray<V>& Road,int I,V P,V Across,double W){
    double Far=78.;
    for(int J=FMath::Max(0,I-245);J<FMath::Min(Road.Num(),I+246);J+=3){
        if(FMath::Abs(J-I)<8)continue;
        const V D=Road[J]*.01-P;
        const double U=V::DotProduct(D,Across);
        if(U>.4)Far=FMath::Min(Far,.48*D.SizeSquared2D()/U);
    }
    return FMath::Max(.6,Far-W);
}
#include "FranceScene.inl"
static void Street(Gfx& G,const FNetwork47& N,const TArray<V>& Road,int Start,int End){
    Terrain Terrain47(N);
    const bool Lit=U3::Get().Hour>=7 || U3::Get().Night>.28f;
    const bool Fans=U3::Get().Crowd>0;
    const int Last=Road.Num()-1;
    auto Point=[&](int I){return FrameAt(N,Road,I*2.);};
    auto A=Point(Start);
    double Margins[]={0.,0.};
    for(int I=Start;I<End;I++){
        const auto B=Point(I+1);
        const auto& Q=N.At(I*2.+.9);
        const int K=FMath::Abs(int(A.P.X+37000.)*157+int(A.P.Y+37000.)*43)%126723;
        const bool Harbour=N.City && (Q.Zone==TEXT("harbour") || Q.Zone==TEXT("fortress") || Q.Zone==TEXT("barcode"));
        const bool Park=Q.Zone==TEXT("park") || Q.Zone==TEXT("palace") || Q.Zone==TEXT("ekeberg");
        const bool Alley=Q.Zone==TEXT("damstredet");
        const bool Center=N.City && !Harbour && !Park && !Alley;
        const bool Sprint=(Last-I)<68;
        const bool Crowd=Fans && (Sprint || (N.City && (K%31==2 || I%400<58 || Q.Rock==4)));
        const bool Low=N.City || A.P.Z<510.;
        const V L=A.P-A.Y*A.W,R=A.P+A.Y*A.W,T=B.P+B.Y*B.W,U=B.P-B.Y*B.W;
        auto Tint=Q.Gravel?Tone(0xb19877):Q.Rock?Tone(0x74716c):Tone(0x474c52);
        G.Quad(L,R,T,U,Up,Tint,Multiply(Tint,.985+.004*(K%7)));
        if(Q.Rock)DrivFlanders::Polder::PaveStones(G,A,B,I);
        auto Stripe=[&](double D,double E,double W,C Color,double Lift){
            V P=A.P+A.Y*D+Up*Lift,H=B.P+B.Y*E+Up*Lift;
            G.Quad(P-A.Y*W,P+A.Y*W,H+B.Y*W,H-B.Y*W,Up,Color,Color);
        };
        if(!Q.Rock && !Q.Gravel && A.W>2.91 && I%6<2 && !Park)Stripe(0.,0.,.041,Tone(0xeac661),.018);
        bool Trikk=N.City && (Q.Edge==TEXT("c-gr") || Q.Edge==TEXT("c-bl") || Q.Edge==TEXT("c-ol") || Q.Edge==TEXT("c-de") || Q.Edge==TEXT("c-kj") || Q.Edge==TEXT("o11"));
        if(Trikk)for(double D:{-2.3,-.865,.865,2.3}){
            Stripe(D,D,.067,Ink,.016);Stripe(D,D,.032,Steel,.021);
        }
        for(int S:{-1,1}){
            const V Y=A.Y*S,X=A.X;
            const V P=A.P+Y*A.W,E=B.P+B.Y*(B.W*S);
            if(!Q.Rock && !Q.Gravel)Stripe(S*(A.W-.21),S*(B.W-.21),.062,Snow,.015);
            if(!N.City && !Q.Gravel && !Q.Rock && K%5==0)G.Box(P-Y*.26+Up*.026,Y*.05,X*.09,Up*.015,Steel);
            int J=(S+1)/2;
            if(!(I%4) || I==Start)Margins[J]=Margin(Road,I,A.P,Y,A.W);
            const double Clear=Margins[J];
            if(!N.City)Fjord47::EdgeDetail(G,A,B,S,Clear,Q.Zone,K,I);
            bool Walk=N.City && !Park;
            const double W=FMath::Min(Clear,Walk?(Alley?.72:3.67):1.18);
            const V P0=P+Up*(Walk?.087:-.028),P1=E+Up*(Walk?.087:-.028);
            const V W0=P0+Y*W,W1=P1+B.Y*(W*S);
            const auto Edge=Walk?Tone(0xa4a099):Tone(0x99886d);
            G.Quad(P0-Up*.38,P1-Up*.38,P1,P0,-Y,Slate,Edge);
            G.Quad(P0,P1,W1,W0,Up,Edge,Multiply(Edge,1.02));
            const double GroundWidth=FMath::Min(Clear,N.City?31.:58.);
            V Outer=P+Y*GroundWidth,EndOuter=E+B.Y*(S*GroundWidth);
            auto Bank=[&](V& Vertex,double H){
                double Soil=Terrain47.Z(Vertex.X,Vertex.Y);
                if(N.City && !Harbour)Soil=FMath::Max(H-3.7,Soil);
                Vertex.Z=FMath::Clamp(Soil,H-GroundWidth*.96,H+GroundWidth*1.12);
            };
            Bank(Outer,P.Z);Bank(EndOuter,E.Z);
            if(!N.City && (Q.Zone==TEXT("orne") || FMath::Abs(N.Waterfall-I*2.)<53.)){
                // Taper the verge down below the viewpoint and along the gorge.
                auto SetBank=[&](V& Vtx,double H,double Station){
                    double Weight=FMath::Clamp((49.-FMath::Abs(N.Waterfall-Station))/23.,0.,1.);
                    for(const auto& M:N.Places)if(M.Kind==TEXT("lookout") && M.Side*S>0. && M.Name.Contains(TEXT("rnesvingen")))
                        Weight=FMath::Max(Weight,FMath::Clamp((26.-FMath::Abs(M.S-Station))/12.,0.,1.));
                    Vtx.Z=FMath::Lerp(Vtx.Z,FMath::Min(Vtx.Z,H-GroundWidth*.18),Weight);
                };
                SetBank(Outer,P.Z,I*2.);SetBank(EndOuter,E.Z,I*2.+2.);
            }
            C Verge=Walk?Tone(0x938f81):A.P.Z>1150.?Tone(0xe3e8ee):Low?Tone(0x75934c):Tone(0x7c8157);
            G.Quad(W0,W1,EndOuter,Outer,Up,Verge,Multiply(Verge,.78));
            if(!N.City){
                V L0=Outer,L1=EndOuter;
                L0.Z=FMath::Min(L0.Z-.05,Terrain47.Z(L0.X,L0.Y)-4.);
                L1.Z=FMath::Min(L1.Z-.05,Terrain47.Z(L1.X,L1.Y)-4.);
                G.Quad(Outer,EndOuter,L1,L0,Y,Verge,Slate);
            }
            G.Quad(W0,W1,W1-Up*8.,W0-Up*8.,Y,Slate,Tone(0x6a6457));
            if(Harbour && A.P.Z<9. && Terrain47.Z(Outer.X,Outer.Y)<.1)
                G.Quad(W0,W1,W1-Up*15.,W0-Up*15.,Y,Tone(0x9c9487),Slate);
            bool Gap=Clear<11.;
            if(!N.City)for(const auto& M:N.Places)if(M.Side*S>0. && FMath::Abs(M.S-I*2.)<27.){Gap=true;break;}
            if(N.City && !Gap && I%7==0)for(const auto& H:N.Places){
                if(H.Side*S>0. && FMath::Abs(H.S-2.*I)<(H.Kind==TEXT("wood")?19.:47.)){Gap=true;break;}
            }
            bool Bridge47=false;
            if(!N.City)for(const auto& M:N.Places)if(M.Kind==TEXT("bridge") && FMath::Abs(M.S-I*2.)<11.){Bridge47=true;break;}
            const bool Rail=!N.City && (Bridge47 || Outer.Z<P.Z-3.2 || A.P.Z>450.);
            const bool Stigfoss47=!N.City && FMath::Abs(N.Waterfall-I*2.)<14.;
            if(Stigfoss47){
                V Outside=P+Y*.38,NextOutside=E+B.Y*(S*.38);
                V Cross47=NextOutside-Outside;
                V Center47=(Outside+NextOutside)*.5;
                G.Box(Center47+Up*.215,Cross47*.506,Y*.274,Up*.47,Tone(0x53545a));
                G.Box(Center47+Up*.709,Cross47*.498,Y*.299,Up*.063,Tone(K%2?0x797873:0x696960));
                G.Box(Outside+Up*.56,Cross47.GetSafeNormal()*.195,Y*.311,Up*.407,Tone(0x67665f));
            }else if(Rail && !Sprint){
                G.Box(P+Y*.24+Up*.31,X*.055,Y*.066,Up*.5,Steel);
                V Bar=Up*.75+Y*.19;
                G.Box((P+E)*.5+Bar,(E-P)*.506,Y*.055,Up*.108,Steel);
                if(!(I%4))G.Box(P+Bar-Y*.064,X*.087,Y*.008,Up*.04,Snow);
            }
            if((N.City && !Alley && !Park && (Sprint || I%52<39 || Q.Rock==4)) || (!N.City && Sprint)){
                V Shift=Y*.22;
                DrivFlanders::Art::Fence(G,P+Shift,E+Shift,-Y,(I/3+J*3)%8,true);
            }
            if(Crowd && Clear>1.8 && (!Rail || Sprint) && !Alley){
                if(Sprint || I%2==0)Fan(G,P+Y*.98+Up*.075,-Y,K,false);
                if(Sprint && K%3 && Clear>2.6)Fan(G,P+Y*1.57+X*.52,-Y,K+13,true);
            }
            if(Clear>1.6 && ((Sprint && I%9==0) || (N.City && I%32==11)))Norsk(G,P+Y*1.28,X,.81+.07*(K%5));
            if(I%7==0 && !Gap && (Center || Alley || (Harbour && S>0 && Q.Zone!=TEXT("barcode")))){
                Shop(G,P+Y*(W+.78),-Y,X*S,K+S+2,Alley?5.2:6.84,Alley,Lit);
            }else if(!N.City && !Gap && Clear>21. && Low && K%89==2){
                if(Outer.Z>.4 && FMath::Abs(Outer.Z-P.Z)<14.)Fjord47::Farm(G,P,X,Y,K,Lit);
            }
            if(!Alley && N.City && I%14==5 && Clear>2.4){
                V Base47=P+Y*.82;
                Shaft(G,Base47,Base47+Up*5.75,.102,.044,Slate);
                Shaft(G,Base47+Up*5.75,Base47+Up*6.1-Y*1.55,.063,.05,Slate);
                G.Box(Base47+Up*6.06-Y*1.57,X*.22,Y*.39,Up*.068,Lit?Tone(0xffdf91):Steel);
            }
            if((N.City || (!Gap && FMath::Abs(N.Waterfall-I*2.)>45.)) && U3::Get().Plants && Low && !Alley && !Sprint && Clear>7. && (Park?I%3==1:N.City?I%17==11:K%5==1)){
                V Plant=P+Y*(N.City && !Park?2.44:4.7+K%3);
                Plant.Z=FMath::Lerp(P.Z,Outer.Z,4./GroundWidth);
                if(Plant.Z>1. || !Harbour){
                    if(N.City)DrivFlanders::Polder::Poplar(G,Plant,X,Y,K,false);
                    else if(Plant.Z>.75)Fjord47::Tree(G,Plant,5.6+K%9,K);
                }
            }
            if(!N.City && Clear>5. && !Low && I%3==0){
                V O=P+Y*(3.+K%3)-Up*.9;
                Shaft(G,O,O+X*.41+Up*(1.12+.25*(K%5)),1.4,.62,Tone(K%2?0x756f69:0x958b7d),5,true);
            }
        }
        A=B;
    }
    for(const auto& M:N.Places)if(M.S>=Start*2. && (M.S<End*2. || End==Last)){
        Frame F=FrameAt(N,Road,M.S);
        if(N.City)CitySite(G,F,M.Kind,M.Name,M.Side);
        else WestSite(G,F,M.Kind,M.Name,M.Side);
    }
    auto Board=[&](double Pos,FString Text,int S){
        if(Pos<Start*2. || Pos>=End*2.)return;
        auto F=FrameAt(N,Road,Pos);
        V O=F.P+F.Y*(S*(F.W+1.2));
        Shaft(G,O-Up*.2,O+Up*2.67,.066,.051,Steel);
        G.Box(O+Up*2.09,F.Y*.92,Up*.55,F.X*.059,Ink);
        Label(G,O+Up*2.09-F.X*.069,F.Y,-F.X,Text,1.6,.39,Snow);
    };
    for(int I=0;I<N.Turns.Num();I++)Board(N.Turns[I]-14.,FString::Printf(TEXT("%02d / 11"),I%11+1),1);
    for(int D:{1000,500,300,200,100})Board(Last*2.-D,FString::Printf(TEXT("%d M"),D),1);
    if(End==Last){
        const auto F=Point(Last);
        Portal(G,F,N.City);
        // Continue the road and its shoulder under the rider beyond the timing mat.
        const V Apron=F.P+F.X*8.;
        G.Panel(Apron-Up*.009,F.X*8.02,F.Y*F.W,Up,Tone(0x4a4d50),Tone(0x42464a));
        for(int Side:{-1,1}){
            V Edge=Apron+F.Y*((F.W+.68)*Side)-Up*.03;
            G.Box(Edge-Up*.31,F.X*8.,F.Y*.68,Up*.31,Slate);
        }
    }
}
}
bool ADrivPawn::LoadNetwork(){
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    if(!Paint || !Norway47::Region(*Network,FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")))return false;
    auto* RoadPaint=Network->French?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn):nullptr;
    SpainLoaded.Init(INDEX_NONE,DrivAxarquia::Slots);
    for(int I=0;I<DrivAxarquia::Slots;I++){
        auto* Tile=NewObject<UProceduralMeshComponent>(this);
        Tile->SetupAttachment(GetRootComponent());Tile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Tile->SetMaterial(0,RoadPaint?RoadPaint:Paint);if(Network->French)Tile->SetMaterial(1,Paint);Tile->RegisterComponent();SpainTiles.Add(Tile);
    }
    Land->SetMaterial(0,Paint);Leaves->SetMaterial(0,Paint);
    return true;
}
void ADrivPawn::NetworkTile(int32 Tile,UProceduralMeshComponent* Dest){
    int Begin=Tile*80,End=FMath::Min(Begin+80,Path.Num()-1);
    Norway47::Gfx G;
    if(Network->French){
        Norway47::France48::Surface(Dest,*Network,Path,Begin,End);
        Norway47::France48::StreetFR(G,*Network,Path,Begin,End,Seconds);
        G.Submit(Dest,1,Dest->GetMaterial(1));
        return;
    }
    Norway47::Street(G,*Network,Path,Begin,End);
    G.Submit(Dest,0,Dest->GetMaterial(0));
}
void ADrivPawn::NetworkMotion(){
    using namespace Norway47;
    if(Network->French)France48::Panorama(*Network,Land,At(Metres)*.01,Path);
    else Horizon(*Network,Land,At(Metres)*.01);
    const int Key=int((Seconds+Network->FerryTime)*15.);
    if(Network->FrameKey==Key)return;
    Network->FrameKey=Key;
    Gfx G;
    if(Network->French)France48::WeatherFR(G,*Network,Path,Metres,Seconds,Speed);
    else if(Network->City){
        if(FMath::Abs(At(Metres).Y)<164000.){
            for(int I=0;I<6;I++)Boat(G,V(-1120.+I*54.,199.+I*17.,.23),V(.8,.6,0.),10.+I%3,false);
        }
    }else WestMotion(G,*Network,Path,Metres,Seconds);
    G.Submit(Leaves,0,Leaves->GetMaterial(0));
}
bool ADrivPawn::NetworkContinue(const FString& Next){
    if(!InNetwork() || !Session.bReturnValid || !bPausedRide)return false;
    const FString Folder=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData");
    TArray<FString> Lines,V;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(Folder/(Next+TEXT(".csv")))) || Lines.Num()<30 || Lines.Num()>150001)return false;
    auto N=MakeShared<FNetwork47>();TArray<FVector> P;
    if(!N->Read(Folder/(Next+TEXT(".bin")),Next,Lines.Num()))return false;
    for(const auto& Row:Lines){
        if(Row.ParseIntoArray(V,TEXT(","),false)!=3)return false;
        P.Add(FVector(FCString::Atod(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]))*100.);
    }
    int J=0;
    N->FrRace=Network->FrRace;N->FrNight=Network->FrNight;N->FrSteady=Network->FrSteady;
    if(!Network->Ferry && Next!=Network->Id){
        for(int K=1;K<P.Num()-1;K++)if((P[K]-Path.Last()).SizeSquared()<(P[J]-Path.Last()).SizeSquared())J=K;
        if(Network->Id==TEXT("fr-huez"))for(const auto& Segment:N->Times)
            if(Segment.Key==TEXT("climb-balcons"))J=FMath::CeilToInt(Segment.B*.5);
        if((P[J]-Path.Last()).Size()>8500.)return false;
    }
    if(Next==Network->Id && (P[0]-Path.Last()).Size()>8500.)return false;
    N->Relief=MoveTemp(Network->Relief);N->Distant=MoveTemp(Network->Distant);N->Cuts=MoveTemp(Network->Cuts);
    Network=N;Network->Extra=true;
    // Further kilometres belong in this diary but cannot start a ghost for the original course.
    Session.Ghost.Start=Session.Ghost.End;Session.Ghost.Active=false;Session.Ghost.Running=false;
    Path=MoveTemp(P);UpLane.Empty();DownLane.Empty();PrepareLanes();
    Metres=J*2.;Speed=0.;bReturning=false;Session.NextLap();Session.Progress.Last=Metres;
    SpainCenter=INDEX_NONE;SpainLoaded.Init(INDEX_NONE,DrivAxarquia::Slots);
    UpdateGrade();bPausedRide=false;PackTravel.Reset();
    return true;
}
