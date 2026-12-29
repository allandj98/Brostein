        constexpr double PiA=3.141592653589793;
        const FColor BaseSkin=HexColour(Looks[0].Skin);
        auto Surface=[&](int32 Cols,int32 Rows,auto Point,bool Reverse=false)
        {
            const int32 Start=P[0].Num();
            auto Id=[&](int32 U,int32 V){return Start+V*Cols+(U+Cols)%Cols;};
            for(int32 V=0;V<=Rows;++V)for(int32 U=0;U<Cols;++U)
                Point(U*2.*PiA/Cols,double(V)/Rows);
            for(int32 V=0;V<=Rows;++V)for(int32 U=0;U<Cols;++U)
            {
                const int32 A=Id(U,V),B=Id(U+1,V),C=Id(U,V+1),D=Id(U+1,V+1);
                const FVector Across=P[0][B]-P[0][Id(U-1,V)];
                const FVector Along=P[0][Id(U,std::min(V+1,Rows))]-P[0][Id(U,std::max(V-1,0))];
                FVector Unit=FVector::CrossProduct(Across,Along).GetSafeNormal();
                if(Reverse) Unit=-Unit;
                if(Unit.IsNearlyZero())Unit=N[0][A];
                N[0][A]=Unit;
                Portrait[A-PortraitStart].Normal=Frame.Project(Unit);
                if(V<Rows){
                    if(Reverse){Face(A,B,C);Face(C,B,D);}
                    else{Face(A,C,B);Face(C,D,B);}
                }
            }
        };

        // Seated local space, centimetres. Interpolate horizontal planes with
        // shared tangents so the key light can travel smoothly over the jaw.
        struct FSkull { double Z,Front,Rear,Width; };
        constexpr FSkull Profile[]={
            {136.38,46.11,45.32,.32},{136.69,47.5,43.14,1.97},{137.22,48.74,41.36,3.28},
            {137.98,49.19,39.27,4.43},{138.89,49.02,37.25,5.51},{139.98,48.95,35.19,6.22},
            {141.2,49.43,33.32,6.52},{142.5,49.49,31.48,6.73},{144.16,49.29,30.11,7.13},
            {145.67,49.24,29.37,7.61},{147.22,48.97,28.91,7.77},{149.49,49.57,28.72,7.83},
            {151.79,49.36,29.02,7.72},{154.,48.51,30.17,7.37},{156.42,46.7,31.87,6.37},
            {158.11,44.66,34.01,4.72},{159.04,42.27,36.76,2.72},{159.37,39.77,39.1,.34}};
        auto Cranium=[&](double Z,double T){
            constexpr int32 Last=int32(UE_ARRAY_COUNT(Profile))-1;
            int32 K=1;
            while(K<Last && Profile[K].Z<Z)++K;
            const auto& A=Profile[K-1];const auto& B=Profile[K];
            const auto& L=Profile[std::max(0,K-2)];const auto& R=Profile[std::min(Last,K+1)];
            const double Gap=B.Z-A.Z,H=Sat((Z-A.Z)/Gap),G=1.-H;
            auto Interp=[&](double FSkull::*Field){
                return A.*Field*G*G*(1.+2.*H)+B.*Field*H*H*(1.+2.*G)
                    +H*G*Gap*(G*(B.*Field-L.*Field)/(B.Z-L.Z)-H*(R.*Field-A.*Field)/(R.Z-A.Z));
            };
            const double Front=Interp(&FSkull::Front),Rear=Interp(&FSkull::Rear),Width=Interp(&FSkull::Width);
            const double CT=std::cos(T),ST=std::sin(T);
            const double Jaw=Bell((Z-139.3)/2.5);
            const double Curve=CT>0.?CT*(1.+(.18+.082*Jaw)*ST*ST):CT;
            return FVector((Front+Rear)*.5+(Front-Rear)*.5*Curve,Width*ST*(1.+.106*Jaw*CT*CT),Z);
        };
        auto SmileZ=[](double U){return 141.34+.54*U*U-.392*U+.08*std::cos(5.9*U);};
        constexpr int32 FaceCols=124,FaceRows=96;
        const int32 FirstSkin=P[0].Num();
        // Unfold at the nape. The centre of the map sits directly on the bridge.
        const auto FaceUV=[](double Yaw,double Z){
            return FVector2D(.5+Yaw/(2.*3.141592653589793),(Z-136.38)/22.99);
        };
        const auto FaceAngle=[](double T){return T-.52*std::sin(T);};
        const auto FaceElevation=[](double V){
            return 136.38+22.99*(V-.269*std::sin(3.141592653589793*V));
        };
        const auto BeardHeight=[](double A){
            return 140.71-.45*Bell((A-.27)/.24)+.58*BlendAt((A-.35)*2.13)
                 +2.58*BlendAt((A-.58)*1.61)+2.47*BlendAt((A-1.057)*3.45)-2.55*BlendAt((A-1.47)*2.39);
        };
        // Tapered cheek planes, the edge of the mandible and the masseter are
        // continuous with the forehead and chin, with no separate cheek shells.
        Surface(FaceCols,FaceRows,[&](double T,double V){
            T=FaceAngle(T);
            const double Az=T>PiA?T-2.*PiA:T,A=std::abs(Az),Z=FaceElevation(V);
            FVector Pt=Cranium(Z,T);
            const double Y=std::abs(Pt.Y),F=BlendAt(std::cos(T)*2.83);
            auto Spot=[&](double Mid,double Alt,double W,double H){return Bell((Y-Mid)/W)*Bell((Z-Alt)/H);};
            auto Lobe=[&](double Mid,double Alt,double W,double H){return Bell((A-Mid)/W)*Bell((Z-Alt)/H);};
            const double U=Pt.Y/3.31,MouthLine=SmileZ(U),Pull=BlendAt(.5-Pt.Y*.23);
            const double RidgeZ=143.69+1.31*BlendAt((A-.47)*2.4)+.31*Pull;
            const double Ridge=Lobe(.909,RidgeZ,.521,.977);
            const double Masseter=Lobe(1.281,140.91+.61*(A-1.1),.316,1.69);
            const double Hollow=Lobe(.873,142.28+.53*(A-.67),.251,1.22);
            const double Mandible=Lobe(.814,137.22+2.16*A,.563,.697);
            const double Smile=Spot(3.26,MouthLine,.45,.48);
            const double Fold=Spot(1.98+.677*(143.92-Z),142.89+.25*Pull,.303,.963);
            const double Muzzle=Spot(1.6,142.26,1.39,1.078);
            const double Jaw=Spot(0.,138.45,2.86,.96),Cleft=Spot(0.,138.26,.34,.57);
            const double Bridge=Spot(0.,146.17,.923,2.31),TipN=Spot(0.,144.44,1.238,.97);
            const double Wing=Spot(1.164,143.937,.627,.588),Fossa=Spot(1.017,143.58,.437,.245);
            const double Socket=Spot(3.6,147.65,2.1,1.42);
            const double Brow=Spot(3.24,149.73,2.35,.769);
            Pt.X+=F*(1.74*Bridge+1.94*TipN+1.26*Wing-.14*Fossa+.53*Brow-.63*Socket
                +.52*Ridge+.48*Lobe(.68,144.2,.28,1.39)-.24*Smile-.134*Fold+.155*Muzzle
                +.33*Jaw-.103*Cleft-.33*Hollow+.191*Spot(.483,142.958,.33,.604)
                -.175*Spot(0.,140.04,1.75,.58)+.10*Spot(0.,144.01,.412,.545));
            Pt.Y+=(Az>=0.?1.:-1.)*(.374*Masseter+.193*Ridge-.274*Hollow+.166*Mandible);
            // An apricot forehead, warm zygomatic plane and neutral lilac
            // jaw make the facial planes readable in direct or dappled sun.
            FColor Tone=Mix(BaseSkin,HexColour(0xffc696),.419*F+.17*Brow);
            Tone=Mix(Tone,HexColour(0xc75a44),.48*Ridge+F*(.197*Muzzle+.53*TipN+.56*Wing+.32*Fold));
            Tone=Mix(Tone,HexColour(0x852d2d),F*(.5*Smile+.72*Socket+.67*Fossa+.48*Spot(0.,143.38,1.37,.35)));
            Tone=Mix(Tone,HexColour(0xffce96),F*(.83*Spot(.0,144.711,.691,.291)
                +.32*Spot(.0,145.36,.529,.963)+.33*Brow)+.39*Lobe(.69,RidgeZ+.28,.247,.578));
            Tone=Mix(Tone,HexColour(0xb46352),.32*Hollow+.205*Lobe(1.346,147.969,.371,2.14));
            const double Boundary=BeardHeight(A)-Z;
            const double Stubble=BlendAt((Boundary+.329)*.987)*BlendAt((Pt.X-33.)*.23);
            const double Deep=BlendAt((Boundary-.32)*.52);
            const double Fade=.499+.121*Deep+.139*Lobe(1.29,144.37,.253,1.96)-.132*Mandible-.087*Jaw;
            Tone=Mix(Tone,HexColour(0x422734),Stubble*Fade);
            Tone=Mix(Tone,HexColour(0x473244),F*(.44*Spot(1.68,142.379-.133*Y,1.139,.357)
                +.59*Spot(0.,139.985,1.01,.5)+.25*Cleft)+.183*Hollow);
            Tone=Mix(Tone,HexColour(0xc0785d),.17*Mandible+.107*Masseter);
            Tone=Dim(Tone,.759+.241*BlendAt((Pt.X-33.)/10.)-.205*F*Spot(3.32,146.5,2.79,1.4)-.111*BlendAt((138.16-Z)/1.75));
#ifndef DRIV_KIT_EXTERNAL
            Tone=FColor(uint8(Tone.R*.917),uint8(Tone.G*.885),uint8(Tone.B*.979));
#endif
            Vertex(Pt,{std::cos(T),std::sin(T),0.},Tone);
            UV[0][P[0].Num()-1]=FaceUV(Az,Z);
        });

        // The chin and crown rings have finite radii. A single pole per end
        // closes the surface without coincident vertices or collapsed quads.
        for(int32 End=0;End<2;++End){
            const int32 Pole=P[0].Num(),Ring=FirstSkin+FaceCols*FaceRows*End;
            const FVector Centre=End?FVector(39.435,0.,159.379):FVector(45.715,0.,136.36);
            Vertex(Centre,End?ZAxis:-ZAxis,Swatches[0][Ring]);
            UV[0][Pole]=FVector2D(.5,double(End));
            for(int32 I=0;I<FaceCols;++I){
                const int32 A=Ring+I,B=Ring+(I+1)%FaceCols;
                if(End)Face(Pole,B,A);else Face(Pole,A,B);
            }
        }
        // Snap each brush mark into the same triangles as the complexion.
        // UVs, normals and pigment come from the interpolated skin below it.
        auto BrushPoint=[&](double Yaw,double Z,uint32 Colour,double Opacity){
            double U=Yaw,V=(Z-136.38)/22.99;
            for(int32 K=0;K<5;++K){
                U-=(FaceAngle(U)-Yaw)/(1.-.52*std::cos(U));
                V-=(FaceElevation(V)-Z)/(22.99*(1.-.269*PiA*std::cos(PiA*V)));
            }
            const double Col=(U/(2.*PiA)+(U<0.?1.:0.))*FaceCols,Row=V*FaceRows;
            const int32 X=int32(Col),Y=int32(Row);
            const double A=Col-X,B=Row-Y;
            const int32 I=FirstSkin+Y*FaceCols+X%FaceCols,J=FirstSkin+Y*FaceCols+(X+1)%FaceCols;
            const int32 G=A+B<=1.?I:J+FaceCols;
            const double PctI=A+B<=1.?B:1.-A,PctJ=A+B<=1.?A:1.-B;
            auto Bary=[&](const TArray<FVector>& Arr){
                return Arr[G]*(1.-PctI-PctJ)+Arr[I+FaceCols]*PctI+Arr[J]*PctJ;
            };
            const FVector Normal=Bary(N[0]).GetSafeNormal();
            const FColor Under=Mix(Mix(Swatches[0][G],Swatches[0][I+FaceCols],PctI/std::max(1.-PctJ,.00001)),Swatches[0][J],PctJ);
            Vertex(Bary(P[0])+YAxis*1.19+Normal*.029,Normal,Mix(Under,HexColour(Colour),Opacity));
            UV[0][P[0].Num()-1]=FaceUV(Yaw,Z);
        };
        auto Flick=[&](double Yaw,double Z,double DX,double DZ,double Width,uint32 Colour,double Amount){
            const double K=Width/std::sqrt(DX*DX+DZ*DZ);
            const int32 I=P[0].Num();
            BrushPoint(Yaw,Z,Colour,.45*Amount);
            BrushPoint(Yaw+(.33*DX+DZ*K)/9.,Z+.33*DZ-DX*K,Colour,Amount);
            BrushPoint(Yaw+DX/9.,Z+DZ,Colour,.69*Amount);
            BrushPoint(Yaw+(.33*DX-DZ*K)/9.,Z+.33*DZ+DX*K,Colour,Amount);
            Face(I,I+3,I+2); Face(I+2,I+1,I);
        };
        for(double S:{-1.,1.}){
            // Small irregular groups follow the flow of the beard. The
            // negative spaces keep the short stubble legible at a distance.
            constexpr double Ticks[][3]={
                {.039,138.03,.77},{.092,137.84,.69},{.218,138.57,.93},{.269,138.73,.79},{.29,138.4,.65},
                {.375,139.93,.71},{.431,139.96,.69},{.473,140.26,.95},{.521,138.11,.72},{.593,138.2,1.11},
                {.628,140.26,.79},{.699,140.81,1.17},{.731,140.65,.72},{.791,140.93,.62},{.812,138.91,.97},
                {.879,141.89,.82},{.931,142.32,1.14},{.946,142.02,.68},{.98,139.19,.68},
                {1.031,142.84,.75},{1.073,143.28,1.07},{1.12,143.19,.85},{1.138,143.76,.79},
                {1.205,144.51,.65},{1.231,144.7,1.21},{1.285,144.89,.92},{1.04,141.39,.88},{1.08,141.24,.74}};
            for(const auto& Mark:Ticks){
                const double A=Mark[0]+S*.014*std::cos(43.*Mark[0]),L=Mark[2];
                Flick(A*S,Mark[1]+S*.147*std::sin(37.*A),S*.187*L,-.331*L,.080*L,0x291526,.601);
            }
            Flick(S*.79,144.14,S*.573,.257,.105,0xffce95,.67);
            Flick(S*.901,144.66,S*.221,.073,.062,0xffc58a,.516);
            Flick(S*.733,143.89,S*.091,.089,.06,0x9a4630,.87);
            Flick(S*.821,143.872,S*.101,.071,.072,0x9a4630,.83);
            Flick(S*.875,144.009,S*.092,.072,.051,0x9a4630,.82);
        }



        // A single smile surface. The mouth narrows at the grip and lifts
        // on the opposite side; the teeth stay below a narrow upper lip.
        constexpr int32 SmileSteps=58,SmileBands=15;
        const int32 SmileStart=P[0].Num();
        for(int32 J=0;J<=SmileSteps;++J){
            const double U=-.992+1.984*J/SmileSteps,L=std::pow(1.-U*U,.77);
            const double X=49.561-.786*U*U-.066*U+.117*Bell((U-.727)/.179),Z=SmileZ(U);
            const double LiftLip=Bell((U+.351)/.589);
            const double Expose=BlendAt((.253-U)*5.9)*BlendAt((U+.966)*6.3);
            const double Show=.123+.387*LiftLip;
            const double Hearth=.224+.13*Bell((std::abs(U)-.264)/.203);
            const double Bottom=-.83*Show,Top=Show*.77,Lower=Bottom+std::min(.155,.704*Show),Upper=Top-.062;
            const double HeightZ[]={Bottom-.459,Bottom-.364,Bottom-.261,Bottom-.147,Bottom-.061,
                Bottom,Lower-.034,Lower,Lower*.49+Upper*.51,Upper,Top,Top+.048,Top+.155,Top+Hearth,Top+Hearth+.134};
            const double XOff[]={-.217,.091,.321,.311,.201,.119,.112,.138,.169,.136,.104,.212,.33,.258,-.149};
            const uint32 Ink[]={0xd37658,0xb25b46,0xde7f5f,0xbc5b4c,0x8c4232,
                0x301421,0x3c1720,0xffecd2,0xfff5de,0xf0cbb9,0x351324,0x792f2a,0x9e4337,0xb8614c,0xdd825e};
            for(int32 Q=0;Q<SmileBands;++Q){
                FColor Dye=HexColour(Ink[Q]);
                if(Q>=7 && Q<=9){
                    const double Notch=Bell((U+.033)/.019)+Bell((U+.323)/.023)+Bell((U+.614)/.022);
                    Dye=Mix(HexColour(0x361721),Dim(Dye,1.-Notch*(Q==7?.254:.109)),Expose);
                }
                if(Q==2) Dye=Mix(Dye,HexColour(0xffaf80),.48*Bell((U+.172)/.222));
                const double H=HeightZ[Q]*L;
                Vertex({X+XOff[Q]*L,3.31*U,Z+H},XAxis,Dye);
                UV[0][P[0].Num()-1]=FVector2D(.5+.146*U,(Z+H-136.38)/22.99);
            }
        }
        for(int32 J=0;J<=SmileSteps;++J)for(int32 Q=0;Q<SmileBands;++Q){
            const int32 I=SmileStart+J*SmileBands+Q;
            const FVector Along=P[0][J==SmileSteps?I:I+SmileBands]-P[0][J==0?I:I-SmileBands];
            const FVector Up=P[0][Q==SmileBands-1?I:I+1]-P[0][Q==0?I:I-1];
            const FVector Unit=FVector::CrossProduct(Along,Up).GetSafeNormal();
            N[0][I]=Unit.IsNearlyZero()?XAxis:Unit;
            Portrait[I-PortraitStart].Normal=Frame.Project(N[0][I]);
            if(J<SmileSteps && Q+1<SmileBands){
                Face(I,I+1,I+SmileBands);
                Face(I+SmileBands,I+1,I+SmileBands+1);
            }
        }
        for(double S:{-1.,1.}){
            const int32 NoseStart=P[0].Num();
            Orb({50.66,1.006*S,143.676},.359,.437,.163,0x5c2b1f,0x893f2d,14);
            for(int32 I=NoseStart;I<P[0].Num();++I){
                const FVector Loc=P[0][I];
                UV[0][I]=FVector2D(.5+(Loc.Y+1.19)/39.,(Loc.Z-136.38)/22.99);
            }
            // The two planes of the tapered brow meet at the apex. Two
            // asymmetric flicks make the end break up into shorter hairs.
            auto BrowPoint=[&](double R){
                const double Y=1.064+5.19*R;
                const double Z=149.43+1.26*std::sin(2.758*R)-.338*S-.203*R;
                const double X=50.017-3.247*R*R-.403*R+.192*std::sin(3.1*R);
                return FVector(X,Y*S,Z);
            };
            const int32 BrowStart=P[0].Num();
            auto BrowSegment=[&](double From,double To,int32 Steps){
                std::vector<FSection> Arch;
                for(int32 I=0;I<=Steps;++I){
                    const double R=From+(To-From)*I/Steps;
                    const double H=std::pow(std::sin(PiA*R),.397)*(1.-R*.583);
                    Arch.push_back({BrowPoint(R),H*.705,H*.476,0x321823});
                }
                Sweep(ZAxis,Arch,12,.025);
            };
            if(S>0.){
                BrowSegment(0.,.687,22);
                BrowSegment(.712,1.,9);
            }else BrowSegment(0.,1.,29);
            for(int32 K=0;K<2;++K){
                const double A=K==0?.082:.237,B=K==0?.35:.585;
                std::vector<FSection> BrowStrokes;
                for(int32 I=0;I<=8;++I){
                    const double R=I/8.,H=.133*std::sin(PiA*R);
                    const FVector Loc=BrowPoint(A+(B-A)*R)+ZAxis*(.162+.326*R)+XAxis*(.241-.11*R);
                    BrowStrokes.push_back({Loc,H,.72*H,K==1?0x45242cu:0x4f292eu});
                }
                Sweep(ZAxis,BrowStrokes,8,.0);
            }
            for(int32 I=BrowStart;I<P[0].Num();++I){
                const FVector Loc=P[0][I];
                UV[0][I]=FVector2D(.5+(Loc.Y+1.19)/31.,(Loc.Z-136.38)/22.99);
            }
            // Scapha, concha and helix. The root leans into the head, the
            // rim overhangs the concha, and a shallow ridge joins the tragus.
            auto Ear=[&](double U,double V,double LiftEar){
                return FVector(39.49+1.66*U-.432*V,
                    S*(7.512+.36*V-.26*U+LiftEar),146.58+2.788*V+.143*U);
            };
            Surface(40,19,[&](double T,double R){
                const double A=std::sin(PiA*(.007+.986*R));
                const double U=A*std::cos(T),V=A*std::sin(T);
                const double Bowl=Bell((R-.954)/.223)*Bell((V-.067)/.449);
                const double Curl=Bell((R-.663)/.098);
                const double Lobe=Bell((V+.69)/.27)*Bell((U-.14)/.459);
                const double W=-.911*std::cos(PiA*R)+.625*Curl-.537*Bowl+.292*Lobe+.207*Bell((U-.542)/.261)*Bell((V+.088)/.191);
                FColor EarTint=Mix(HexColour(0x8c3327),HexColour(0xf99766),.264+.741*Curl);
                EarTint=Mix(EarTint,HexColour(0xffb180),.44*Curl*BlendAt(V+.2));
                EarTint=Mix(EarTint,HexColour(0xd27b5e),.93*Lobe);
                EarTint=Mix(EarTint,HexColour(0x632722),.721*Bowl);
                Vertex(Ear(U*(.874+.206*V),V,W),YAxis*S,EarTint);
                UV[0][P[0].Num()-1]=FVector2D(.5+U*.37,.5+V*.39);
            },S>0.);
            const int32 InnerStart=P[0].Num();
            std::vector<FSection> InnerRim;
            for(int32 I=0;I<=18;++I){
                const double R=I/18.,A=1.497+4.325*R,H=std::pow(std::sin(PiA*R),.72);
                InnerRim.push_back({Ear(.427*std::cos(A)+.048,.53*std::sin(A)*-1.+.013,.842+.185*H),
                    H*.194,H*.206,I<7?0xbb6544u:0xe48057u});
            }
            Sweep(YAxis,InnerRim,10,.017);
            Orb(Ear(.568,-.096,.778),.31,.152,.538,0xc56748,0xe78d67,12);
            for(int32 I=InnerStart;I<P[0].Num();++I){
                const FVector Loc=P[0][I];
                UV[0][I]=FVector2D(.5+(Loc.X-39.49)*.219,.5+(Loc.Z-146.58)*.14);
            }
            const int32 StudStart=P[0].Num();
            Disc(Ear(.16,-.714,1.026),S,.526,.262,0x793e20,0xffba4a);
            Disc(Ear(.16,-.714,1.314),S,.412,.142,0x394661,0x89accc);
            Disc(Ear(.16,-.714,1.459),S,.339,.067,0x739ac3,0xf9f9ff);
            Strand({Ear(-.61,.225,1.12),Ear(-.851,.211,1.23),Ear(-.987,.181,.98),
                Ear(-1.03,.138,.41)},ZAxis,.123,0xffbc47,8);
            for(int32 I=StudStart;I<P[0].Num();++I){
                const FVector Loc=P[0][I];
                UV[0][I]=FVector2D(.5+(Loc.X-39.49)*.196,.5+(Loc.Z-146.58)*.14);
                Swatches[0][I].A=192;
            }
        }



        // Per-vertex finish codes are linear alpha, not opacity. Each group
        // retains its palette and can still render with the stock material.
        auto TagRange=[&](int32 Start,uint8 Tag){
            for(int32 Index=Start;Index<Swatches[0].Num();++Index)
                if(Swatches[0][Index].A==255) Swatches[0][Index].A=Tag;
        };
        TagRange(PortraitStart,32);
        const int32 GlassStart=P[0].Num();
        // Gold double bridge and bevelled sunset lenses with an enamel
        // backing. All rings share a fitted, slightly squared aviator curve.
        for(double S:{-1.,1.}){
            auto LensPoint=[&](double U,double V){
                return FVector(50.46-1.82*U-.87*U*U+.23*V-.42*V*V,(4.06+3.18*U)*S,
                    147.22+.34*U+V*(2.05-.226*U)-.14*U*U);
            };
            auto LensTint=[&](double U,double V){
                const double Slope=V-.196*U*S-.14*U*U;
                const double Trail=U-.53*V*S;
                FColor Hue=Mix(HexColour(0x29122d),HexColour(0xc51446),BlendAt(-Slope*1.81+.26));
                Hue=Mix(Hue,HexColour(0xff9931),BlendAt((-Slope-.38)*1.79));
                Hue=Mix(Hue,HexColour(0x634797),.9*BlendAt((Slope-.03)*1.14));
                Hue=Mix(Hue,HexColour(0xfc7449),.84*Bell((Slope+.36+.086*std::sin(U*5.2))/.102));
                Hue=Mix(Hue,HexColour(0xffe198),.78*Bell((Slope+.31)/.047));
                Hue=Mix(Hue,HexColour(0xffdbae),.85*Bell((U+.42*S)/.31)*Bell((Slope+.28)/.14));
                Hue=Mix(Hue,HexColour(0xffefdb),(.61*Bell((Trail+.44*S)/.102)+.31*Bell((Trail+.193*S)/.046)
                    +.29*Bell((Trail-.76*S)/.17))*BlendAt(.64+1.48*V));
                return Mix(Hue,HexColour(0xffc8a5),.53*BlendAt((V-.64)*2.91));
            };
            constexpr int32 M=56,Steps=17;
            const int32 First=P[0].Num();
            std::vector<FVector> EdgeLoop,Inset;
            auto Round=[](double Q){return std::copysign(std::pow(std::abs(Q),.78),Q);};
            for(int32 J=0;J<=M;++J){
                const double T=J*2.*PiA/M;
                const FVector EdgePt=LensPoint(Round(std::cos(T)),Round(std::sin(T)));
                EdgeLoop.push_back(EdgePt);
                Inset.push_back(EdgePt-XAxis*.14);
            }
            Vertex(LensPoint(0.,0.),FVector(1.,S*.57,-.1).GetSafeNormal(),LensTint(0.,0.));
            UV[0][First]=FVector2D(.5,.5);
            for(int32 J=1;J<=Steps;++J)for(int32 Q=0;Q<M;++Q){
                const double T=Q*2.*PiA/M,U=Round(std::cos(T))*J/Steps,V=Round(std::sin(T))*J/Steps;
                const FVector Vtx=LensPoint(U,V);
                const FVector DX=LensPoint(U+.005,V)-LensPoint(U-.005,V);
                const FVector DY=LensPoint(U,V+.005)-LensPoint(U,V-.005);
                Vertex(Vtx,FVector::CrossProduct(DX,DY).GetSafeNormal()*S,Dim(LensTint(U,V),J==Steps?.52:1.));
                UV[0][P[0].Num()-1]=FVector2D(.5+.5*U*S,.5+.5*V);
                const int32 A=First+1+(J-1)*M+Q,B=First+1+(J-1)*M+(Q+1)%M;
                if(S>0.){
                    Face(J==1?First:A-M,B,A);
                    if(J>1)Face(A-M,B-M,B);
                }else{
                    Face(J==1?First:A-M,A,B);
                    if(J>1)Face(A-M,B,B-M);
                }
            }
            TagRange(First,224);
            Strand(Inset,XAxis,.23,0x451a20,9);
            Strand(EdgeLoop,XAxis,.168,0xe39840,10);
            std::vector<FVector> Glint;
            for(int32 I=0;I<=14;++I)Glint.push_back(EdgeLoop[7+I]+FVector(.104,.048*S,.108));
            Strand(Glint,XAxis,.063,0xffecbd,6);
            Strand({LensPoint(-.80,.68),{51.49,S*1.63,149.14},{51.53,S*.72,149.39},{51.53,0.,149.39}},ZAxis,.145,0xeebf68,10);
            Strand({LensPoint(-1.,0.),{51.68,.63*S,147.47},{51.72,0.,147.68}},ZAxis,.16,0xf0c674,10);
            Strand({LensPoint(.98,.27),{47.48,7.58*S,148.11},{46.04,8.08*S,148.29},
                {41.23,8.21*S,148.72},{39.75,8.28*S,149.05},{37.81,8.01*S,148.48}},ZAxis,.276,0x56222a,10);
            Strand({{47.84,7.69*S,148.04},{46.08,8.27*S,148.29},{42.1,8.44*S,148.64}},ZAxis,.144,0xffb943,8);
            Strand({{42.46,8.28*S,148.67},{39.64,8.17*S,149.03},{37.97,7.88*S,148.59},
                {37.03,7.64*S,146.42}},ZAxis,.265,0x27151e,8);
            Disc({47.51,7.61*S,148.16},S,.377,.247,0xa36331,0xffdb7e);
            Disc({47.51,7.86*S,148.16},S,.168,.05,0xe57124,0x693b31);
        }



        TagRange(GlassStart,192); ShadeStart=GlassStart; ShadeEnd=P[0].Num();
        const int32 HairStart=P[0].Num();
        // The crop, brushed crest and wisps share strand coordinates. Duplicate
        // the seam along u so filtering never runs through an entire lock.
        auto HairGrid=[&](int32 Cols,int32 Rows,bool Wrap,auto MakePoint){
            const int32 Start=P[0].Num();
            auto Id=[&](int32 X,int32 Y){ return Start+(Cols+1)*Y+X; };
            for(int32 Y=0;Y<=Rows;++Y) for(int32 X=0;X<=Cols;++X){
                const double U=double(X)/Cols,V=double(Y)/Rows;
                MakePoint(U,V);
                UV[0][Id(X,Y)]=FVector2D(U,V);
            }
            for(int32 Y=0;Y<=Rows;++Y) for(int32 X=0;X<=Cols;++X){
                const int32 A=Id(X,Y);
                const FVector Across=P[0][Id(X==Cols?(Wrap?1:Cols):X+1,Y)]-P[0][Id(X==0?(Wrap?Cols-1:0):X-1,Y)];
                const FVector Along=P[0][Id(X,std::min(Y+1,Rows))]-P[0][Id(X,std::max(Y-1,0))];
                FVector Normal=FVector::CrossProduct(Across,Along).GetSafeNormal();
                if(Normal.IsNearlyZero())Normal=N[0][A];
                N[0][A]=Normal;
                Portrait[A-PortraitStart].Normal=Frame.Project(Normal);
                if(X<Cols && Y<Rows){
                    const int32 B=A+1,C=A+Cols+1;
                    Face(A,C,B);Face(C,C+1,B);
                }
            }
        };
        // The shaved part is painted into two inset rings on the same mesh.
        // Roles of ring and scalp stay fixed as the rider turns in sunlight.
        HairGrid(144,27,true,[&](double U,double V){
            const double T=2.*PiA*U,C=std::cos(T),S=std::sin(T);
            const double Line=142.87+9.92*BlendAt((C+.57)/1.54)+1.57*Bell((C+.052)/.179)
                -3.04*Bell((C-.36)/.121)-.61*Bell((S-.31)/.28)*std::max(C,0.)+.086*S;
            const double Slash=151.3+.55*Bell((C-.13)/.267)-1.64*BlendAt((-C-.018)*1.92);
            const double Mid=std::max(Line+1.19,Slash);
            const double K=V*27.;
            const double Z=K<=8.?Line+(Mid-.76-Line)*K/8.:
                K<=16.?Mid-.76+.126*(K-8.):
                Mid+.248+(159.35-Mid-.248)*(K-16.)/11.;
            const double Part=BlendAt((C+.454)*3.98)*BlendAt((.407-C)*8.43);
            const double Detail=Bell((K-14.)/.866)+.886*Bell((K-10.)/.73)*BlendAt((C+.311)*6.6)*BlendAt((.327-C)*9.);
            const double High=BlendAt((Z-148.)*.133);
            const double Taper=1.-(1.-BlendAt((K-.36)*.289))*BlendAt((.23-C)*3.1);
            const double R=.083+.49*High+.013*std::cos(46.*T+.8*Z)-.04*Part*Detail-.157*(1.-Taper)*Bell(K/2.6);
            const FVector H=Cranium(Z,T)+FVector(C*R,S*R,.16*High);
            const double Fade=BlendAt((Z-142.62)*.14+.092*C);
            FColor Dye=Mix(HexColour(0xaf795e),HexColour(0x241521),Fade);
            Dye=Mix(Dye,HexColour(0x6f392d),.29*High+.107*std::sin(33.*T+.88*Z)*High+.1*std::cos(56.*T+.43*Z));
            Dye=Mix(Dye,HexColour(0xdd9765),Part*Detail);
            Vertex(H,{C,S,0.},Dye);
        });
        // One swept loft from forehead over the crown to the nape. Each
        // station sets the broad centre and the temples that meet the fade.
        struct FCombStation { double X,Z,W,SideX,SideZ,Lean; };
        constexpr FCombStation Crest[]={
            {48.07,152.86,5.95,43.29,151.28,-.08},
            {49.51,153.24,6.96,42.63,151.68,.07},
            {50.38,154.76,7.57,41.78,152.22,.78},
            {50.24,156.92,8.02,40.66,152.83,1.54},
            {49.12,159.31,8.36,39.29,153.22,2.16},
            {46.68,161.14,8.48,37.94,153.67,2.46},
            {43.21,162.23,8.45,36.23,153.97,1.98},
            {39.52,162.51,8.16,34.94,153.54,1.06},
            {36.22,161.96,7.85,33.41,152.61,.13},
            {33.18,160.14,7.37,32.21,151.6,-.59},
            {30.34,157.93,6.55,31.47,150.34,-.89},
            {28.84,155.41,5.94,31.35,149.38,-.73},
            {28.52,152.74,5.31,31.41,148.41,-.55},
            {29.27,149.39,4.74,31.93,147.24,-.31}};
        HairGrid(102,49,false,[&](double U,double V){
            constexpr int32 Last=int32(UE_ARRAY_COUNT(Crest))-1;
            const double F=Last*V;
            const int32 K=std::min(int32(F),Last-1);
            auto Curve=[&](double FCombStation::*Key){
                const double A=Crest[std::max(K-1,0)].*Key,B=Crest[K].*Key;
                const double C=Crest[K+1].*Key,D=Crest[std::min(K+2,Last)].*Key,H=F-K;
                return B+.5*H*(C-A+H*(2.*A-5.*B+4.*C-D+H*(3.*(B-C)+D-A)));
            };
            const double Angle=(U-.5)*3.39,S=std::sin(Angle),C=std::cos(Angle);
            const double CoreX=Curve(&FCombStation::X),CoreZ=Curve(&FCombStation::Z);
            const double SideX=Curve(&FCombStation::SideX),SideZ=Curve(&FCombStation::SideZ);
            const double Length=Curve(&FCombStation::W)*.945,Drift=Curve(&FCombStation::Lean);
            const double Up=BlendAt(V*5.)*BlendAt((1.-V)*3.4);
            const double Banks=6.*U+.22*std::sin(PiA*U*3.+.41)+.085*std::sin(PiA*(V*2.+U*5.));
            const double Lane=Banks-std::floor(Banks);
            const double TonePhase=std::sin(2.*PiA*(Lane-.34));
            const double Part=Bell((Lane-.54)/.32),Shoulder=Bell((Lane-.314)/.121);
            const double Split=Bell((Lane-.107)/.088)*(.69+.28*std::cos(17.*V+9.*U));
            const double Twist=.36*std::sin(PiA*U*4.-.5);
            const double CrestHeight=(.68*Part+.19*Shoulder-.38-.33*Split+Twist)*(.62+.38*Up);
            FVector H(SideX+(CoreX-SideX)*C,Length*S+Drift*C*C,SideZ+(CoreZ-SideZ)*C);
            H.Z+=.92*S*Up*std::max(.0,C)-.34*Part*Bell((V-.041)/.13);
            const FVector Radial=FVector(std::cos(PiA*V)*C,S,std::sin(PiA*V)*C).GetSafeNormal();
            H=H+Radial*CrestHeight;
            const double Vary=std::cos(42.*U-.18);
            const double Brush=.17*std::cos(2.*PiA*U*26.3+V*3.45)+.083*std::sin(U*227.-V*1.7);
            const double Light=Sat(.047+.227*Up+.23*Part-.39*Split+.17*Vary+.09*TonePhase+Brush);
            FColor Dye=Mix(HexColour(0x200f1b),HexColour(0x743722),Light);
            const double Highlight=Bell((V-.277-.041*std::sin(U*17.)-.017*TonePhase)/.091);
            Dye=Mix(Dye,HexColour(0xe88f48),Highlight*(.83*Shoulder+.189*Part+.13*Vary));
            Dye=Mix(Dye,HexColour(0x24151c),.68*(1.-Up));
            Vertex(H,Radial,Dye);
        });
        // Broken silhouette and copper accents. A triangular, asymmetric
        // section catches one broad light and a narrow glint on the edge.
        auto HairFlick=[&](FVector A,FVector B,FVector C,FVector D,FVector Guide,
                       double Width,double Thickness,int32 Seed){
            const int32 FirstStrand=P[0].Num();
            HairGrid(14,17,true,[&](double U,double V){
                const double R=1.-V;
                const FVector Axis=((B-A)*(R*R)+(C-B)*(2.*R*V)+(D-C)*(V*V)).GetSafeNormal();
                const FVector Back=FVector::CrossProduct(Axis,Guide).GetSafeNormal();
                const FVector Side=FVector::CrossProduct(Back,Axis);
                const FVector At=A*(R*R*R)+B*(3.*R*R*V)+C*(3.*R*V*V)+D*(V*V*V);
                const double Yaw=(.37*std::sin(1.7*Seed))*(V-.32);
                const FVector LiftHair=Back*std::cos(Yaw)-Side*std::sin(Yaw);
                const FVector Across=Side*std::cos(Yaw)+Back*std::sin(Yaw);
                const double X=std::cos(2.*PiA*U),Y=std::sin(2.*PiA*U);
                const double Taper=.018+std::pow(std::sin(PiA*V),.73)*(.47+1.23*R);
                const double Edge=.91+.11*std::cos(10.*PiA*U+.28*Seed+V);
                const double Lateral=X+.12*Y*Y;
                const FVector Vector=Across*(Lateral*Width)+LiftHair*(Y*Thickness*Edge*(1.-.37*std::abs(X)));
                const double Crown=Bell((V-.483-.074*std::cos(Seed*2.91)-.061*X)/.183);
                const double Brush=Bell((U-.143)/.057)+.63*Bell((U-.352)/.059);
                const double Light=.128+.42*Y+.17*std::cos(U*10.*PiA+Seed*.49)+.118*std::sin(3.8*V-1.98*Seed)+.16*Brush;
                FColor Dye=Mix(HexColour(0x1c101a),HexColour(0x763421),Light);
                Dye=Mix(Dye,HexColour(0xd87936),(.18+.55*Crown)*Brush+.09*Crown*Y);
                Dye=Mix(Dye,HexColour(0x26121c),.75*Bell(V/.184)+.46*Bell(R/.14));
                const double Glint=Bell((V-.411-.052*std::sin(Seed)+.11*X)/.077);
                const double Combed=Bell((U-.216)/.042)+.52*Bell((U-.061)/.03)+.62*Bell((U-.423)/.047);
                Dye=Mix(Dye,HexColour(0xffaf61),Combed*(.12+.465*Glint+.076*Brush));
                Vertex(At+Vector*Taper,Vector.GetSafeNormal(),Dye);
            });
            for(int32 End=0;End<=1;++End){
                const int32 FirstRing=FirstStrand+End*17*15;
                const int32 Pole=P[0].Num();
                Vertex(End?D:A,End?(D-C).GetSafeNormal():(A-B).GetSafeNormal(),HexColour(0x25141b));
                UV[0][Pole]=FVector2D(.5,End);
                for(int32 Q=0;Q<14;++Q)Face(Pole,FirstRing+Q+End,FirstRing+Q+1-End);
            }
        };
        for(double S:{-1.,1.}){
            HairFlick({45.,S*5.4,152.87},{41.,S*9.13,155.45},{32.,S*8.25,154.61},{28.53,S*4.26,150.81},ZAxis*S,1.13,1.04,3);
            HairFlick({42.46,S*6.23,154.6},{38.93,S*8.61,155.76},{32.07,S*8.82,154.38},{28.63,S*5.05,150.71},ZAxis*S,.79,.7,8);
            HairFlick({45.86,S*4.65,153.98},{40.81,S*9.97,157.94},{33.19,S*8.19,156.72},{26.55,S*4.51,152.6},ZAxis*S,1.49,.97,12);
            HairFlick({41.23,S*6.37,155.51},{35.93,S*8.98,157.21},{32.04,S*8.32,154.24},{28.31,S*6.06,153.81},ZAxis*S,.64,.52,2);
            HairFlick({46.37,S*4.24,153.47},{44.24,S*7.65,157.63},{35.7,S*9.16,160.31},{29.65,S*5.26,155.59},ZAxis*S,1.21,.86,5);
        }
        HairFlick({43.,1.77,159.},{35.,3.74,163.8},{28.38,5.19,157.67},{26.6,2.21,151.29},-YAxis,2.13,1.02,9);
        HairFlick({42.31,-1.57,159.68},{36.7,-3.86,163.86},{29.4,-4.52,159.87},{26.88,-3.47,153.95},-YAxis,1.92,1.51,2);
        HairFlick({42.4,1.3,159.39},{35.2,-.2,164.18},{28.,.4,158.42},{27.43,-.84,151.17},-YAxis,1.63,1.51,8);

        HairFlick({47.13,-3.89,153.42},{49.84,-5.31,161.42},{39.52,-7.02,161.45},{30.91,-6.22,156.84},-YAxis,2.22,1.79,8);
        HairFlick({47.57,-3.86,153.4},{50.71,-5.49,159.72},{40.31,-5.09,164.27},{34.9,-4.94,160.47},-YAxis,1.62,1.05,4);
        HairFlick({47.24,-3.18,152.66},{50.19,-4.74,161.55},{42.27,-.13,164.02},{33.41,1.02,161.23},-YAxis,1.88,1.28,6);
        HairFlick({48.06,-.61,153.13},{53.78,.86,160.13},{45.44,5.91,163.48},{36.39,6.11,159.29},-YAxis,1.76,1.28,3);
        HairFlick({47.64,1.74,153.97},{52.09,4.68,160.44},{42.16,8.31,161.91},{33.45,6.77,157.99},-YAxis,1.03,.92,4);
        HairFlick({47.41,-2.49,154.28},{53.52,-1.28,163.63},{42.37,1.32,164.57},{36.47,3.79,161.52},-YAxis,1.48,1.26,7);
        HairFlick({47.29,2.97,153.13},{48.89,5.83,159.72},{42.13,8.73,159.67},{34.28,7.42,155.99},-YAxis,1.29,1.04,3);
        HairFlick({46.57,-3.34,154.77},{50.77,-4.47,157.83},{52.42,-.06,157.72},{49.72,.79,151.26},-XAxis,1.013,.65,9);



        TagRange(HairStart,64);
        const FVector Mouth(49.,1.37,141.4),Tip(56.69,5.28,139.34),D=Tip-Mouth;
        Sweep(ZAxis,{{Mouth,0,0,0x8c5736},{Mouth+D*.045,.36,.36,0xb46a2e},
            {Mouth+D*.26,.36,.36,0xe0a055},{Mouth+D*.265,.365,.365,0xffefd6},
            {Mouth+D*.87,.365,.365,0xe6e1d9},{Mouth+D*.91,.35,.35,0x6e3626},
            {Mouth+D*.95,.36,.36,0xff4619},{Mouth+D*.98,.36,.36,0x725348},
            {Tip,0,0,0xff832d}},12,.03);

        // Baked hemisphere visibility from Bake.cpp. 116 directions, 64 levels.
        // The lookup is valid only for this revision of the portrait mesh.
        static constexpr char CavitySamples[][129]={
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000001000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000111110000000111000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000001111110000011110000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000011100000111111100011111000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000011111111101111111111001111100000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000111111222111111122222211122211000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00011111223332211122333332222332100000000000000000000000000000000000000000000000000000000000000000000000000000000000000001111111",
            "12222343432222334444333344321011100000000000000000000000000000000000000000000000000000000000000000000000000000000011111111112223",
            "33444333344455544344553211111000000000000000000000000000000000000000000000000000000000000000000000000000000011111112222222334445",
            "44444445665544555431122110000000000000000000000000000000000000000000000000000000000000000000000000000001111111222222333444555554",
            "45567755445654222221100000000000000000000000000000000000000000000000000000000000000000000000000000011111111222223334555566666656",
            "76555565433333211111100000000000000000000000000000000000000000000000000000000000000000000000001111111112222333445555888777677766",
            "66654334322111111000000000000000000000000000000000000000000000000000000000000000000000000111111111222233444566679998887887667665",
            "444432222221100000000000000000000000000000000000000000000000000000000000000000000000111111112222234445567888AAAAA999977777654444",
            "32222221000000000000000000000000000000000000000000000000000000000000000000000000111111222222344556678999BBCCBAAA9898876544432232",
            "22110000000000000000000000000000000000000000000000000000000000000000000000000111111222234456678899AABCCCBAA999998765543333322110",
            "000000000000000000000000000000000000000000000000000000000000000000000000000111112233445667889ABBABBBAAA99A9998655443332111000000",
            "000000000000000000000000000000000000000000000000000000000000000000000001111122344556677899AAAAAAAAAAAA99975655443211000000000000",
            "0000000000000000000000000000000000000000000000000000000000000000000111122234555678899AA9BBBCCCCBBAAA9766544321100000000000000000",
            "000000000000000000000000000000000000000000000000000000000000000111122233446789AABBBBKKLKLLLLKIGEB9765432210000000000000000000000",
            "0000000000000000000000000000000000000000000000000000000000001111122334579DHJKKLLhhiijjkkhcVPLHC864322111111111000000000000000000",
            "0000000000000000000000000000000000000000000000111111000000111122358FOZfghhhhuvvvvvwvuromhXMGA65432222222211110000000000000000000",
            "0000000000000000000000000000000000000000011111111100000011135DRgptuuuuuuxxxxxxwwwwvsojdSJFA6432222222222110000000000000000000000",
            "00000000000000000000000000000000000011121222211100011137HZkrvxxxxxxxxwwwvurrqomifdZTTOB64322233333322111000000011000000000000000",
            "000000000000000000000000100000111222222221111112249JTTYgnrtuvwxxutsrpmhaTQPMKJHGGD7532222334433332211111111110000000000000000000",
            "000000000000000001111001111222333332222222457DIFDEKSYejoruvvlidXSOIFDDCAA9876544322223344444332211111111100000000000000000000000",
            "000000000000011111111122223333332222358DNMD98CHOUagknponMJHEB9999987665434432222233444333222111111111000000000000000000000000000",
            "0000000011111111122233333332222237CMWMD99ADHLSXaZVROAA97778878765544444222223333333222211112111110000000000000000000000000000000",
            "000011111221122233333322222236BGHB766678AEFFDCBA88667877788666566532212222222222121111222211100000000000000000000000000000000000",
            "11122222222223333333221224687655555677776557776687777777677765332222222222221111112233221000000000000000000000000000000000001123",
            "33222222223333322111123445665555555544466667767877677877654322222232222221112223443210000000000000000000000000000000000111344432",
            "22222222222222111123456665444555544666676786666888887654322222222322211122357743100000000000000000000000000000000001124576422111",
            "2222222222111224567776444565544545554444578ABAAAA98654322222222221112249HE63100000000000000000000000000000000001135AHD6311111111",
            "22222112245689AA987643333234333222369BEFFEEEEDDB9764322222122111126JbNA4200000000000000000000000000000000001237JaNB3111111111111",
            "122479ACCDEEEDCA864211232233469EIKLLKKKKJKJIGFD964322111111113BbmZG521001111111111111111111111111122211124BZmcG4111111111111248C",
            "EGHIKKKKKKKJHEC8532122468DJORRRRRRRQQPPOPNLHD9643211111114HjriJ521112344334333333333333344555576632124GisjI52111111122358DJMOPQR",
            "RQQRQQRSROLGB642447BIPUVWWVVVWWWWVUVVUTQNID96421111115KltkJ6212489A9A9C9A9AA9B9B9B99CBDACAEBC74225JltlJ621011112358DKQUVWXXXWWWW",
            "VVXXXVTPID8578CKTXYYZZZZaaaaaaaaZZXVTPKFA742211126MmulL6226BFEGEIFIFIHIJHKGIHHHGJGJEGEGFGD9436LmulL7211112347BIOUYZabbcbbbbbaZZZ",
            "YYYWSMFABDLUaaZabbbcddeeddddcbaYWTOJEA64322238RqvmM845FFJIKJMJMKMLMOMPLNLMMJLJNJLJKJJHG868NmunQB32222458CJQVZbccddcccccccbbaabba",
            "XTNGFJSZbaaaaabdeeeeeedddcbaXUPKEB8642234CfuvmOB8BJKPMQMPNQOOOORORNPOOOLOMPMOMOOOOKGACQnvqeG4333457BGMRWYaabcccccccccccbbcbaZXSK",
            "LPWabaZaaabcccccccccbbaYVSPKFB9654588IkvwnSNJHQOSOPNRNPNNONQNQNOONQLOLPNOPOPPQPMKPWovukI6456679CGKQUWXZbccbbbbbbbabbbbaZaYUOOSXZ",
            "aaaaaaaaabbbbcbbaaZXVSOJFC976AIOELmwvoYeVOSPUPSPROQQPQORNRPPPORNQNRPPQPSQSRTUebpvvlJABFDA8ACFKPTVXabbbbbbbaZZZaaZZZZZYWROSWZaabb",
            "abbbbbbbbbaaaaZXUQNJFB98AMXYKOnwvpdhXQURTPSPQOQQOPNQNPOOPMQMQOPOPRPSPUTWYgeqwvmNMQURE9ACFJNRVXZaaaZaabaZZaaaaZZaaYVRPRVYaabaabbb",
            "bbcbbbaZZZYWURNJECA9EXedTTpvvqhaXSVRUTVSTSSURTQTQTTSTQURTRSUSVSVRVTYYditwvnUYZdZHBBCGJOSVWYZZZZaaaaaaaaZZaZZYXUQNNRVYZaaZabccccb",
            "baaaZYXWURMIFDBBJchhYcquvtnbXUXTWUVUUUTWRVRUTVWSURVSVTVWTXTWSXVZYfqvvvocechbKDCDGKOSVXZaababbbbbbaaaZZZYXVRPKMRTUXYYZabbbcccccbb",
            "baZXURNJGDDEPfjjfiotvvqeaYZWZYZYWXWZVYUXXYZUXUZXYYXZXZWZWZXbZitvvunghhkeRHDEHLPSVYZbbbbccccbbaaZZYXWVSPMIKORTVXZbbbbbbbbbcccbaZX",
            "URNJFDDHXinolnotvvrifeeefeedbdbdadbccceadbedcedfdfcfcedgemtuvtnnnmojbLEEHKNRWYZabbbbccbbaaZZYWVUSPNJGIKNQUZbdeeddccbcccbaZYWUQMJ",
            "GDCJenrsrstvwvqnnnnmmnlmkmjlkmlklknkmlnllpmnmnlmlnmnmrsvvuttrrrohMDDFILQUWXZabbbbbaaZYYXVUTRPNJGDDFIMRYeikkkihgfedbaZYWUSRROHBAK",
            "jruvvvvwxvuuuuuuuututtrttuttutvtutuuuuuuuututuuuuvvwxwvvuuuskNDBCFJMPSUXYZZZZZYXXWWWVUROKIGEAAACFKRYgknppponjecbaYTTZfdSD8AQpvxx",
            "yxxyyxyyyyyyyxxxwwwxxxxxyyyyyxyyxwwwwwxxxyyyyyyyyxxxxyxwoVG9BDFHKMOPQQRSSSTTVXZbcaTNHECB8789ACEIOVejlnoqqqppogRbeXJB66Devyyyyyyy",
            "yyyyyyyyyyxxwwxxxxyyyyyzyyyywvvvvwxyyyzzzyyyyyyyyzyythLBBDHLMNONMMNPRUXcimnnleUKEBA867777889CGKNRWagjlllhSIIFA6557Opxyyyyyyyyyyy",
            "yyyyyxxwvvvwwwxxxyyyyyyxvuutuvwxyyyyyyyyyyyyyyyywnTGBHWbegdaZbdfikmnonjeYQIDA98766666656778ADFILMNMKFA7654457Hhvxyyyyyyyyyyyyyxx",
            "xwwuuuuuuvwwwxyyxxxwutssstvwxxyyyyyyyyyyyyyyxshQGFIOZghiklllljhebXSNJEA876668778765666667899988755444469Jcrwxxyyyyyyyyxxxxxxwvut",
            "sstttuuvvwwwwwwutrrrrstuwwxxxyyyyyyyyyyyxwqeRIDDHKNRVWXXVUROMIGEB987766799ABA88888888887776666667AGPfqvxxxxxxxxxxxxxxwwwvusrqrrr",
            "sssttuvvuvutrqppqqrtuvwwxxxxxxxxxxxxxxuphWLGDBBDFGHHHGFDCBBA99987789CDFGGGGHHIIJJIHGGFFFEEFHLSbkrvxxxxxxxxxxxwwwwvvutsqpppqqqqrr",
            "rsttttsrqpooopqrtuvvwwwwxxxxxxxxxxwvqkdWQLIFDCCCCBBBA9999999AABCMPQSVWXYabbccbaZYXXWWYadhlqtvwxxxxxxxxwwwwvvvuutrqoooooooopppqqr",
            "qrqponnnnnoprstuvvvvwwwwxxxxxxxwvtqomjeUQONLJHHGGGHIJJJKLLLMdefhjjkllmnnnmlkkkkkmnoqrsuvvwwwwwwwwwvvvuuutssrponnnnnnnnnnnooppppo",
            "nmmmmmnopqrstuuuuvvvwwwwwwwwvvuutspmlkidbZZYYZcghhhhgfdcmmmnnnoooooooonnoooppqqrrstuvvvvvvvvvvuuttssrqqponmmmmmmlllmmmnnnnnmmlkk",
            "llmmnppqrsssttuuvvwwwwvvuutttsssrrqoonnmlmopooonnmlllllllmmlllllllmmmmnnnooppqrsttuuuuuuutssrrrqpponmmllllllkkkklllmmmmlkkkkkkll",
            "mnoopqqrrsstuuvvuuuttsrrrqqqqqqqppooooonnnmmmmmmjjjjjjjjjijjjjjjkkkkllmmnopqrssssssssrrqqppoonnmllkkkkkkjjjjjkkklllkkjjjjjkklmmn",
            "ooppqqrrstttttssrqqpppoooonnnnmmmmmlllkkkjjjhhhggggggggghhhhhhiiijjklmnoppqqqrrqqqppooonnmmlkkkkjkkjjiijjjjkkkkkjjjjjjjkkllmnnno",
            "oppqqrrrrrrqpponnmmmlllllkkkkjjjiiiihhhhfeeeeeeeeeffffffffggghhijklmmnooppppooonnnnmmllkkkjjjjjjiiiiiiijjjjjjiiiiijjjkkllmmnnnoo",
            "pppqqqponnmllkkjjjjiiiihhhhhggggffffddccccccdddddddddeeeffgghijkklmmnnnnnnmmmmlllkkkkjjjjjiihhhiiiiiiiiiiiiiiiiijjkkklllmmmmnnno",
            "onnmllkjjiihhhgggggfffffeeeeedddbbbbbbbbbbbbbbcccccddeeffghiijkklllllllllkkkkjjjjjjjiihhhhhhhhhhhiihhhhhihhiiijjjkkkkkllllllllkk",
            "kjihhgggffeeeeeedddccccccccbaaaaaZZZZZaaaaaabbbbccddeefgghiijjjjjjjjjjjjjjjjjiiiihggghhhhgghghhhhhhhhhhhhiiiijjjjjjjjjjjjjiihhgg",
            "ffeeddddcccccbbbbbbaaaaaZZZZZYYYYYYZZZZZZaaabbbccddeffgghhhhiiiiiiiiiiiiiihhhgggggggggggggggggggghhhhhhhhhhiiiihhhhhhhggfffeeddc",
            "cbbbbbbbbaaaZZZZZZZZYYYYYYYYYYYYYYYYZZZZaaabbccddeeeffggggghhhhhhhhhhhhgggggffffffffffffffgggggggggggggggggggggffffeedddcccbbaaa",
            "aaaaaZZZZYYYYYYYXXXXXXXXXXXXXYYYYYZZZZaaabbbccdddeeeffffgggggggggggggffffffffffeeeeffffffffffffffffffffeeeeeddddccccbbbaaZZZZZZZ",
            "ZZYYYYYXXXXXXXXXXXXXXXXXXXYYYYYYZZZZaaabbbcccdddeeeeffffffffffffffeeeeeeeeeeeeeeeeeeeeffffeeffeeeeeddddccccccbbbbaaaZZZZZZYYYYYY",
            "YYYYXXXXYYYYYYYYYYYYYYYYYYZZZZZZaaaaabbbbcccddddeeeeeeeeeeeeeeeeeeeddddddddddddddddeeeeeeeedddddddccccccbbbbbaaaaZZZZZZZZYYYYYYY",
            "YYYYZZZZZZZZZZZZZZZZZaaaaaaaaaabbbbbbbbccccccddddddddddddddddddddcccccccccddddddddddddddddddcccccccbbbbbbbbbaaaaaaaaaaaaaaZZZZZZ",
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbcccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccbbbbbbbbbbbbbbbbbbbbbbbbb0c00",
            "00000011012222111122222222121200000000000000000000111100003333232333320000333321221122111111111111011111111111111111112222212211",
            "11110100005555444422225655444444441111111122221101000010010000444434444444000011111211111111111111000000103223221211212222222211",
            "1111116649E93125452FH6649D93234454FI7649C93234784GIA848C833369A4GHFB58C85548A94GJRE58C96658A93HMYG68C97857A83JRaG68B88857A83KVaG",
            "68B99957A94MYaF68B9A968A84MYYF68BAB868BA4MYVE58BAA968B94MYPB58BBA868A94MZG858BB9867B84MZA758BBA868B94MZA857BAA868C94MZA857BBA868",
            "C95LZA856AA9868CA5LZA8569A9868D95LZA8569A9868C95LZA856999768D96LYA857999869D96MYA85799987AEA6MYB957AA987AEB6MYB958AA987AEB6MYC96",
            "8AAA97AEA6MYC958BAA87BFB7NYC958BBA97BFB6NYC958BBA97BFC6NYC958BCA97BFC6MXC967BCA98CFC6MXB868BCCA9DIE7LXB969CDCBAEJF7LYB969CDCCBEI",
            "F8LYA96ADEDDBEIF8MYA96AEEEDBFJF8MZA96BEFEECGJF9MZA97CFFFFEILG9LZBA7DGHGHFKLGALZBA8HKLKKINNKCLZBA9KPRSTSWVRGMaCAAPYfkkkmkfQObCBCa",
            "jptuuttofTeCCFkoswwwuvspchCDJnpsvwvuvusghCDKnoqtutrtsqbdCDIjjjmomkmlgRaCCFZaacdZYcaRNYCBCRSRVWRSVSJLXCABLNNPRLNPNFLWCAAHKJMMHJLI",
            "CKUB98EHHIKEHIGBJSC97BFGHJDGIF8IQD97BFEFHCGHE7GKC97AEDCEADFC7EGC96ADDAB8BDB6DFB969DC7879AA6EFB969CA6768896DFA969C95658785EFA678A",
            "EJKJGC986646AISWWTNFA6448EMadaXVSKB634WdiieZWWWWOHGNjkjgdbZZabaZbgkjhfedccdfggijgNHNQRRSSPJEACGNQSSTTOIC8AGNQSSTUOHA69GNQSTUUOG8",
            "69GNQSTVUOE758GNQSTVUNC658GNQSTUUMC648GNQRTUTLC648GNPRSUSLC548FMPRSTSKC547FMPRSTRKB437EMQRSTRKA437EMQRSTRJA437FNQSTURJ9437FNQSTU",
            "RIA437FNQSTUQI9436EMQSTURH9436EMQSTUSH9436EMQSTUSH9436EMQSTUSHA536FNRSTUSIA536FNRSTURIA537FNRSTUQIA547GNRSTTPHA547GORSTTPHA647GO",
            "RSTTPHA647GORSTSNHA658HORSSQMFA659IMEPSUWKA7GQTVWK97FQSVYM97FOSVZPA7FOSVaSB7FPSVbTC7GPSWaSC8QYOSTUZZLEJRTVaVE9GQTVaTB7FPSVaTA6EO",
            "SWbT96EOSWbP85GPSVYK66IRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRSSSSSSSSSS",
            "SSSSSSSSRRRRRRRRRRRRRRRRRRRRSSSSSSSTTTTTSSSSSSSSSSRRSSRRRRRRRRRRRRSSSSSTTTTUUUUUUTTSSSSTSSSSSRRSSSSSSSSSSSSSSTTUUVVVWWWWVUUTTSSS",
            "TSSSSSSTTTTTTSSSSSTTUUVVWXXYYYYYYXVUTTTTTTTTTTTVVVVVUUUUUUUVVWXYZZaabbbbaYWUTTTTUVWWWWWaZZYYYYXXWWWWWXacbaaaabaXUSOOOPRSTWZaaaad",
            "ddccddcZWVTRPXdcXURQRQMHGEDDEFGHJRXbeeeaZZabdfcTLIGFITWMJJJHECA99888899ADGKVZaaIJKMQXbYODAAABEC9AFKC87666655557AGJIGHHI9ABDFHGE9",
            "666655558GH85444333335BRfbH877856655443333333346DPJDB96433337IbruhF5444LHDCBBBBBBAABCCEIPRPOONKGEBADQjuwtcEBCGLcOHGILMNOONOOPQQS",
            "UVUTTUSRPLJNalnlcJBEKagSKHHJKMOQQRSTUVTTUSSRSUUTUUVYWPMJEBBEMWZJHGHGHIJLLLMOQQQQQPOOOQPQRQPMIECCBCDFILKGGGFFFGGHIIKKKLMMMLLLMMMM",
            "LKJHGFEFFFFGGHGFFFFGGGGHHHHHHHIIIIJJIIIHHHHGGGGHHGGGGGFWUZdbTJFHNRUZaUKBAFMQUYYPC67DKQUYYM935BJQTYXL724AJPTXVJ624AJPTWUJ724AJPTW",
            "VL923AJPTWWM923AJPTWUJ723AIQTVTI7239IQTVSI723AJRTUSH723BMSUURF625FPTTTQF637IRUTTQG649KSUTTPG75DNTUOWdZXWWXVLEDJaQTUUVWSG98GPLSTT",
            "TVRF87EJVUTTTUQG9AIUbWUTTTPIEGRcTSMNRSSSTVXZZXRMMMBFNLKMQWcgdQCAAA8BEEFHKOUXKA6677GHHIIJKJKJIHGGHHLTPQQQQRSTVVUTSRQQCDEGIJKLKGCA",
            "999B679ABCDCA743344555666666644454556RPPQRSSTSSQOOOOPPCEFHIJJIFB9999AB456788864222223311112211000000010NFOSPF737ENRKA326IPRI944A",
            "MUVMC79ENC7788ADFJLKIEA86657CHOUWWSJD8A758FOWXYZbXLDWOHHPYYXXZdgfbhdZZcdbaacehiijhgggfdddefgijgQLHHKRVWUTSSPHCDIRYZVSSRNEACHQZaV",
            "SRQME9AHSaaUSRQME89FRaZUSSQMD78FPZZUSSQLD66DPYYUSSQLD66DNXYUSSQLD66CMWXUSSQLD65BMVXUTSQME65BMVXVTSQME65BMVXVTSQME64ALUXWTSQME64A",
            "JTWVTSQMD649JSWVTSQMD649ISWVTSRMD649JTWWTSRME649JTXWTSRME65AJTXWTSRME76BKSXWTSRMF99DKSWWUTSMOQIB8BJRXXVUURH86AJRXWUTSQG86BJQVVTS",
            "SRH87BJPUVTSSRH87CJOTUTSSQG88CINSSSSSQF88CGMQRRSROE99BGLPQRRQMHOG9DNXVSPF9EOXUSOD7CPZVSOC6CSbVSNC6CVcWSNC6EVbWRMC6FWaVRLOZSGKWbW",
            "UUK9FVbWUSF6CTbVTQD6BTbVTPD5BSaVSNC5APYURMB5ANXTQLIRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR",
            "RRRRRRRRRRRRRRRRRRRSSSSSSSSSSSSSSSSSRRRRRRRRRRRRRRRRRRRRRSSSSSSTTTTTSSSSSSSSSSRRRSRRRRRRRRRRRRRSSSSTTTTUUUUUTTTSSSSSSSSSSRRSSSSS",
            "SSSRRSSSSTTUUVVVWWWWVUUTTSSSTSSSSSSTTTTTTSSSSSTTTUVVWXXYYYYYYXVUTTTTTTTUUTTVVVVVVUUUUUUVVWXYZaaabbbbaYWVUTTUUVWXXWWaZZZYYYXXWWWW",
            "WYbccbaaaaaXVTRQQRRSUWZabbaedccccccZWUTSRYedYURQPPLIGGFFGHHIKSYbeffaZZZadfbSKHGFITXNJJJHDB988888899BEIMVZaaIIJMQXaYODA99BEC9AEKD",
            "76655555556AGKJHHHH9ACDEHHE9666555558HI95444333335BRfcH877856655444333333346DRJDB96433348IcruhG6444LIEDCCCCBABBABDFIORPPOMJGEBBE",
            "QjuwtdGBCGLdPHGHKMPOOOPOOQSTUUUUUUSROKJMZlnlcJCDKagTKHGILOPPRSTSTVVUUSSTTUVVUUVXVPLJEBBEMXaJHGGGIJJKLMNOPQQQQPPQRRRRRQPNIEDDCBDF",
            "ILLGGGGFGGHHHIJKLLMMLLLMNNNMLKJHGFFEDEEFGGGFFFFFGHHHHHHIIIIJJJJKKJJJIIHHHGFFFFFFGFFVGQadaVSOIFCJTaZURMFB7DOYZUQLE838MYYUQKC527KW",
            "YTPJB426IVXTPJA426JVXTPJA327LXXTQJ9328LVWTQI8228KUWTPI8227KTVTQI8227JSUTQJ9327HRUTSMC536GQTTTQH736GQTTUSJ946GPTTVTLA57IRTTUSKBNV",
            "cbNDCISWWVWZROE89FSWUUUUKKE78FRVTSSQTWKAAGRUTSSSccNEEKRTTTUWTSMLLMPUYZZXVTSSSPBAAADOZeeXRNLLNF87669DLWSNJHFEDAGFGHHGIKJIIIIJIGLS",
            "QQQQQRSUUTSRRQQQBBAA9AEHIIIIGFEC654444678BBBA98755555555665565556RPPOONNNOQRRSRRQQDCBBA99BDEHHGGFE433222234567665410000000111111",
            "110MG637ENROE624BKQMIB549HSPME97DOWUN0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000011110000",
            "00000000000000000000000000111111110001000100001111111111111000000000000111111111111122111111111111111111122221111111111110000011",
            "11222333444444444333322222222222223333333433332221111144556779ABCDDDDDCCBBA98887766556666789AABBCCCCBA87654443HIIKKMOQTUVXXYYXWW",
            "VUTSRPOONMLKKKKKLNORSTUUVWWWVTQOMJIIHHghhhiikklmmnonnnmmmmlmlkjjjjihhhhhijjklllmnnoonmlkkiiihhWNZZTNIEBCQXXRNPTQNOWXRPXffZGTXSPS",
            "VOFBQWSOLG959NWSOJB536LWTOIB425JWUPJC525HXUPKC524GXVQLE634EXVQMF844DXWQMG954CXWRNHA64DYXSOHA75DYYSOIB77EZYSOIA89FZZSOHA8AFaZSNHA",
            "8CFZZSOHB9FFZZTOJCBJFZZTPKHJIEYZSPLLRDDYZTPLKHBDYZTPMIBBDXaTQOIBFEXaTROKGMFXZTQQQSOEWZTRRQZFDWZTSQMJCDWaUSPKEBCWaVTSNFBDXaWUVRHB",
            "DYaVVWRHADXZVVWRF9DYYUUVPD8EYXUTTLA8EYXTSPH87GYXTRND67IYWSQJA58IXWSPH847JXVROG837KYVROF736KYVRNF625JYVRME626KYVQLD526LYUPKC527NY",
            "UPJB528PXTOIB428PXTOHA32ASXSNG932CUYSNG822FWYSME623HXXRLD513JYXRKD514KXWQKD525LYXRLE846QbYTPLF9CXY8ETWZefRC77ESVXehZKB6ESVXdigTD",
            "4DSVWceTE54ESVWZXJ624DSWVXTF413CRWVWSE413BPVVVSF512AMVVVSF5129KVWVRG6227IVWUQG6227HVWUQG7226GUWUQH8316HVWUQH8315HVXURI8215GVXVRH",
            "8215FVXVQG7214FWXVQG8324FVXUQH9434FVYUQIC754EVYVRMLE54DVZVSPPJ34DVZWTOJA24DUYWTNE634DUYWTNE764DUZWTOJDB5DTZXTQUPA4DTZWTTaV43CUZW",
            "TRND33DSYVTPI833CRXVURJ944DTXVVTMB45EUXVWVNC45FVXVWUMB36GVXVVTJ937HVWVVQG727IVWUTNE528JVWUSKB428LVVTQI8229NWVTQH722AOWVTQG622APW",
            "VTQF613BPVUTQF512APVUTRF513BQWVURF513CRWVUSF513CSWUUSF513DSWVVSF414DTWVWTF414ETVVXUF415FTVVYWG315GTVWaYG316GTVWbZG316GTVXcaG316G",
            "SUXdbH327FSUXdbI52AIUWYdbK86XO4MWTE45NVRD34LVRE44JURF43HURG53GVRG63FURH63FUSH63FUSH63DVSG62CVSH62CVRH64CUSJ96CUTPI8DVUWSXXWWYNB4",
            "5McbC5225DMQPKA4127HOQNHB524BJPQNHYYWM934BJPTVKA326FNRSSE723BLSSQMWLcZTTYWD78JbSQRPIHEMZJLOOJEA7AFKMPQNKGC8EGMQSVZaRAAGORUZbSG69",
            "H8HRUPD315GTURC315MUTOB317TgEMRRKGFBGOSUZfdIIRTXeiaFKTTWSMB8CSPLJKLMORTTSRTWXW7679BDJVcaNHFDB923457AIYfaIA8543233446DSgYF64332BY",
            "baZYWVVVWXWWXYZaPOMLKJLQWYRLJLOQBBA9AAEMWVJB9ABB2222346DJI9432225000000000000000000000000000000000000000000000000000000000000000",
            "00000000000000000000000111110000000000000000000000000000000000000000000000110111111111100000000000000000000000000000000000000000",
            "00000011111111111000000000000000000000000000000000000000000000000111111111000000000000000000000000000000000000000000000000001111",
            "11000000000000000000000000000000000000000000000000000011111000000000000000000000000000000000000000000000000000111110000000000000",
            "00000000000000000000000000000000000000111110000000111111000000000000000000000000000000000000011111110000111111111100000000000000",
            "11000000000000111000011111111111111111100001111100011111111111000000011211111111221111122111100000011111111111111111111111111112",
            "222211112322122222111110001122223333444444333333222223333333322334433443332221111145556789ABCDDDDDCBBBA998887777677777889BBBBCBA",
            "A987654443GIJJKNPRTUWXYYXXWVVVUTSPOONMNMLLLLMNQQRRTVVVVUTSQOMKJIGGghhiijjllmmnnonnmmmmmmlkjjjjiihiihhijkkjkmnmmmmmlkkiiihgWQCAFJ",
            "NRYaNJRWTPRWYQZffYPQWXLIOSONQWWD6AEJNRWS835AINRWO624AINSVL514BJOSVJ425CKPTWH326ELQVXF337EMQVXE348FMQWYE459GNRXYD46AHNRXYD57AHOSX",
            "XD77AHORXXD99BIOSXXDBABIOTYYDC9BIOTYYEDBDJOTZYEGHIKOTZYEHNJKOTaZFEFHLPTaYEBBHNQTZXDBBHOQTZXDEGMQRTaXDISRQRTaXEPZPPRUbXEIIKPSVbXE",
            "BCKRTVbXDBFOTUVbXCCHRWVVaXDCITWUUaYEBITXVUZYDAGRWUUYYDAENUTTYYEAAJQSTXYG87ENRTXZG86CLQTXZH86CKPSXYI86BJPSWYJ749HORVXK738GNQUXK73",
            "7FMQUXL726DLPUXL625CKPUXL725BJPTXL824AIOTXO9239HNTXQB238GNSXSD327FMSXTF326ELRXVH416DLRXWK415DLRWXK516ELQWYK549HMRWYMABHNPTYYXYA5",
            "8MffaXWJ77IbjeYVTH8EUfidXVTG78GRcbWVTG537IXZVVTE425GVXVVRD414FTVUUQC314FSUUUPB215FRUUVOA215GRUVWN8116GQUWWJ7126GQUWVJ6127HQUWVI6",
            "127HRUWVI6128HQUWVH6138HQUXVG5138HQUXVF4138HRVYVD4138IRVYUE425CKRVYUE43BJMSVXUE44CKOSVXUE439GNSVXTE437EMSVXTE427FNSUXTD43AJPSUXT",
            "D46LVTTUXTC4AUYSTVYTC47EJOTVYTD439HPUWXSD33AKSWWXSD34CNVXWXTC45DPWXWXUD45DOVWWXUE55CNUWVXUF54BKSVVXUG648GPTUWVH735DLSTVVJ724AIRT",
            "VVL8349IQTVWN9338HQTUWOA327HQTVWPB326GRTVWQB326FRUVWQC425FRUVVQC315ERUVVQC414ESVVVQC414FTWVVSD514FUXVVSE513FVYWVSF613FWZWVTG613E",
            "XaWVUG613FYbWVUG613FZcXVTG613HacXUSG625IbdXUSG969MddXVTGXL63BQVO43CQVM43EQVL34FRVK35FRVH35GRUF35GSUD36HRTE36HRUE26HSUD26ISUC26HS",
            "VC38JTVC5GPUVB7OWUUBVYXbbM54CTZWAJPQNH9313BINQOI9314DJOQOH9436ZYUUTQKD648LKPRQME634BGNQSRJ9338WOaKB8FXXSRXZWLFKKNPRVLF868DKPPNKD",
            "47FMQRPMG88PZaXTQMD79KUaXTQLG7K6129MTSG513DRUSK515FRTSRgE7BHNUSNFFahdXSNLJdgbWSRLCGKRUTTDSOVWWUSQRTSQNLKKK8ABCEFKVbYMFCA8733457A",
            "IZfYHA7533333347FZgSC64332BYaaZYWVVVWWVWWXYaQQOLLKPXYSMKKKNPCCB99CKVWMEBAABC222236DKJB6432225EGC9754433333333322222235AA53358Ilu",
            "vvvsXWVJBJJ9CJ98H76E74B8487356256247224227427437738A48D5AF78HAAJAEMENRUovvwwsPA53449B742111111223333455678BCDEGFC965543333333332",
            "2222246AA7458EQjsvvuoYTJ8685455345245234223222112212211112212212322432433543564564778DMZqvvvvkMC8556AB74211111122333345567AGFFFF",
            "EB97654343333332222222469B989EOYhruuurneG4211111010011011000000000000000000000000000100101100111111124DZjtvvvscRJD98ADB632111112",
            "22333345679JRKHGGDB97655443333332222112358BDDGNUWbjnrttoS92110000000000000000000000000000000000000000000000000000000014FWltuuslc",
            "VQKFDFE94211111122333344568FXdSKHFDB97665444334332221112346AEHJLJIKOVgjhVC411100000000000000000000000000000000000000000000000000",
            "000000138IajljaQLJIJIGGB6321111122233334567BRjlbNHFDB987666544454432211123458CDDB878AEIJHB63110000000000000000000000000000000000",
            "00000000000000000000001124AHKKIDA889BCDB75321111123554434567EapqhRKGECA887776544567632111134467765433466664321110000000000000000",
            "00000000000000000000000011101110000000011235777654344578643321111126A97544678HgsslYPHFDA9999876556AFA421111234444322222222222211",
            "100000000011111111110000000000000000000126633762111000001112333322222234433322111124CLIC755678JisspfSMJEBBDGHEA8669MTH8211112333",
            "221111111111221110000000001111111111100110000000000000113BSH8GUE4211111111111112111111112223321111139QbXPF86679KjssrjYcRIDGQaaRJ",
            "D99KhkXD321112222111111111111111110000000111221111211101110011000010001127RhNFZgI52111111111111111111111112222211112ARlrohUGA88A",
            "LkssronldPKVkpniYLEGbsshG42111121111111111111122111000000111222211221111111101100011000113EfnSMjkJ622111111111111111111111122222",
            "21128TnwwvriTJDABNkrrrrrpkaWkstsqkZMQmuukK73211111111111111111122111100011112244222321111221101110011100125LoqYUnlM8321111111111",
            "111111111111122222114MnwxxxvrjZNFEOjqrrrrqokjqssssqjZgrutmUB3211111111111111111111111111111122497223322211211111100111100128Xtsf",
            "drmPA421111111111111111001111112221129cvyxxwwusmcPKPjqqqqqqqpqsssssrpnrtttqeF42111011111111111111111111111111237JA45642221121111",
            "110111111112ChvunounSC42111111111111111111011111122112ElxxxwwvvusmdQTkpppppppqqrrrrrrrrssstsiH5211111111111111111111111111111223",
            "CQHCHC63332222111110111111113GlwvtuvpWE63111111111111121111011111122114LpxxwwvvuutrkaamooooooopqqqqqqqqrrrrssjL83211111111111111",
            "11111111111111225GYVUYM94454432112211111111114KoxwwxwqbH83211111111111111111111111111117VtxwwvuuttsrokjooonnnnnnooooooppppqqrrlW",
            "G83211111111112222332111111111235CRjknnZE8CHFB53333321122222129UswwwwvreOE843211111111223333222211111112Cgvwvvutssrrqpononnmmmlk",
            "lllmmmmmmnnnoopoiYG73321111125ADEFFFE95433332336CLYlrtusiMMdjgPDBEGFEA55667644BTovvuuuurmeTKFA5332233346CFFFFFFEA41001114Pqvvtsr",
            "qqppooonnmllkkkiiiijjjjjjkkkllmnoniWJFEA63239GTgjjjjidOIGFFDA9BGQckpssttslYkstpgUaijjeNGGIKPJDHcpttsssssrqnjgZMGC88AEGHJSgjkkkkk",
            "gRD511112DjuusrqonnmmlllkkjjiiihgfggggghhhhhiijjkmnmjhigSKFFMfmruuuttsokjiigYRSbinqqqqqrrrporrrqnmprsrngZbikkfVjrssrqqqppppppolh",
            "dRNPYgijlpttttuuurjTC53338Xrsrpomlkkjjjjiihhhggffeddeeeeeefffgghhijlmnprpljjkpuuuuttsssrrrrrpmkmpqqppooppqqqpppppopppqqpnmoqqqnn",
            "rrqppooooooooooooljjlpqrrrsssssttutqhOGFFFPmrpomlkjiihhgggfffeeeddccccccddddddeeffghiklnpqrrrssssrrqqqqqqqqqqppppppooonooooooonm",
            "mnmnnnooonnooooopppoonnnnnmmnnnnnooooppqqqqqqqqqqrrrrnihhhhmqomlkjihggffeeeeddddcccbbabbbbbbccccddeffghiklnoppppppoooooooooooooo",
            "onnnnnnnnnnnnmmllllllmmmmmmmmmnnnnnnnmmmmmmmmmlmmmmnnnnoooooooooooooooooooooonljihggffeedddcccbbbbbbaaaaaaaaaabbbccddeefghijklll",
            "mmlllllmmmmmmmmmmmmmmmnmmmmmllkkkkkkkkkllllkklllllllllllllllllllllllllmmmmmmmmlllllllllmmmmllkjihgfeeeddcccbbbbaaaaaaZZZZZZZaaaa",
            "aabbbccddeffghhiiijjjjjjkkkkkllllllllllllllkkkjjjjjjjjjjjjjjjjjjjjjjjjjjjjjkjjjkkkjjkkkkkkkkkkjjjjjjjiiiiiiiihhgfeedddccccbbbaaa",
            "aaaaZZZZZZZZZZaaaaaabbbcccddeeefffgggghhhhiiiiijjjjjjjjjjjjjiiiiiihhihiiihhhhhhhhhhhhhhhhhhhhhiiiiiiiiiiiiiiiihhhhhgggggggggfffe",
            "eedddcccccbbbaaaaaaaaZZaaaaaaaaaabbbbbbbbcccccdddddeeeeeffffffgggggggggggggggggggggggggggffffffffffffffffffffffffffgggggggggggff",
            "ffffeeeeeeeeeeddddddccccccccbbbbbbbbbbabcbbbbbbbbbcccccccccccccccdddddddddeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
            "eeeeeeeeeeeeeeeeeeeeeeeeededddddddcccccccccccccccccccccccWXXZaceffffedcbbcdeeddcccbaaZZZYYYXXXXWWWXXXXXXXXXXXXYYYZbbcccbbbbbbaaa",
            "bcccdddcccbbabcdddeddccbbaaaaaaaXXYZbdfggggfdcccdeeeeedddcbbaaaZZZYYYYXXXYZZYYYYYYYYZZZabcdccbbcccccbbcdddeeeeeeddccddeefffeedcc",
            "cbbbbbbXYZbdgiiiihgffeefggghggedcbbbbbbbbaaaaaaabaYXWXXXYYZabccdddaYXYadedddefeddcdeghhggfffghhihhhggfeeddddccYZbegjklllkjjiiiij",
            "kllkhdaYXXWXZaabdeeeefeaSNLKLMOQSVYdeecaUNKJLRWXWXehgYTQQRZikkkjjjjklllllkjjihhggffeeZadgjmoppoonnnmmnpponicXURMJILOQSYdgggiiZPH",
            "DBBDFHKOSWZaaSKEBAABDEFGMZcYJCBBGWdhmnnnnopppppponmlkkjihhggacfjmprssrrrrrqrsttpdMECBA99CJOQTYbddekfVD8768ACGIIJJKLKHE966655678D",
            "IIE86458DJbjnpqqrstttssrqponmmlkjiibdhlprtuuutttttuuusbE533333469BDKUZbejlZG75568BFKLIGEDEEEB7432223457A986322249IXhnstttuuuuutt",
            "srqponmlkkcfjortvwwvvvvvvvvvnK422222223446ADFJXgbIB8679DJQRNHCA9BBCB732111234688752111238EOistpkknsuvvutsrqponmlleglqtvwxxxxxwww",
            "wwvjF311122224676679EKMIEDBBEJQWXPHC9779ABA7310111235776311111235EYjeNGIXjqvvvuttsrqponnfinsvvtruxxyxxwwwuiE2112235AINIFCCDFIIHH",
            "HHMSafeWOLJHFB9ACB84100012246653100111138EIC647DMgqvwvuutsrqpoogjptulXYkrwyyxwwwuiE322359KdkkgWONMMMMMMOScmpqpnmlliZNJLJFA620000",
            "12477631001111246653223ANgqwwvvutsrqqphkpsjLBFRlxzyxwvvuiE3346CRkrsrokhcXXWVUTWenstttuuuusolljYOIA31000124676310011212345542114A",
            "NlwxwwvutsrqqhlohJ67JeuyzyxvuuuiF446BLfpqqpponkjjjhcachorsstttuuuuuurleWJ831001368972000255323466521115ImxxxwvvutsrriljM77Livyyy",
            "xrssutiI869GSiooonnnnmmmlkiiiimqrrrsstttttttqmhWG720128GID93002CND634578631136KnxxwwwvvutssjkZB6JkwyyyyvoprttmXJDEJUimmmmlllllkk",
            "kjkklnpqqqrrsssssssqomiUF5119WhZPF4118ZhQD656DE9539FITrxxwwwwwvuuukiL7FhwzyyxxvtsrrsrmfPLNVhllkkkjjjjjjiijjlmnoppqqrrrsssrqnnojT",
            "D45QnsqfQ812DgpiOD9FYQIBGellpwxwwwwwwwwvvlgGCbuyyyxxwvusqqrssohUSXhkjiiiiiiihhhhhhjklmnopqrrrrrrrqnnrrjPA9PnvuneB23EfrphPLZnjbRj",
            "vwvwxwwwwwwwxwwwmfIRryyyyxwvusqoprsssohYcjjihhhhhggggggghhijklmnpqrrrssrqnnrvsfKDMltuqhB35EXntpkjqtroqvwwwwwwwvvwwwxxxxmgSmxyyyy",
            "xvutrpooqrrrqlchjihhgggggggfffgggfhghilmmorrsssrmnsvtiWMRiqtpX79DJRhqtstttttuvvvvvvvvvvvwwxxwvnlnwyyyyxwutsqonopqrrplgjjihhggggf",
            "ffffffgggggffedcillorsrmnnjXJNbedpshF49SaUZkqttsssttuuuuuuvvvvvvwwwqmoruxyyyyxwusrqonoppqqomkkjihhgggffffffffghhhhgfdbYVSVfklmlf",
            "ND65FblpmoS82ATijZakoqrssssttuuuuuuvvvvwwvoTqsvxyyyyxvtsqponnoppponlkjiihhhfedeeeeefghijihhgeaVPNOORdbK83129OgmqkN516Ifmkbadmprr",
            "rsstttttuuuvvvvwvoYqsuwyyyyxvtrqpnnnoppponmkkjiiigddccdeeefgijklkiijgbVQMJMRMD62114BKbleE3129NhnlbZgorrrrrssttttuuuvvvwwrlqruwyy",
            "yywvtrqpnnooppponmlkkjjiecccdgheefgikmnmjijkkfaVQPPLF721024AKWL82013DTkolcgnqqqqrrssstttuuvvvwwtmnpsvxyyxwusqponnoooppponmllkjhf",
            "fghjjiihggiknoonifhijkfbZWTK8200136CGA620026HamokjnopqpqqrrsstttuuvvvvqbginuxyxxwusqponnooopqpoonmlljgfghkkkkjjhhhknprqohYWbghih",
            "eaQB2001358A7520013AMckmlmooooopqrrsstttuuvvuiMSQgqvxxxwusqponnnnoqqqpoonmlgddfikkkkkjiiiilorssofRNOTZcccW81002357874100126EPZgj",
            "mmmmmnopqrsssttuuvvpTCDGShqwxxwusqppnnnnoqrqqpponjbZadiklkkkjiiijgmmputpfPKJKMNOD30012357774100125AHQYfjklkkkmoqrsssttuvvtcE779E",
            "NgpuwwusrqpnnnnprrrrqppneXWYdiklkkkkjiiiiaXjqstrkZOMOKD51001236AFF82123569DKSbgijihiloqrssstuuvvjI74778CJapvwusrqononnqsssrrqpla",
            "UVXbhkkkkkkjiijieVZjmvxuollkUF5100125EVgXIDDFKKEBDIQXdhiigginqrssstuvvoO843A8769KgrvusrqononnqstssrrqlYTTVZdhjkkjjjiijkjinruwwvu",
            "utqfMA31015HgrsmjgjmmfOFFJPWcghhfdfmprssttuvtZB532EA755BQluutrqononorttssrrqkWRSTWadgiiijihhijlprtuvutttsrkcK9314FgsttssuvvtkRJI",
            "LQWafgecaelprrstuvvjG6433HD8645GdqtsrqnmnmostrqqqqphVQRSUXadfghhhhghiloqsstssrrqpmjbJ94CarsssrsuvushSMMPSWbeddbafkoqrstuvpO84332",
            "MK9743ANjrssqollmpstpmlnnldUQQRTVYacdffgfffhjmoqrsrqqppnmmleKDRnsrqqqrtttqfUQORUYbccbZZejnoqtuutbD64333RQB8424FYmqrromikottrlhgh",
            "eYTRPRSTVYZbddddddfhijmprqqppomlnroeNdorqpppqsttpeXSRTWYaZaaYYcgilrtutjJ853443UVEA4139NdmqqpnigmrusmfZYXVRPNORSUWXYaaaabcdedbemq",
            "qqpoollostkPTkqqoppqrsspgZUTTXXXXZYXWabfotutkNA644444WaFA4126FSempqqkddmqrofYURQONMNPRSUVVWWWYYZaZWUVhorqppolmptufFJdmpoooprssph",
            "aWUWUUTWYWVUWXgqtskQC7544344cdGC4124BLVfmprmdXainmgaTPNMLLLNOPRSTTTTWVVWUQMOYmqrqpomnqupP8DOelnnoprssphbWUUSRSVVTSRTXjrqiSF85333",
            "344iiJD51138FMUdlonjURVcedZSOLIJJJKLMNQQQPQSSSSPKGJRhprrqpnostfD58GRckmmoqrrmfZVTRQQSTTROQSblnfTH963322344nqMF41136AGLUaflkYONQT",
            "VUSOKHGGGGIJLLMMLNNOONKFDGNcorrqqnpsnM647DLVfijjmpnicWTQPPQQQQNOQUdhcSIB64222248EsiPG411247CGLQUcigSLJKLNNNJHGFDEGHHHIIJLKLKIDBB",
            "ELanrrqqoqqYB447CJSaeedgkieYTQOOOOOMNOORVbZRIB7422226ESiufSH3112369CFILPZgeSMIFGIHGEDDCDDDDEEFGJKJIFA89DLamrrqqopjJ6448DJQWaZXae",
            "dZUQMLLLLKLMMPRUTOGA642223APhrvvgWG31123469CCDGMTdfbNHECBCBABBA89ABBBEIJHFD879DNakopoonmYC5459EKOSVUTVXWSOLIHHHIIKLNPQNJD8542125",
            "GcrwxwvgXI41112357AAACDGNYdYNGCA87798767889ADGHFEA779EOYgjjhhhcMA556AEILOQPOPPOKIGDDEFHIKNPOKFA6542139PlvxxwwueYQ742223479AAA98C",
            "HORPJEA766664455789DFGGD856AGOVYYYXZWRG85679DGJJKKJIIGDCBAADFGIMWYOF9544336GbrxxxwvvraZaJFB8779BEGDC9657ACDCCA75544334578DKPPMF8",
            "78AFKNOPUWWTLD75558ADEEGGFECA97789DEGOfolVH8558BGUmvxxwvvutaYZdihXQOPPQVVOKD6323445654443346AFINajmjdNIHIJLOPTbjnmdPIB65669CGKNO",
            "OKE866568EKTjruqiUKIMXhntwwwvvuttsXWYdrrpnnnnoppjaME622112223347CGOdjknqrsqljkllmmmmorttsmicMGGGHKUhmnnlfPHECCEKXjprsusqmlmptvww",
            "vuutttssrVWYeqtvvvvvvuuqidUHB7434469DJVglpttttsrsqpsuvvvvuuttttsrqolkllmosvvvutokhcbdinrtsrqsstuvwwwwvuttsssrrrqVWYgqtvvvvvuuurl",
            "kieSFA9AEKUelruvuuttsrrrpqtvwwvvuttttssrrtuvwwwwwwvvuustsrsuvutssposrtvwwwvvutssrrrqqqpbeilljeYTSSSTVYchmpolfYTSRSTVZekpnhedZTRR",
            "STVafleIEJaaTSRSTWbghJ44FcbUSRSTWbgcD24IddVSRSTWcgZA25KeeWTSSTWcdO715LhfWTSSTWcXE417VmgXTSSTWbNA43InqhYUSSTVUHD7EkvriYVTSTUNVQKf",
            "vvpgYVTSUVZfgjrxthdYWUTUXdgfapujVYYWVTUYcRORihPKTXXVUUVQIGMSKCCKTUUTTQKDCCB756BJLMONKFB8532249GIKMKHDY8XbgjkifZTSSRSTVaejnolhZTS",
            "RRSTXbgnqrojbUSRRSUYdjpstqlcVTSRSVZekruuqmeWTSSSVagmtvonnfXUSSTWciotoSingXUSSTXdjpoUHelgXUSSUZflnW99RihYUTTVahlcA25MggYVTTWbhZD2",
            "15MdfYVTUWbbC5116JWcXVTUXYK84115FQXWVUVWTF83115DKRTUUURLC62015BFMRTTQMG9420148BHOQQNJD73101357EKNMKGB63100247EKLLHE95X7YeillkiaU",
            "SSSSTWbhmnjijaUSRRSTXckkaOflbUSRRSUYfiOADaidVTSRSVageF48JffWTSRSVbgeE33EegXUSRSWcheD22CVfYUSRSWcieD217HdZVSRTXdifD213BdZVSSTYekf",
            "F423AcZVSSTYfkfMF73AZXVSSUZfichfC38QUUTSUZfYboiC35JSTSTVXWQXgaA34FPQSTUTPKNSN734EMOQQQNIBBCA423BIKMMLHB74321128EHIIGD941100016CF",
            "GGEA6Z3ZdhkkifYTSRSSUXbfjmmkgZUSSSSUYchlponjcVTSSTVZejnrrqmeWTSSTVaflqttsphYUTSTWbhnrvvurjZVTSUXcinomptslaWUTUXdigPKZjombXUTVYdd",
            "PB8CKeibXVUVYdTI7228JYZYVUWXWOD51027IWXWUVVSHA31013DTWWUUSMF720002BNTVUSOJC620002ALRUTQMGA5200029KPSSOKE95200029JOQQOJE95100029K",
            "NPQOJE9410013AJMOPMICXAZdhkljgZUSSSSTWbgloomiaTSRRSUYdionnnjaUSRRSUZdknZfgdZUSSRSUZflkOILPWUTSRSUafmjNDDMWVUSSSVaflmaFBLYWUTSSVa",
            "flphFBMbYVTSSVaflriEAMdaWTSSVafmqdB8LfbXUSSVafmnR66IfbXUSSVbgmiG34EdbYUSTWbgkZ922BZaXUSTWbgdH5129VZXUSTWbYNA413GZZXUSTVXPH943BUZ",
            "WVTSTURNG954AFMSSSRSSPJD8447CLRSRQQPLYGZdhlmkgZUSSSSUXbflppmhaUSRRSUXcimmijjbUSRRSUYeiaJJbgcUSRRTVZeeL68IccUSRSTWafcJ53CXZUSRSTW",
            "bfdK527HXVSSSUWbfdL623BUUSSSUXcgfRD649LSTSSUXcgihVF77FRTSSUXcglplXC6EQTSSUXcgkprjJBEQTSSUXcefiqpdHERTTTUXaZYXioiKEOSSTUUWURLRebL",
            "EKOQRSSTPJDGNOJDILNQQQPJE98AABBFILOONLGB754458EHJNNLIY9WafjkjhaUSSRSTVYdimnmibUSRRSTWbflprpkcUSRRSUYdiostrmdVSSSTVZekquvsneVTSST",
            "WbgmrqrsofWTSSUXcinkUgnofWTSSUZekkPEJiogWTSTVagkfI6CckgXUSTWbhleF47KefXUSTWcikaD33CTZVUTUXcieRB326CLTUTUXbeVK93125EPTUVXZYOF6312",
            "4CMRTVWWSIA42114BKORUTRMC731113AJMQRQLF9631013AILOOMHC9521013AHKLLJFBX7WbfilljbUSSRSSUYdjmoolcUSRRRSVahnollndVSRRSTXdllYNekeVSRR",
            "SVZhkSB9LgfVSRSTXdkhI44HfeVSRSUZhnc913HfeVSSTWckjG203HgeVSSTXemZ8103JieVSSUYfiI5105SmeVSSUYcRC401GlqeVSSUYWKA317frodVSSUWQG822Ej",
            "mgaUSSUTMD723EdbVUSSSTQKC523DQOKNQRRQNIA4138CBAHNOONKE72112345DJKJIE941000124AFFEC951Y2ZdgjkjgZTSRSSUXbgjmmlhaTSRSTVZeimppnjbUSS",
            "SUXbglprrplcUSSTVYdjorttrmdVTSTWagmquvupkeVTSUYciosvskXfeWTTVYdjptnREGadWTTVZelqkK53APaWUTVafmjP5116FUVUUWafjQ91013BNUUUWacWA410",
            "028JSTUWZVH8310026GPRTWVOD8310015DNQSURJC8410013ALPRSNJC8410013AKOQQNJC84100139JNPPMIC73100129JMNNKGAX9XaeikkibVTSSSTVXcglnnkcUS",
            "SRSTVYdjoqqmdUSRRSTWagmnoqndUSRRSUXdiiTdmndUSRSTVZgiXLMjndUSRSUXcjlfKOnncUSRTVZfljcQirmcTSSUXbhWMIbnrmbTSSVYbXK99JjplbTSSWabSA32",
            "DclkbTSSVbaJ4119PhjbTSSVbVB4115JehaTSTWXL96214FWbYTSTVQJC7414COVWTSTTRLDB634AJQVTSTUTPIG956AIPTSSUWWTNLC78DKOSRSUYYVQYOTVYZaaZVS",
            "SRRRRSUYbdeddYTSSRRRTXcgijjidVTSRRSVZfknoonhXUSRRSWaioqnjmlZVSRRSXbkpnRMcfWUTSRTXclpcA8AEOTTSSTXclgE2117LTSSSTYdfJ41015KQSSSTZcU",
            "A30005JPSSSUaYG620005IPTTTVaNB410015IPTTTUSI9310017LPSSSRNG720001AMPQQQPKC410002BLNNOOLG9310013AIKLMLJD72100116FHJKKIB72000015DG",
            "IJJGAT6UWXYZZXUSRRRSSTWXXWYaaVSRRRSTWZZRLQYaXTRRSTVYddLADLVXTSRSUVafdE35BLWTSSTTUabS6126JWUSSSRRVD61016IXUSSSPLB310015HWUSRRMF62",
            "00015FVTSRQKD5100014DQSRRPJB4200013ALRRRPIA42100138JPQQOIA52100027HOQQOHB53100026ENPPMGB63100015DLOOLHC64200014BKNMKGC74200014AJ",
            "LKIGC73100014AHJJHEA5T6SUWYZZYWTSRRRRSUWadeecYUSRRRSTXagjlkhbVTSRRSVafillggdWTSRSTXceVaJNefXTSRSUYdbJ95GegXTSSTWadWB22EdgXTSSTXb",
            "bO822DWcXTSSUXcXI6118HYXTSTUYaPG5114EYWTSTVXULE5115GaWUSTVVQKC4118RdXUTUWVPGA412BSbXUTUWTLC73129HWVUTUUNGA52125BLRSSROID7421236E",
            "NPPNKFA6210125CKMNLIC83100135CJLLIFA5T8dggiifcWTSSUWZcgaYijfdWSRSWYZbDCHbTcdWSSTWTJ9229GHbdWSSTTH830134DadWSSSMC620002CacVSSRIA4",
            "10002DacVSSQG8310015KfcVSSRG831003IfjbUSSRH931005MiiZTSSSLC41004HeeYTSSUUF51003DVaYUSTWXK92003ANWXUSTWaWE41139KTVTSTXdbK9224AKRU",
            "TSTXefZE525AJQSSSTYfjbE225BINQRSTYcbM6126BHMOQRRQOI93YDdcZZadeXTSSUXZcXKFFMcgYSSTWadbC957IehYSSTYddMVH97LghYSSUaghhofHDamhXSSUbh",
            "mtvnUMimgXSSVciouvrZQgjfXSSVcintvoKDQefXSSVbhntue85EZcXSSVbhmsjE229LXVSSVaglnD4014DLRRSUafeL720137DNRSUZaQD410026DOSSUWRJ941025E",
            "PXTSSRNH8425BLchaTSSQNG89GQfmnjaTSTVRLFjkprpmhZTTVYacmrsrqnkfXTTWaejpXefikjheaVSSSUWZdmpqmgfcVSRSVZdkrusbYgdWSRTXbhpsunSbgeWSSTX",
            "ciorsdJTfdWSSTXbhoqmIBQedXSSTWagnpc99OcdXSRSVZfmiH47KbdWSSSUYdkXB35GYdXTSSTXbeK824CUdZTSSTUWQG7229OaaUSSSSRME8315HSYUSSRSQKG9313",
            "AITUTSRRPLHA5237DPTTSSRQMKHFEEGLSVUSSSSPadhklmniYVTSSUafmruwxvmaWUSTVagnsvxxvmaXUTUXcXjbfghgebWTSSSUWZggijkjfZTSSTWZdUVYcfeebUSS",
            "TWYTTPKGFIXaVTSTWXVQH8437GTWUTTWXUZMA2127MWWUTVYedYF3113DXYVTUXddZI51019ZaWTTWabXK61019bcXTTUYYWK72119cdYTSUXYXK86319acZUSTWYXNI",
            "M929TbZUSTVXacheC4FZdaUSSVXcineJLhjfaVSSUWbinmlqtlfbVSSTWbhnruwtjfbVTSTVaglprqkecaVTSTVaeijhcVXYXVTTTWZXZcfgfdZVTSSSTVYcgjkjhcXU",
            "TSSUWaejnpomhZWUSTUXbfkqssqlcZVTTUYaekruvogcbXTTUXZekrulKHZbZUSTWYdkqnJ49UebUSTVYdjpb829chcVTTVXcjjK41AeidVTTUXcicK829ZfdWTSUXci",
            "kdB28PbbVTTVYdkpb716KSYUSTVYdjfG215GOUUSTVYbZJ6116GOVUSTVUSLB412BOXaVSSSROIB54BRefbVSSSROJDBGVjkgcVTTTSOKJNWgnkgcVUTTVcefdbZYXUS",
            "RSUWZdfYUUUWZWSSSVYbeNMWYWXaXTSSWXVMBBDEFPaZUSTVSKB63236HYZUTTTNF842012AMXVTSRMF8420015COTTSQMG85210026GQSRRNIA6310014COQRRPKC74",
            "10013BLPRSRMDA510002AKPRSRNGD7210029KPRSROJF831002ALQSSRPLGA42114EPTTSRPLIGCA7AHQYYVSRQNXXWVRgnleaVSSTYcfjknrqldaWTSVYbfjifeccaZ",
            "VTTVYWcXadhjjhcXUTSSTVXaejlmkfZWUSSTVWafkoppkcYVSSSUWaelpsspgbXTSSUVZelqtumgdZTSSTUYdkqtkLZcbUSSTUYdkpnK7IXZVSSTUXckob92AIXWTSSU",
            "XcjjL415EVVTSSTWbidF314BITUSSTWbfUC3148JWUSSTWacRC414BWZVTSTWadWJ937LeaVTSTVafgbKFNgiaVTSTVahllkmmniaWTSTWaglqtuqniaWUSTWaglpsuq",
            "mibXUTTWbglpstpmiaXVTXgUXacccbYVUTSSSTVYceggfaWWUTSSTWaehjhcVVVTTTTUXcggcQIFLNQTTTVXccSIB86EHNRTTUWbbLA6439CJPSSUWaXJ953269FMPRU",
            "VVQHA42147CJNQTTTOJA42135AHLPSTTPJA421249FKPSTTRKA421248FJORTURJA521248FJORTTOHA521259FJORSQLGA52146AFJNRROJFA53268CGKNRRNJF9544",
            "79DHKORQMIEA767ADGJLOQPLIFC99AEGJMOQQUQVPNUSVXXWWWVTDDDCCDEEFEEE8764456666784322122223343221111111232211111111221100000000110",
        };
        if(int32(Portrait.size())==36733){
            for(int32 I=0;I<36733;++I){
                const char Ch=CavitySamples[I/128][I%128];
                const int32 Level=Ch>='a'?Ch-'a'+36:Ch>='A'&&Ch<='Z'?Ch-'A'+10:Ch=='_'?62:Ch=='-'?63:Ch-'0';
                FColor& Dye=Swatches[0][PortraitStart+I];
                const double Occlusion=BlendAt(Level*.0175);
                const double Weight=Dye.A==32?.36:Dye.A==64?.53:Dye.A==192?.26:.13;
                const double Fade=Weight*Occlusion;
                Dye=FColor(uint8(Dye.R*(1.-.964*Fade)+.5),uint8(Dye.G*(1.-Fade)+.5),
                    uint8(Dye.B*(1.-.787*Fade)+.5),Dye.A);
            }
        }
