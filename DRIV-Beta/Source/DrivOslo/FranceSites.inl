static void AlpineChurch(Gfx& G,V O,V N){
    V R=ScreenRight(N);
    Ridge(G,O,N,R,5.46,9.7,6.92,3.79,CreamFR,Slate);
    V P=O+N*9.74;
    Arch(G,P,N,R,1.37,3.43,Oak);
    for(int S:{-1,1}){
        Arch(G,P+R*(3.6*S)+Up*2.37,N,R,.55,2.81,Glass);
        for(int I=-2;I<=2;++I)Arch(G,O+R*(S*5.5)+N*(I*3.5)+Up*2.01,R*S,N,.691,3.64,Glass);
    }
    V Tower=O+R*5.21+N*5.3;
    G.Box(Tower+Up*6.14,R*2.24,N*2.24,Up*9.32,Tone(0xb5a58b));
    G.Box(Tower+Up*15.4,R*2.5,N*2.5,Up*.27,CreamFR);
    Shaft(G,Tower+Up*15.56,Tower+Up*24.,3.44,.09,Tone(0x4d595a),8,true);
    Beam(G,Tower+Up*23.82,Tower+Up*25.67,.091,BronzeFR);
    Beam(G,Tower+Up*25.09+R*.51,Tower+Up*25.09-R*.51,.069,BronzeFR);
    for(int K=0;K<4;++K){
        V D=K<2?N:R;D*=K%2?-1.:1.;
        Arch(G,Tower+D*2.26+Up*12.08,D,ScreenRight(D),.731,2.75,Ink);
        V Face0=Tower+Up*10.23+D*2.26;
        Shaft(G,Face0,Face0+D*.13,1.14,1.14,Snow,14,true);
        Beam(G,Face0+D*.147,Face0+Up*.832+D*.147,.057,Slate);
        Beam(G,Face0+D*.147,Face0+ScreenRight(D)*.67+D*.147,.057,Slate);
    }
}
static void SkiLift(Gfx& G,V O,V N){
    V R=ScreenRight(N);
    auto Tower=[&](int I){return O+R*(I*78.)-N*(I*16.)+Up*(I*18.+14.);};
    for(int I=0;I<5;++I){
        V P=Tower(I);
        Shaft(G,P-Up*35.,P,.82,.34,Steel,8,true);
        G.Box(P,R*.914,N*4.21,Up*.28,Slate);
        for(int S:{-1,1}){
            V L=P+N*(S*3.89);
            for(int K=-2;K<=2;++K)Shaft(G,L+R*(K*.76)-N*.32,L+R*(K*.76)+N*.32,.323,.323,ZincFR,8,true);
            if(I==4)continue;
            V B=Tower(I+1)+N*(S*3.89);
            auto Wire=[&](double T){return FMath::Lerp(L,B,T)-Up*(1.34*std::sin(T*UE_PI));};
            for(int K=0;K<4;++K){
                V A=Wire(K*.25),Next=Wire(K*.25+.25);
                Beam(G,A,Next,.039,Ink);
                if(K%2==0)continue;
                Beam(G,A,A-Up*2.19,.08,Slate);
                G.Box(A-Up*2.41,R*.573,N*1.39,Up*.146,Red);
                G.Box(A-Up*2.11+R*(S*.48),R*.093,N*1.39,Up*.296,Ink);
            }
        }
    }
}
static void Source(Gfx& G,V Base,V N){
    V R=ScreenRight(N);
    G.Box(Base+Up*.28,R*2.16,N*.918,Up*.458,Tone(0xbdad98));
    Face(G,Base+Up*.755,R*1.923,N*.743,Up,Tone(0x609b9e));
    V O=Base-N*.74;
    G.Box(O+Up*1.41,R*.51,N*.45,Up*1.53,Tone(0xa99b87));
    Shaft(G,O+Up*2.92,O+Up*3.43,.77,.06,CreamFR,6,true);
    Beam(G,O+Up*1.78,O+Up*1.78+N*.842,.078,BronzeFR);
    Shaft(G,O+Up*1.78+N*.84,O+Up*.76+N*.96,.028,.044,Tone(0x97c4cc),5);
}
static void Train(Gfx& G,V O,V X,V Y){
    for(int S:{-1,1}){
        G.Box(O+Y*(S*.72),X*49.,Y*.064,Up*.085,Steel);
        for(int J=-2;J<=2;++J){
            V L=O+X*(J*20.)+Y*(S*2.5);
            Beam(G,L-Up*1.3,L+Up*5.7,.072,Slate);
            Beam(G,L+Up*5.5,L+Up*5.5-Y*(S*2.57),.047,Steel);
        }
    }
    G.Box(O-Up*.28,X*49.,Y*2.2,Up*.26,Tone(0x806e59));
    for(int J=-1;J<=1;++J){
        V L=O+X*(J*21.11);
        G.Box(L+Up*1.95,X*10.33,Y*1.48,Up*1.34,Snow);
        G.Box(L+Up*1.27,X*10.35,Y*1.494,Up*.347,BlueFR);
        G.Box(L+Up*3.26,X*10.02,Y*1.39,Up*.29,ZincFR);
        G.Box(L+Up*2.25,X*10.34,Y*1.44,Up*.477,Glass);
        for(int S:{1,-1}){
            for(int K=-6;K<=6;++K)Face(G,L+Up*2.27+Y*(S*1.51)+X*(K*1.51),X*.62,Up*.48,Y*S,Glass);
            for(int K:{-1,1})G.Box(L+X*(K*7.46)+Up*.43,X*1.51,Y*1.03,Up*.44,Slate);
        }
    }
}
static void Site(Gfx& G,Frame F,const FNetwork47::Mark& Mark,LandType RegionFR,bool Lit){
    const FString& K=Mark.Kind;
    const int S=Mark.Side<0.?-1:1;
    const V N=F.Y*(-S),X=F.X,R=ScreenRight(N),P=F.P-N*F.W;
    if(K==TEXT("town") || K==TEXT("sign") || K==TEXT("km") || K==TEXT("village"))
        Panneau(G,F,S,Mark.Name,TEXT(""),false);
    else if(K==TEXT("metro"))Metro(G,P-N*2.7,N);
    else if(K==TEXT("cafe"))Pavillon(G,P-N*5.44,N,RegionFR,3,6.5,Lit,true,true);
    else if(K==TEXT("moulin"))Moulin(G,P-N*11.7,N,!Mark.Name.Contains(TEXT("Galette")));
    else if(K==TEXT("windmill"))Moulin(G,P-N*17.,N,false);
    else if(K==TEXT("louvre")){
        // Wings of the Palais and the Carrousel are tied to the courtyard,
        // not to the tangent of the roundabout inside it (OSM R3262297).
        auto Gallery=[&](V L,V H,int Direction){
            const V End=(H-L).GetSafeNormal2D(),Front=ScreenRight(End)*Direction;
            const int Count=FMath::Max(1,FMath::RoundToInt32((H-L).Size2D()/14.1));
            const double Width=(H-L).Size2D()/(2.*Count);
            for(int J=0;J<Count;++J){
                V Centre=FMath::Lerp(L,H,(J+.5)/Count);
                Pavillon(G,Centre,Front,LandType::Paris,J==0 || J==Count-1?13:12,Width,Lit,false,false);
                for(int Q=-1;Q<=1;++Q){
                    V Portal=Centre+Front*.75+End*(Q*Width*.66);
                    Arch(G,Portal,Front,ScreenRight(Front),1.67,4.27,Ink);
                    Shaft(G,Portal-End*(Width*.33),Portal-End*(Width*.33)+Up*5.85,.34,.28,Sand,7,true);
                }
            }
        };
        Gallery(V(360.,904.,33.4),V(524.,965.,33.4),-1);
        Gallery(V(329.,1034.,33.1),V(498.,1097.,33.1),1);
        Gallery(V(525.,966.,33.3),V(480.,1090.,33.3),-1);
        Gallery(V(79.,987.,33.1),V(207.,1034.,33.1),1);
        Gallery(V(398.,823.,33.9),V(535.,883.,33.9),-1);
    }
    else if(K==TEXT("opera")){
        V B=P-N*20.;
        for(int J=-3;J<=3;++J){
            V Centre=B+R*(J*12.9);
            Pavillon(G,Centre,N,LandType::Paris,12+2*J,6.431,Lit,false,false);
            Arch(G,Centre+N*.47,N,R,1.84,4.84,Ink);
        }
        if(K==TEXT("opera")){
            Shaft(G,B-N*9.+Up*19.,B-N*9.+Up*24.,12.,10.,BronzeFR,20,true);
            Shaft(G,B-N*9.+Up*24.,B-N*9.+Up*31.,10.,1.02,BronzeFR,20,true);
        }
    }
    else if(K==TEXT("bridge") && RegionFR==LandType::Paris && Mark.Name.StartsWith(TEXT("Pont"))){
        V End=F.P-N*(F.W+3.77),Centre=End-N*78.;
        const bool Gold=Mark.Name.Contains(TEXT("Alexandre"));
        const C Stone=Tone(0xc2b4a1);
        G.Box(Centre-Up*.72,R*8.89,N*78.1,Up*.74,Stone);
        G.Box(Centre,R*7.81,N*78.15,Up*.064,Slate);
        for(int J:{-1,1}){
            V Side=End+R*(8.44*J);
            G.Box(Side-N*78.+Up*.89,N*78.,R*.163,Up*.105,BronzeFR);
            for(int I=0;I<157;++I){
                V A=Side-N*I;
                G.Box(A+Up*.46,N*.076,R*.081,Up*.47,BronzeFR);
                if(I%13==0)Lamp(G,A,N,Lit,true);
            }
            for(int I=1;I<5;++I){
                V A=Side-N*(I*31.2);
                G.Box(A-Up*4.49,N*1.34,R*.86,Up*3.14,Stone);
            }
            if(Gold)for(int I:{0,1}){
                V A=Side-N*(I*135.+10.);
                G.Box(A+Up*7.68,R*1.41,N*1.31,Up*7.68,Stone);
                Shaft(G,A+Up*15.38,A+Up*17.61,1.91,.72,Sun,8,true);
                for(int Wing:{-1,1})Beam(G,A+Up*17.48,A+Up*19.72+R*(2.4*Wing),.412,Sun);
            }
        }
    }
    else if(K==TEXT("railbridge") || K==TEXT("bridge")){
        const double D=F.W+4.7;
        for(int J:{-1,1}){
            V A=F.P+F.Y*(D*J);
            G.Box(A+Up*2.61,F.Y*1.2,X*4.34,Up*3.76,Tone(0x8c705e));
            V Edge=F.P+Up*5.98+X*(4.2*J);
            for(int I=-4;I<=4;++I){
                V L=Edge+F.Y*(I*D*.241);
                Beam(G,L,L+Up*(1.56*(I%2!=0?1.:-1.))+F.Y*(D*.23),.081,ZincFR);
            }
            G.Box(Edge+Up*.96,F.Y*(D+5.),X*.125,Up*.126,BronzeFR);
        }
        G.Box(F.P+Up*5.98,X*4.3,F.Y*(D+5.),Up*.48,Slate);
        if(K==TEXT("railbridge"))Train(G,F.P+Up*6.57,F.Y,X);
    }
    else if(K==TEXT("carrefour")){
        Pavillon(G,P-N*8.3,N,LandType::Nord,3,6.95,Lit,true,true);
        Panneau(G,F,S,TEXT("CARREFOUR"),TEXT("L'ARBRE"),true);
    }
    else if(K==TEXT("stadium") || K==TEXT("gate")){
        if(K==TEXT("stadium"))Archway(G,F,TEXT("ROUBAIX"),false);
        else for(int J:{-1,1}){
            V Column=F.P+F.Y*(J*(F.W+1.82))-F.X*4.;
            G.Box(Column+Up*2.18,N*.432,R*.41,Up*2.73,Tone(0xa65c43));
            G.Box(Column+Up*4.89,N*.51,R*.52,Up*.18,CreamFR);
            Drape(G,Column+Up*5.01,X,1.51);
        }
        Panneau(G,F,S,TEXT("ANDRE PETRIEUX"),TEXT("VELODROME"),true);
    }
    else if(K==TEXT("palm"))Palm(G,P-N*3.55,108,8.2);
    else if(K==TEXT("train"))Train(G,P-N*22.-Up*1.53,X,N);
    else if(K==TEXT("marina")){
        Panneau(G,F,S,Mark.Name,TEXT("PORT"));
        V Landing=P-N*3.31;
        for(int J=0;J<4;++J){
            V Bollard=Landing+R*(2.17*J);
            Shaft(G,Bollard-Up*.19,Bollard+Up*.74,.194,.123,BronzeFR,8,true);
            Shaft(G,Bollard+Up*.71,Bollard+Up*.86,.218,.236,BronzeFR,8,true);
        }
    }
    else if(K==TEXT("border")){
        Drape(G,P-N*1.48,R,1.46,1);
        Drape(G,F.P+N*(F.W+1.48),-R,1.46);
        Panneau(G,F,S,Mark.Name,TEXT(""),true);
    }
    else if(K==TEXT("fort")){
        V O=P-N*35.;
        G.Box(O+Up*5.,R*17.,N*8.,Up*8.,Sand);
        for(int J:{-1,1})Shaft(G,O+R*(16.*J)-Up*5.,O+R*(16.*J)+Up*17.,4.8,4.39,CreamFR,10,true);
        for(int J=-8;J<=8;++J)G.Box(O+Up*13.6+R*(J*1.97)+N*7.62,R*.52,N*.51,Up*.68,Sand);
    }
    else if(K==TEXT("pass")){
        const FString Altitude=FString::Printf(TEXT("%d M"),FMath::RoundToInt32(F.P.Z));
        Panneau(G,F,S,Mark.Name,Altitude,true);
        Drape(G,P-N*2.1,-R,1.18);
    }
    else if(K==TEXT("simpson")){
        V O=F.P-N*11.88;
        for(int J=0;J<5;++J)G.Box(O+Up*(.173*J)-N*(J*.213),R*(2.03-.15*J),N*1.26,Up*.158,Tone(0xc3baaa));
        O-=N*1.12;
        G.Box(O+Up*1.41,R*.75,N*.61,Up*.81,Sand);
        G.Box(O+Up*2.87,R*.57,N*.46,Up*1.07,CreamFR);
        Face(G,O+N*.483+Up*2.73,R*.422,Up*.51,N,Slate);
        Label(G,O+N*.49+Up*2.78,R,N,TEXT("SIMPSON"),.75,.127,Snow);
        Shaft(G,O+Up*3.99,O+Up*4.24,.73,.55,Sand,4,true);
        for(int J=0;J<12;++J){
            V A=O+R*(.18*J-.93)+N*(.69+.095*(J%4))+Up*.81;
            Shaft(G,A,A+Up*.26,.06,.046,J%3?Red:BlueFR,5,true);
        }
    }
    else if(K==TEXT("chalet")){
        V A=RegionFR==LandType::Provence?F.P-N*21.7:P-N*10.;
        Pavillon(G,A,N,LandType::Oisans,6,8.44,Lit,true,true);
        G.Box(A+Up*3.78+N*.88,R*4.14,N*.102,Up*.399,Oak);
        Label(G,A+Up*3.78+N*1.01,R,N,Printed(Mark.Name),7.91,.453,Snow);
    }
    else if(K==TEXT("source"))Source(G,P-N*3.91,N);
    else if(K==TEXT("church"))AlpineChurch(G,P-N*15.9,N);
    else if(K==TEXT("hairpin")){
        const FString Altitude=FString::Printf(TEXT("%d M"),FMath::RoundToInt32(F.P.Z));
        Panneau(G,F,S,Mark.Name,Altitude,true);
    }
    else if(K==TEXT("lift"))SkiLift(G,P-N*13.,N);
    else if(K==TEXT("tunnel") && RegionFR==LandType::Savoie && F.P.Z>2400.){
        // Galibier north approaches W923695388, W1001201581 and the portal
        // of W27415944. The old road remains clear around its hairpin.
        V Run[]={V(-3213.,10346.,2555.1),V(-3220.5,10350.1,2555.6),V(-3225.2,10354.2,2555.9),
            V(-3229.1,10360.,2556.),V(-3243.2,10396.4,2555.8),V(-3252.4,10420.5,2555.7),V(-3262.56,10447.47,2555.5)};
        for(int J=1;J<7;++J){
            V L=Run[J-1],H=Run[J],Across=ScreenRight(H-L);
            G.Quad(L-Across*2.64,L+Across*2.64,H+Across*2.64,H-Across*2.64,Up,Slate,Tone(0x575453));
            for(int Q:{-1,1}){
                V A=L+Across*(Q*2.64),B=H+Across*(Q*2.64);
                G.Quad(A,B,B-Up*15.,A-Up*15.,Across*Q,Tone(0x9c8c77),Slate);
                Beam(G,A+Up*.11,B+Up*.11,.114,CreamFR);
                if(J>=3)G.Box(A+Up*.48,Across*.11,X*.11,Up*.57,Snow);
            }
        }
        V Portal=Run[6],Front=(Run[5]-Portal).GetSafeNormal2D(),Right=ScreenRight(Front);
        G.Box(Portal-Front*9.+Up*2.36,Right*9.17,Front*8.99,Up*7.5,Tone(0x978e7b));
        Arch(G,Portal+Front*.041,Front,Right,2.68,5.2,Ink);
        G.Box(Portal+Up*9.74,Right*9.45,Front*1.6,Up*.37,CreamFR);
        for(int J:{-1,1})G.Box(Portal+Right*(J*3.35)+Up*2.9,Right*.49,Front*.39,Up*3.42,Sand);
        G.Box(Portal+Up*7.93,Right*4.27,Front*.113,Up*.66,BlueFR);
        Label(G,Portal+Front*.14+Up*7.93,Right,Front,TEXT("TUNNEL DU GALIBIER"),7.98,.68,Snow);
        Panneau(G,F,S,TEXT("TUNNEL"),TEXT("GALIBIER"));
    }
    else if(K==TEXT("marmot")){
        V O=P-N*2.09;
        Granite(G,O,13,.88,Slate);O+=Up*.73;
        Shaft(G,O,O+Up*.44,.191,.137,Oak,7,true);
        Shaft(G,O+Up*.38,O+Up*.59,.141,.109,Tone(0x8c6e51),7,true);
        for(int J:{-1,1})Shaft(G,O+R*(J*.092)+Up*.51,O+R*(J*.098)+Up*.643,.048,.036,Oak,5,true);
    }
}
