// Place de l'Etoile. Two orthogonal *open* barrel vaults between four piers.
// Sections in m following the CMN / IREM de Nantes architectural elevations.
static void Etoile(Gfx& G,V O){
    const V N=Axis(.455),X=ScreenRight(N);
    const C Wall=Tone(0xd9c9ae),Relief=Tone(0xa79883);
    Shaft(G,O-Up*3.1,O+Up*.03,39.,39.,Tone(0xbab1a2),39,true);
    for(int S:{-1,1})for(int U:{-1,1}){
        V P=O+X*(S*14.86)+N*(U*7.66);
        G.Box(P+Up*10.6,X*7.55,N*3.44,Up*11.3,Wall);
        G.Box(P+Up*.88,X*7.91,N*3.89,Up*.97,Relief);
        for(double Z:{2.13,14.4,19.95,21.6})
            G.Box(P+Up*Z,X*7.81,N*3.72,Up*.178,CreamFR);
        V Front=P+N*(U*3.52);
        // Groups of figures over the plinth, shields over the side arches.
        G.Box(Front+Up*8.3,X*4.96,N*.23,Up*5.36,Relief);
        G.Box(Front+Up*17.2,X*5.28,N*.14,Up*1.96,Relief);
        for(int J=-3;J<=3;++J){
            V Q=Front+N*(U*.76)+X*(J*1.26);
            V H=Q+X*(.25*U)+Up*(12.7-.63*FMath::Abs(J));
            Shaft(G,Q+Up*3.2,H,1.32,.56,Wall,5,true);
            Shaft(G,H,H+Up*1.24,.46,.41,CreamFR,5,true);
            Shaft(G,H-Up*1.46,H+X*(J*.77)+Up*.71,.48,.21,Wall,6);
            G.Box(Q+Up*17.3,X*.39,N*.49,Up*1.74,Wall);
        }
    }
    auto Vault=[&](V A,V B,V Mid,double Depth,double R,double Bottom,double Ceiling){
        for(int J=0;J<20;++J){
            auto Rim=[&](int I){double T=UE_PI*I/20.;return Mid+A*(R*std::cos(T))+Up*(Bottom+R*std::sin(T));};
            V L=Rim(J),H=Rim(J+1),T=L+Up*(Ceiling+O.Z-L.Z),U=H+Up*(Ceiling+O.Z-H.Z);
            G.Quad(L-B*Depth,L+B*Depth,H+B*Depth,H-B*Depth,-Up,Relief,Wall);
            for(int S:{1,-1}){
                V D=B*(Depth*S);
                G.Quad(L+D,H+D,U+D,T+D,D,Wall,CreamFR);
                Beam(G,L+D,H+D,R*.043,CreamFR);
                if(J%2==0)Beam(G,L+D+Up*.56,L+D+Up*1.49,R*.053,Relief);
            }
        }
    };
    Vault(X,N,O,11.1,7.31,21.88,30.2);
    for(int S:{-1,1}){
        Vault(N,X,O+X*(S*14.86),7.55,4.22,14.46,21.88);
        G.Box(O+X*(14.86*S)+Up*26.04,X*7.55,N*11.1,Up*4.16,Wall);
    }
    G.Box(O+Up*39.36,X*22.41,N*11.11,Up*9.2,Wall);
    for(double H:{30.2,35.6,39.81,41.,48.7,49.35})
        G.Box(O+Up*H,X*(H>39.?23.4:22.85),N*(H>39.?12.10:11.56),Up*.22,CreamFR);
    for(int K=0;K<4;++K){
        V U=K<2?N:X;U*=K%2?-1.:1.;
        V R=ScreenRight(U),P=O+U*(K<2?11.18:22.48);
        for(int J=-20;J<=20;++J){
            if(K>1 && FMath::Abs(J)>9)continue;
            G.Box(P+R*(J*1.07)+Up*37.53,R*.35,U*.31,Up*1.47,Relief);
            if(J%2==0)G.Box(P+R*(J*1.07)+Up*44.61,R*.78,U*.33,Up*2.45,CreamFR);
        }
    }
}
static void Eiffel(Gfx& G,V O){
    V X=Axis(.67),Y=ScreenRight(X);
    const C Iron=Tone(0x816046);
    constexpr double Z[]={0.,28.,57.,89.,116.,152.,205.,264.,277.,300.};
    constexpr double W[]={54.,41.,28.,20.,14.3,10.8,8.12,5.57,5.19,4.};
    for(int S:{-1,1})for(int K:{-1,1})for(int J=1;J<10;++J){
        V D=X*S+Y*K;
        V P=O+D*W[J-1]+Up*Z[J-1],Q=O+D*W[J]+Up*Z[J];
        double R=J<3?6.5:J<5?4.2:1.21;
        for(int L:{-1,1})for(int M:{-1,1}){
            V D1=X*(L*R)+Y*(M*R);
            Beam(G,P+D1,Q+D1,R*.124,Iron);
            Beam(G,P+D1,Q+D1-Y*(M*R*2.),R*.071,Iron);
            Beam(G,P+D1,Q+D1-X*(L*R*2.),R*.071,Iron);
        }
        if(J>=5){
            V E=O+(X*S-Y*K)*W[J-1]+Up*Z[J-1];
            V F=O+(Y*K-X*S)*W[J-1]+Up*Z[J-1];
            Beam(G,Q,E,.39,Iron);Beam(G,Q,F,.39,Iron);
        }
    }
    for(int J:{2,4,8}){
        double R=W[J]+(J==2?7.5:5.);
        V B=O+Up*Z[J];
        G.Box(B,X*R,Y*R,Up*2.58,Iron);
        G.Box(B+Up*.8,X*(R+.15),Y*(R+.15),Up*.62,Slate);
    }
    for(int K=0;K<4;++K){
        V D=K<2?X:Y;D*=K%2?1.:-1.;
        V A=ScreenRight(D);
        auto Pt=[&](int J){double W0=J*.125;return O+A*(W0*42.)+D*(31.+W0*W0*14.)+Up*(51.-W0*W0*29.);};
        for(int J=-8;J<8;++J){
            Beam(G,Pt(J),Pt(J+1),1.3,Iron);
            Beam(G,Pt(J),O+D*32.+A*(J*3.94)+Up*55.,.364,Iron);
        }
    }
    Shaft(G,O+Up*296.,O+Up*307.,5.4,1.46,Iron,8,true);
    Shaft(G,O+Up*307.,O+Up*330.,.75,.26,Slate,6,true);
}
static void Basilique(Gfx& G,V P){
    V N=Axis(1.55),R=ScreenRight(N);
    auto Dome=[&](V O,double Radius,double H){
        const V B=O+Up*H;
        Shaft(G,O-Up*8.,B,Radius,Radius,Snow,16);
        for(int J=0;J<16;++J){
            V A=Axis(J*UE_TWO_PI/16.);
            V Q=B+A*(Radius*1.013)-Up*(Radius*1.03);
            Arch(G,Q,A,ScreenRight(A),Radius*.093,Radius*.81,Slate);
        }
        Shaft(G,B,B+Up*(Radius*.11),Radius*1.11,Radius*1.1,CreamFR,16);
        constexpr double Heights[]={.11,.49,.85,1.19,1.48,1.60};
        constexpr double Radii[]={1.,.97,.89,.72,.46,.21};
        for(int J=0;J<5;++J)
            Shaft(G,B+Up*(Heights[J]*Radius),B+Up*(Heights[J+1]*Radius),Radii[J]*Radius,Radii[J+1]*Radius,Snow,16);
        V Top=B+Up*(Radius*1.60);
        Shaft(G,Top,Top+Up*(.42*Radius),.214*Radius,.163*Radius,Snow,10,true);
        Shaft(G,Top+Up*(.42*Radius),Top+Up*(.59*Radius),.2*Radius,.02*Radius,Snow,10);
        Beam(G,Top+Up*(Radius*.5),Top+Up*(Radius*.84),.11,BronzeFR);
        Beam(G,Top+Up*(Radius*.74)-R*(Radius*.09),Top+Up*(Radius*.74)+R*(Radius*.09),.10,BronzeFR);
    };
    G.Box(P+Up*9.74,N*27.,R*20.,Up*15.46,Snow);
    Dome(P,13.7,46.);
    for(int K:{-1,1})for(int S:{-1,1})Dome(P+N*(K*19.5)+R*(S*15.),6.05,29.);
    Dome(P-N*33.,7.7,58.);
    V Front=P+N*27.1;
    G.Tri(Front-R*15.+Up*25.,Front+R*15.+Up*25.,Front+Up*39.,Snow,N);
    for(int I=-1;I<=1;++I){
        V O=Front+R*(8.18*I);
        Arch(G,O,N,R,3.01,11.,Ink);Arch(G,O+Up*14.,N,R,2.73,8.64,Glass);
        for(int J:{-1,1})Shaft(G,O+R*(J*3.24),O+R*(J*3.24)+Up*13.,.64,.61,CreamFR,10,true);
    }
}
static void Temple(Gfx& G,V P,V N,bool Auguste){
    V R=ScreenRight(N);
    if(Auguste){
        C Stone=Tone(0xd7bb95);
        G.Box(P+Up*5.,N*16.8,R*16.8,Up*8.,Stone);
        G.Box(P+Up*12.95,N*17.4,R*17.4,Up*.67,CreamFR);
        Shaft(G,P+Up*13.,P+Up*28.,10.7,9.6,Stone,20,true);
        for(int J=0;J<12;++J){
            V D=Axis(-.45+J*.25);
            V B=P+D*12.06+Up*13.;
            Shaft(G,B,B+Up*12.8,.83,.64,Snow,9);
            Shaft(G,B+Up*12.8,B+Up*13.48,1.,1.,CreamFR,9,true);
            V E=P+Axis(-.2+J*.25)*12.06+Up*26.72;
            Beam(G,B+Up*13.72,E,.91,Stone);
        }
        Shaft(G,P+Up*28.,P+Up*33.7,9.8,3.7,Stone,12,true);return;
    }
    for(int I=0;I<10;++I)G.Box(P+Up*(.24*I-1.5),R*(24.-.29*I),N*(46.-.37*I),Up*1.57,Sand);
    G.Box(P+Up*13.,R*13.5,N*31.,Up*12.,CreamFR);
    for(int S:{-1,1}){
        for(int K=0;K<18;++K){
            V O=P+N*(4.52*K-38.42)+R*(S*18.46);
            Shaft(G,O+Up*2.,O+Up*25.,1.32,.98,Sand,10);
            Shaft(G,O+Up*25.,O+Up*26.,1.79,1.57,CreamFR,8);
        }
        for(int K=1;K<7;++K){
            V O=P+R*((K-3.5)*5.27)+N*(S*38.42);
            Shaft(G,O+Up*2.,O+Up*25.,1.32,.98,Sand,10);
            Shaft(G,O+Up*25.,O+Up*26.,1.79,1.57,CreamFR,8);
        }
        V O=P+N*(S*41.)+Up*29.;
        G.Tri(O-R*21.,O+R*21.,O+Up*9.,Sand,N*S);
        for(int K:{-1,1})Beam(G,O+R*(K*21.),O+Up*9.,.63,CreamFR);
    }
    G.Box(P+Up*27.6,N*41.,R*21.,Up*1.75,CreamFR);
    for(int S:{-1,1})G.Quad(P+R*(S*21.)+Up*29.-N*41.,P+R*(S*21.)+Up*29.+N*41.,P+Up*38.+N*41.,P+Up*38.-N*41.,Up,Slate,ZincFR);
}
static void Pyramid(Gfx& G,V O){
    for(int S:{-1,1})for(int K:{-1,1}){
        V N=Axis(.2+(S+1)*.785398+(K==1?UE_PI:0.)),X=ScreenRight(N);
        V A=O+N*17.7+X*17.7,B=O+N*17.7-X*17.7,Top=O+Up*21.6;
        G.Tri(A,B,Top,Tone(0x77adba),N);
        for(int I=0;I<14;++I){
            V Q=FMath::Lerp(A,B,I/14.);
            Beam(G,Q,FMath::Lerp(Top,B,I/14.),.066,Steel);
            Beam(G,Q,FMath::Lerp(A,Top,I/14.),.066,Steel);
        }
    }
}
static void ParisScene(Gfx& G,V Eye){
    auto GPS=[](double Lon,double Lat,double Z){return V((Lon-2.33)*73340.,(48.87-Lat)*111210.,Z);};
    V Arc=GPS(2.29503,48.87379,58.),Tower=GPS(2.29449,48.85827,34.),Church=GPS(2.34303,48.88670,127.);
    V PyramidO=GPS(2.33586,48.86101,33.),Obelisk=GPS(2.32113,48.86563,33.),Madeleine=GPS(2.32454,48.87004,33.9);
    if((Arc-Eye).SizeSquared2D()<2600.*2600.)Etoile(G,Arc);
    if((Tower-Eye).SizeSquared2D()<4700.*4700.)Eiffel(G,Tower);
    if((Church-Eye).SizeSquared2D()<3900.*3900.)Basilique(G,Church);
    if((PyramidO-Eye).SizeSquared2D()<1700.*1700.)Pyramid(G,PyramidO);
    if((Madeleine-Eye).SizeSquared2D()<1300.*1300.)Temple(G,Madeleine,Axis(2.03),false);
    if((Obelisk-Eye).SizeSquared2D()<1900.*1900.){
        V X=Axis(.456),Y=ScreenRight(X);
        G.Box(Obelisk+Up*1.22,X*2.4,Y*2.4,Up*2.61,Tone(0xa78767));
        Shaft(G,Obelisk+Up*3.8,Obelisk+Up*25.8,1.85,1.46,Tone(0xe3bf92),4,true);
        Shaft(G,Obelisk+Up*25.8,Obelisk+Up*28.6,1.48,.01,Tone(0xf6c455),4,true);
    }
    // Seine through the centre. Keep water below quays and the bridge deck.
    const V Mid[]={GPS(2.283,48.846,27.),GPS(2.2915,48.86,27.),GPS(2.3005,48.863,27.),GPS(2.312,48.8637,27.),
        GPS(2.3202,48.863,27.),GPS(2.3284,48.8593,27.),GPS(2.3363,48.8563,27.),GPS(2.347,48.854,27.)};
    for(int J=1;J<8;++J){
        V A=Mid[J-1],B=Mid[J],Y=ScreenRight(B-A)*69.;
        G.Quad(A+Y,A-Y,B-Y,B+Y,Up,Tone(0x538597),Tone(0x345e71));
        if((Eye-B).SizeSquared2D()<1800.*1800.){
            V Q=(A+B)*.5,F=(B-A).GetSafeNormal();
            G.Box(Q+Up*.75,F*19.,Y*.065,Up*1.13,Slate);
            G.Box(Q+Up*2.,F*14.,Y*.052,Up*1.17,Snow);
            G.Box(Q+Up*2.33,F*14.02,Y*.053,Up*.52,Glass);
        }
    }
}
