// Distant scenery belongs to the map, never to the lap. Coarse rings at
// the skyline use linear stitching to the next coarser height sample.
static void Observatory(Gfx& G,V O){
    V R=Axis(.22),N=ScreenRight(R);
    C White=Tone(0xf1ebe0);
    G.Box(O+Up*4.7,R*17.,N*11.,Up*9.22,White);
    G.Box(O+Up*14.09,R*17.28,N*11.36,Up*.47,Steel);
    for(int S:{-1,1})for(int L=0;L<3;++L){
        V A=O+Up*(3.63+L*3.94)+N*(11.073*S);
        for(int I=0;I<11;I++)Face(G,A+R*(2.89*(I-5)),R*.907,Up*.932,N*S,Glass);
        V B=O+Up*(3.63+L*3.94)+R*(17.073*S);
        for(int I=-3;I<=3;I++)Face(G,B+N*(2.73*I),N*.771,Up*.932,R*S,Glass);
    }
    V T=O+N*1.8+R*4.5;
    G.Box(T+Up*24.,R*4.3,N*4.4,Up*11.8,White);
    for(int S:{-1,1})for(int K=0;K<4;K++){
        Face(G,T+N*(S*4.43)+Up*(18.+K*4.3),R*.71,Up*1.16,N*S,Glass);
        Face(G,T+R*(S*4.32)+Up*(18.+K*4.3),N*.71,Up*1.16,R*S,Glass);
    }
    for(int J=0;J<3;++J){
        V P=T+Up*(30.87+3.15*J);
        G.Box(P,R*5.09,N*5.13,Up*.22,ZincFR);
        G.Box(P+Up*1.29,R*4.36,N*4.48,Up*1.08,J==1?Glass:Snow);
    }
    for(int K=0;K<9;++K){
        V Base=T+Up*(39.+K*3.91);
        Shaft(G,Base,Base+Up*3.93,1.95-K*.136,1.814-K*.136,K%2?White:Red,12,true);
    }
    Shaft(G,T+Up*74.,T+Up*80.,.123,.07,Red,6,true);
    for(int K=0;K<4;++K){
        V P=O+R*(K*4.22-12.)+Up*14.4;
        Shaft(G,P,P+Up*2.31,.086,.068,Slate);
        V D=Axis(K*.68);
        Shaft(G,P+Up*2.14,P+Up*2.61+D,.16,1.22,Snow,10,true);
    }
}
static void Yachts(Gfx& G,V P,V X,int Count){
    V B=ScreenRight(X);
    G.Box(P+Up*.33,X*(Count*4.),B*1.44,Up*.36,Tone(0xac947c));
    for(int J=0;J<Count;J++){
        V O=P+X*((J+.5-Count*.5)*8.)+B*(11.+J%3);
        double L=9.6+J%6;
        if(J%3==0){
            G.Box(O+Up*.42,B*(L*.5),X*2.35,Up*1.01,Snow);
            G.Box(O+Up*1.87,B*(L*.399),X*2.16,Up*.86,CreamFR);
            G.Box(O+Up*2.06,B*(L*.402),X*2.18,Up*.32,Glass);
            G.Box(O+Up*2.96,B*(L*.296),X*1.89,Up*.18,Snow);
            Shaft(G,O+Up*3.16,O+Up*5.,.11,.074,Steel);
            for(int S:{-1,1}){
                V Tip=O+B*(.72*L)+Up*1.49;
                G.Tri(O+B*(.5*L)+Up*1.46+X*(2.35*S),Tip,O+B*(.5*L)-Up*.68+X*(S*2.35),Snow,X*S);
                G.Tri(O+B*(.5*L)+Up*1.46+X*(2.35*S),Tip,O+B*(.5*L)+Up*1.46,Snow,Up);
            }
        }else Boat(G,O,B,L,false);
    }
}
static void CoastScene(Gfx& G,V Eye){
    auto GPS=[](double Lon,double Lat,double Z){return V((Lon-7.37)*80546.,(43.75-Lat)*111108.,Z);};
    V T=GPS(7.401785,43.744751,480.);
    if((T-Eye).SizeSquared2D()<5500.*5500.)Temple(G,T,Axis(1.1),true);
    V Port[]={GPS(7.2847,43.6939,.19),GPS(7.335,43.706,.19),GPS(7.4271,43.7348,.19),GPS(7.5126,43.776,.19)};
    for(int K=0;K<4;++K){
        if((Port[K]-Eye).SizeSquared2D()>3900.*3900.)continue;
        V X=Axis(.17+.39*K),D=ScreenRight(X);
        for(int I=-2;I<=2;++I)Yachts(G,Port[K]+D*(I*34.),X,K==2?18:10);
    }
    const V Eze=GPS(7.36125,43.72809,395.);
    if((Eze-Eye).SizeSquared2D()<3600.*3600.){
        for(int K=0;K<42;++K){
            V D=Axis(K*2.4);
            V O=Eze+D*(2.3*K)-Up*(.74*K);
            Ridge(G,O,D,ScreenRight(D),5.3+K%4,6.12,8.81+K%6,2.14,K%2?Sand:CreamFR,Tone(0x9b573c));
            G.Box(O-Up*16.,D*6.,ScreenRight(D)*5.,Up*16.,Tone(0xac8b6a));
        }
        Shaft(G,Eze,Eze+Up*21.,3.4,3.4,Sand,4,true);
        Shaft(G,Eze+Up*21.,Eze+Up*29.,4.,0.,Tone(0x99543e),4,true);
    }
}
static void Panorama(FNetwork47& N,UProceduralMeshComponent* Target,V Eye,const TArray<V>& Road){
    int X0=FMath::RoundToInt(Eye.X/400.),Y0=FMath::RoundToInt(Eye.Y/400.);
    const int Key=(X0+200)+1000*(Y0+200);
    if(N.PanKey==Key)return;
    N.PanKey=Key;
    Terrain T(N);
    const LandType Area48=Area(N);
    const bool Paris=Area48==LandType::Paris,Ocean=Area48==LandType::Coast,North=Area48==LandType::Nord,Ventoux=Area48==LandType::Provence;
    const bool Urban=Paris || North;
    int Month=Season();
    Gfx G;
    double X=400.*X0,Y=400.*Y0;
    // Conditioning must be repeated after reducing the elevation grid.
    // A narrow cutting between 10 m samples otherwise disappears and the
    // interpolated hill intersects the road. Lower all four corners of
    // each mesh cell touched by the riding corridor, including switchbacks.
    constexpr int SpanFR=161;
    TArray<float> CeilingFR;
    CeilingFR.Init(12000.f,SpanFR*SpanFR);
    for(int J=0;J<Road.Num();J+=2){
        V Delta=Road[J]*.01-V(X,Y,0.);
        if(FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y))>796.)continue;
        const double Buffer=12.5+N.Half(J*2.);
        const int U=FMath::RoundToInt32(Delta.X/10.)+80,W=FMath::RoundToInt32(Delta.Y/10.)+80;
        for(int A=FMath::Max(1,U-2);A<=FMath::Min(159,U+2);++A){
            if(FMath::Abs((A-80)*10.-Delta.X)>Buffer)continue;
            for(int B=FMath::Max(1,W-2);B<=FMath::Min(159,W+2);++B){
                if(FMath::Abs((B-80)*10.-Delta.Y)>Buffer)continue;
                float& MaxH=CeilingFR[A+SpanFR*B];
                MaxH=FMath::Min(MaxH,float(Delta.Z-(Urban?2.48:1.15)));
            }
        }
    }
    auto Pt=[&](double A,double B){
        double Radius=FMath::Max(FMath::Abs(A),FMath::Abs(B));
        double Scale=Radius==800.?50.:(!Urban && Radius==4000.?200.:0.);
        double H=T.Z(A+X,Y+B);
        if(Scale>0.){
            bool Fixed=FMath::Abs(A)==Radius;
            double D=Fixed?B:A,Start=Scale*std::floor(D/Scale);
            auto Z=[&](double U){return Fixed?T.Z(A+X,U+Y):T.Z(U+X,B+Y);};
            H=FMath::Lerp(Z(Start),Z(Start+Scale),(D-Start)/Scale);
        }
        if(Radius<800.)H=FMath::Min(H,double(CeilingFR[80+int(A/10.)+SpanFR*(80+int(B/10.))]));
        if(Paris){
            // DSM tiles can contain the top of a monument. Its architectural
            // mesh, rather than an earth mound, occupies that footprint.
            const double DA=FMath::Square(X+A+2564.70)+FMath::Square(Y+B+421.49);
            const double DE=FMath::Square(X+A+2604.50)+FMath::Square(Y+B-1304.50);
            const double DC=FMath::Square(X+A-955.62)+FMath::Square(Y+B+1857.21);
            if(DA<77.*77.)H=FMath::Min(H,57.63);
            if(DE<130.*130.)H=FMath::Min(H,33.88);
            if(DC<86.*86.)H=FMath::Min(H,125.84);
        }
        if(North && FMath::Square(X+A-2508.42)+FMath::Square(Y+B+19801.45)<149.*149.)H=FMath::Min(H,25.1);
        return V(X+A,Y+B,H);
    };
    auto Ring=[&](int Step,int Inner,int Outer){
        // One position, normal and tint per elevation sample. Continuous
        // lighting removes the alternating diagonal facets on distant ridges.
        const int StartIndex=G.P.Num(),Stride=1+Outer*2/Step;
        for(int I=-Outer;I<=Outer;I+=Step)for(int J=-Outer;J<=Outer;J+=Step){
            V A=Pt(I,J);
            const double H=A.Z,WidthFR=Step*.72;
            const double DHx=T.Z(A.X+WidthFR,A.Y)-T.Z(A.X-WidthFR,A.Y);
            const double DHy=T.Z(A.X,A.Y+WidthFR)-T.Z(A.X,A.Y-WidthFR);
            const double Grade=std::sqrt(DHx*DHx+DHy*DHy)/(WidthFR*2.);
            V Normal=V(-DHx,-DHy,WidthFR*2.).GetSafeNormal();
            double Noise=.29*std::sin(A.X*.051+A.Y*.036)+.53*std::cos(A.Y*.009-A.X*.012)+.18*std::sin(.116*H+.11*A.X+.17*A.Y);
            C Meadow=Tone(Month==1?0xab924e:Month==2?0xadb3a0:0x8d9f56),Forest=Tone(Month==1?0x746832:0x486b43);
            C Boulder=Tone(Ventoux?0xd2c4aa:Ocean?0xc6a583:0x7a7874);
            C Hue=Paris?Tone(0xb5af9e):North?Tone(Noise>0.?0x979a56:0x8b9c59):
                Ocean?Blend(Tone(0x829558),Tone(0x505e36),.5+Noise*.6):
                Ventoux?Blend(Forest,Meadow,.34+Noise*.39+(H<480.?.38:0.)):
                Blend(Forest,Meadow,.33+Noise*.39+(H>1810.?.51:0.));
            if(!Urban){
                double Scree=FMath::SmoothStep(.48,.96,Grade);
                if(!Ocean)Scree=FMath::Max(Scree,FMath::SmoothStep(Ventoux?1440.:2020.,Ventoux?1610.:2310.,H+Noise*98.));
                const double Strata=.087*std::sin(.128*H+.018*A.X+.023*A.Y)+.052*std::sin(A.Y*.116-A.X*.045+H*.37);
                Hue=Blend(Hue,Multiply(Boulder,1.+Strata),Scree);
                if(!Ocean && !Ventoux && Grade<1.34)
                    Hue=Blend(Hue,Tone(0xdddfe1),FMath::SmoothStep(Month==2?1200.:2510.,Month==2?1650.:2740.,H+Noise*112.));
            }
            Hue=Multiply(Hue,1.+.083*Noise);
            const double Air=FMath::SmoothStep(420.,8800.,(A-Eye).Size2D());
            if(!Urban)Hue=Blend(Hue,Tone(0xb1c1cf),Air*.31);
            G.Vertex(A,Normal,Hue);
        }
        for(int I=-Outer;I<Outer;I+=Step)for(int J=-Outer;J<Outer;J+=Step){
            if(I>=-Inner&&I<Inner&&J>=-Inner&&J<Inner)continue;
            const int A=StartIndex+Stride*((I+Outer)/Step)+(J+Outer)/Step;
            G.I.Append({A,A+Stride+1,A+Stride,A,A+1,A+Stride+1});
        }
    };
    Ring(10,0,800);
    Ring(50,800,Urban?2600:4000);
    if(!Urban)Ring(200,4000,10800);
    if(!Urban && U3::Get().Plants){
        // Small groups form distant wooded flanks. Skip every cell touched
        // by the current route and leave the high passes above the treeline.
        for(int I=-39;I<=39;++I)for(int J=-39;J<=39;++J){
            if(CeilingFR[80+I*2+SpanFR*(80+J*2)]<11999.)continue;
            V O=Pt(I*20.,J*20.);
            if(O.Z<73. || O.Z>(Ventoux?1490.:Ocean?680.:1940.))continue;
            const double Noise=std::sin(O.X*.014+O.Y*.027)+std::cos(O.Y*.031-O.X*.016);
            if(Noise<.76 || (O-Eye).SizeSquared2D()<112.*112.)continue;
            if(FMath::Abs(T.Z(O.X+14.,O.Y)-T.Z(O.X-14.,O.Y))>18.)continue;
            for(int K=0;K<3;++K){
                const double T0=O.X*.897+O.Y*3.47+K*2.49;
                const V P=O+Axis(T0)*(2.+K*3.);
                const double H=6.74+1.37*K+std::sin(T0)*2.;
                const V Trunk(P.X,P.Y,T.Z(P.X,P.Y));
                C Shade=Tone(Month==1 && K==1?0x956938:K==0?0x315142:K==1?0x48613d:0x3a5833);
                Shaft(G,Trunk-Up*1.8,Trunk+Up*H,H*.33,0.,Shade,5);
            }
        }
    }
    if(Ocean){
        G.Panel(V(X,Y,.14),V(17800.,0.,0.),V(0.,17800.,0.),Up,Tone(0x1b688b),Tone(0x339ba7));
        for(int I=0;I<1176;++I){
            double A=std::sin(I*47.191)*1870.,B=std::cos(I*27.31)*1870.;
            if(T.Z(X+A,Y+B)>0.)continue;
            V O(X+A,Y+B,.18);
            G.Panel(O,V(1.13+I%11,0.,0.),V(0.,.11+.049*(I%7),0.),Up,Tone(0x8fc7c2),Tone(0x488eaa));
        }
        CoastScene(G,Eye);
    }
    if(Paris)ParisScene(G,Eye);
    if(Ventoux)Observatory(G,V((5.278298-5.28)*80000.,(44.16-44.173697)*111126.,1908.));
    // Distant hairpins and the Basse Corniche remain visible from the
    // upper road. Only one strip per physical road is drawn in this layer.
    for(int K=0;K<N.Cuts.Num()-1;++K){
        for(int J=N.Cuts[K]+1;J<N.Cuts[K+1];++J){
            V A=N.Distant[J-1],B=N.Distant[J];
            double D=(B-Eye).SizeSquared2D();
            if(D>5300.*5300. || D<145.*145.)continue;
            V R=ScreenRight(B-A)*3.37;
            A.Z-=.66;B.Z-=.66;
            G.Quad(A-R,A+R,B+R,B-R,Up,ZincFR,Slate);
            for(int S:{-1,1}){
                V L=A+R*S,M=B+R*S;
                V U=L,Q=M;
                U.Z=FMath::Min(L.Z-1.2,T.Z(L.X,L.Y)-2.);
                Q.Z=FMath::Min(M.Z-1.2,T.Z(M.X,M.Y)-2.);
                G.Quad(L,M,Q,U,R*S,Tone(0x9b9282),Tone(0x635e57));
            }
        }
    }
    // OSM settlements behind detailed street facades.
    const uint8* Data=N.Relief.GetData()+20+2*T.W*T.H;
    int Count;FMemory::Memcpy(&Count,Data,4);Data+=4;
    int Used=0;
    for(int I=0;I<Count && Used<3800;++I,Data+=32){
        float F[8];FMemory::Memcpy(F,Data,32);
        V O(F[0],F[1],F[2]);
        const double D=(O-Eye).SizeSquared2D();
        if(D>(Paris?1300.*1300.:2300.*2300.))continue;
        ++Used;
        V R=Axis(F[5]),B=ScreenRight(R);
        C Base=Tone(Paris?(I%2?0xd6cbb7:0xbdb1a5):Ocean?(I%2?0xc3895d:0xf4d3a3):North?0xad674b:0xbd9b80);
        const double H=F[6];
        G.Box(O+Up*(.5*H-3.),R*F[3],B*F[4],Up*(.5*H+3.),Base);
        const bool Near=D<350.*350.;
        const bool Warm=U3::Get().Night>.31;
        const double HalfX=F[3],HalfY=F[4];
        C Tile=Ocean || North || Ventoux?Tone(I%3?0x9b513a:0x824e43):Tone(I%3?0x536172:0x424956);
        V Cornice=O+Up*H;
        if(!Near)G.Box(Cornice,R*(HalfX+.18),B*(HalfY+.18),Up*.67,Tile);
        else{
            V RidgeAxis=HalfX>=HalfY?R:B,PitchAxis=HalfX>=HalfY?B:R;
            const double Length=FMath::Max(HalfX,HalfY),Depth=FMath::Min(HalfX,HalfY);
            const double Rise=FMath::Min(Paris?3.74:2.94,Depth*(Ocean?.29:.68));
            const double Peak=Paris?FMath::Max(.01,Depth-1.72):.0;
            for(int S:{-1,1}){
                V Eave=Cornice+PitchAxis*((Depth+.18)*S),Top=Cornice+PitchAxis*(Peak*S)+Up*Rise;
                V L=RidgeAxis*(Length+.19),End=Cornice+L*S;
                G.Quad(Eave-L,Eave+L,Top+L,Top-L,Up,Tile,Multiply(Tile,1.24));
                G.Quad(End-PitchAxis*Depth,End+PitchAxis*Depth,End+PitchAxis*Peak+Up*Rise,
                    End-PitchAxis*Peak+Up*Rise,RidgeAxis*S,Base,Paris?Tile:Base);
            }
            if(Paris)Face(G,Cornice+Up*Rise,RidgeAxis*(Length+.19),PitchAxis*Peak,Up,Tile);
            G.Box(Cornice,R*(HalfX+.23),B*(HalfY+.23),Up*.19,Paris?CreamFR:Slate);
            if((I%4) && !Ocean)G.Box(Cornice+RidgeAxis*(.59*Length)+Up*(Rise+.27),R*.42,B*.54,Up*1.27,Base);
            for(int K=0;K<4;++K){
                V Normal=(K<2?B:R)*(K%2?1.:-1.);
                double Wide=K<2?HalfX:HalfY,Depth0=K<2?HalfY:HalfX;
                V Front=O+Normal*(Depth0+.049),Right=ScreenRight(Normal);
                // Cull the rear for far buildings. Keep both sides near streets.
                if(D>140.*140. && V::DotProduct(Eye-O,Normal)<-141.)continue;
                const int Bays=FMath::Clamp(FMath::FloorToInt32(Wide*.73),1,10);
                int Floors=FMath::Clamp(FMath::RoundToInt32(H/3.15),1,10);
                for(int L=0;L<Floors;++L){
                    V Row=Front+Up*((L+.55)*H/Floors);
                    for(int J=0;J<Bays;++J){
                        V Pane=Row+Right*(Wide*((2.*J+1.)/Bays-1.));
                        C Tint=Warm && (L+I+J)%5<2?AmberFR:(L+I+J)%4?Glass:Slate;
                        G.Panel(Pane,Right*.648,Up*(Paris?.978:.798),Normal,Multiply(Tint,.62),Tint);
                        if(D<172.*172.)Face(G,Pane+Normal*.035,Right*.044,Up*(Paris?.98:.80),Normal,CreamFR);
                    }
                    if(Paris && (L==1 || L==4))Face(G,Row+Normal*.074-Up*1.12,Right*Wide,Up*.129,Normal,CreamFR);
                }
            }
        }
    }
    G.Submit(Target,0,Target->GetMaterial(0));
}

