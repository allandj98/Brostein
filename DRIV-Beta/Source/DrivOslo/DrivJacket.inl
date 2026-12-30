// Trim sits on the animated triangles of the jacket, including their relief.
// Anchor weights are constant for the complete cycle and all bike fits.
struct FJacketTrim {
    int32 A,B,C;
    float WB,WC,Offset,At;
    int32 Section=1;
};
struct FHighCollar {
    int32 A,B,C,D;
    float WB,Row,Offset,At,Radial,Axial;
};
std::vector<FJacketTrim> Tailoring;
std::vector<FHighCollar> Collar;
std::vector<FRelief> AnatomyBias;
int32 TrimStart=0;
void CutTrim(const FDrivMotion& Clip,TArray<FVector2D>* UV,TArray<FColor>* Swatches,
             TArray<int32>* Faces,TArray<FVector>* P,TArray<FVector>* N)
{
    Tailoring.clear(); Collar.clear();
    if(Persona!=1 || Faces[1].Num()!=128*88*6)return;
    TrimStart=P[0].Num();
    const auto& Grid=Faces[1];
    auto Append=[&](uint32 Colour,bool Metal=false){
        P[0].Add(FVector::ZeroVector); N[0].Add(FVector::UpVector);
        UV[0].Add(FVector2D(0.,0.)); FColor Dye=HexColour(Colour); Dye.A=Metal?192:160; Swatches[0].Add(Dye);
    };
    auto Panel=[&](int32 Steps,int32 Span,auto Emit,bool Reverse=false){
        for(int32 I=0;I<=Steps;++I)for(int32 Q=0;Q<=Span;++Q){
            Emit(double(I)/Steps,Q);
            if(!I||!Q)continue;
            const int32 D=P[0].Num()-1,A=D-Span-2,B=Reverse?D-1:A+1,C=Reverse?A+1:D-1;
            Faces[0].Add(A); Faces[0].Add(B); Faces[0].Add(C);
            Faces[0].Add(B); Faces[0].Add(D); Faces[0].Add(C);
        }
    };
    auto RowV=[&](int32 R){
        const int32 Id=Grid[6*128*std::min(87,R)+(R==88?2:0)];
#ifdef DRIV_KIT_EXTERNAL
        return 1.-UV[1][Id].y;
#else
        return 1.-UV[1][Id].Y;
#endif
    };
    auto Pin=[&](double X,double V,double H,uint32 Colour,bool Metal=false){
        // X=0 at the spine. The two ends +/-2 meet on the zip.
        const double U=std::clamp(64.+32.*X,0.,128.);
        const int32 Q=std::min(127,int32(U));
        int32 R=0;
        while(R<87 && V>RowV(R+1))++R;
        const double A=U-Q,B=Sat((V-RowV(R))/std::max(.00001,RowV(R+1)-RowV(R)));
        const int32 F=(R*128+Q)*6;
        const float At=float(.065+.18*(2.-std::abs(X))+.37*(1.-V));
        if(A+B<=1.)
            Tailoring.push_back({Grid[F],Grid[F+1],Grid[F+2],float(A),float(B),float(H),At});
        else
            Tailoring.push_back({Grid[F+4],Grid[F+2],Grid[F+1],float(1.-A),float(1.-B),float(H),At});
        Append(Colour,Metal);
        UV[0][UV[0].Num()-1]=FVector2D(U/128.,1.-V);
    };
    // Chain, burnished welt and folded tape beside a deliberately open zip.
    for(double S:{-1.,1.}){
        Panel(99,5,[&](double T,int32 Q){
            const double V=.031+.912*T;
            const double Mouth=std::max(0.,V-.335)*(.40+.10*BlendAt((V-.54)*2.8));
            constexpr double Width[]={.0,.009,.020,.027,.043,.057};
            constexpr double H[]={.045,.15,.155,.079,.116,.039};
            constexpr uint32 Ink[]={0x452025,0x7f3926,0xa14f26,0x471322,0xb42925,0x6c111d};
            Pin(S*(2.-Mouth-Width[Q]),V,H[Q],Ink[Q]);
        },S>0.);
        // Snap and two polished brass elements on the diagonal pocket.
        Panel(27,5,[&](double T,int32 Q){
            const double F=.30+.452*T;
            constexpr uint32 Ink[]={0x690c18,0x36101d,0x221420,0x601426,0xd73a29,0x73121c};
            Pin(S*(2.-F),.37-.19*(F-.36)+.009*(Q-2),.094,Ink[Q]);
        },S<0.);
        Panel(7,5,[&](double T,int32 Q){
            const double F=.314+.092*T;
            constexpr uint32 Ink[]={0x53201b,0xc88551,0xffedbc,0xffb769,0xa45431,0x551321};
            Pin(S*(2.-F),.37-.19*(F-.36)+.006*(Q-2),.178,Ink[Q],true);
        },S<0.);
        Panel(11,6,[&](double T,int32 Q){
            const double D=.87*(2.*T-1.),A=.029*std::sqrt(1.-D*D)*(Q-3.)/3.;
            const double HeightCm=.14+.155*std::sqrt(std::max(0.,1.-D*D-Square(A/.029)));
            constexpr uint32 Ink[]={0x511323,0xb95b26,0xffaf5b,0xffd992,0xffc376,0xbd693e,0x531426};
            Pin(S*(1.741+A),.751+.020*D,HeightCm,Ink[Q],true);
        },S<0.);
        // Printed pair of slashes on the underlayer. Wrap at the UV join.
        Panel(15,3,[&](double T,int32 Q){
            const double X=.046*S+.017*(Q-1.5)+.064*(T-.5);
            const double F=X>0.?X-2.:X+2.;
            Pin(F,.695+.121*T,.066,Q==0?0x691220:0x8f1425);
        });
        // Curved shoulder piping and dark rolled lower seam.
        Panel(42,4,[&](double T,int32 Q){
            constexpr double W[]={-.022,-.012,.0,.006,.012};
            constexpr uint32 Ink[]={0x641223,0x371426,0xffca7c,0xf5a958,0x921128};
            Pin(S*.92*T,.735-.10*T*T+W[Q],Q==2?.155:.116,Ink[Q]);
        },S>0.);
        // Reinforced side seams above the hem.
        Panel(41,3,[&](double T,int32 Q){
            constexpr uint32 Ink[]={0x390c18,0x91232b,0xe74732,0x430711};
            Pin(S*(.704+.05*T+.05*std::sin(4.4*T)+.012*Q),.076+.562*T,.095,Ink[Q]);
        },S<0.);
    }
    Panel(15,6,[&](double T,int32 Q){
        const double X=.011*(Q-3.);
        constexpr uint32 Ink[]={0x481922,0xcb773e,0xffc478,0x804323,0xffc478,0xd98742,0x6a3020};
        Pin(X>0.?X-2.:X+2.,.277+.063*T,.24+.22*T,Ink[Q],true);
    });
    // Double-slash DRIV applique. Its bevel remains visible from chase view.
    for(double S:{-1.,1.}){
        Panel(20,6,[&](double T,int32 Q){
            constexpr double W[]={-.072,-.062,-.048,.0,.047,.061,.073};
            constexpr uint32 Ink[]={0x4c1820,0xc36236,0xffda91,0xfff2c9,0xffdfa9,0xb74a24,0x671329};
            Pin(.093*S+W[Q]+.147*(T-.5),.502+.173*T,Q==0||Q==6?.092:.19,Ink[Q]);
        });
    }
    // A horizontal rear stowage welt, flanked by folded gussets. The rim
    // stretches over exactly the same surface as the lower back.
    Panel(54,7,[&](double T,int32 Q){
        const double U=2.*T-1.;
        constexpr double D[]={-.024,-.014,-.011,-.004,.0,.004,.007,.013};
        constexpr double Levels[]={.068,.1,.146,.212,.198,.134,.097,.053};
        constexpr uint32 Dye[]={0x640d1a,0xa8191c,0x511223,0x27101f,0x241126,0xcd3522,0xf86039,0x98131d};
        Pin(.568*U,.239-.025*U*U+D[Q],Levels[Q],Dye[Q]);
    },true);
    Panel(7,4,[&](double T,int32 Q){
        constexpr uint32 Dye[]={0x331629,0xd97625,0xffe5a3,0xfdae52,0x56141f};
        Pin(.384+.117*T,.222+.004*(Q-2),.227,Dye[Q],true);
    },true);
    for(double S:{-1.,1.}){
        Panel(20,3,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0x8d0d18,0x5c0d1c,0xf53c26,0x94111f};
            Pin(S*(.55+.033*T+.012*Q),.075+.136*T,.087,Dye[Q]);
        },S<0.);
        // Curved inner yoke seam, with a continuous embossed lip.
        Panel(35,4,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0xa91b26,0x641021,0x42111f,0xdd432a,0x8d1421};
            Pin(S*.76*T,.86-.097*T*T+.007*Q,.076+(Q==3?.045:0.),Dye[Q]);
        },S>0.);
        // Folded front lapel. Topstitch and edge paint travel with the zip.
        Panel(38,5,[&](double T,int32 Q){
            const double V=.483+.424*T;
            const double Opening=(V-.335)*(.40+.10*BlendAt((V-.54)*2.8));
            const double Lapel=.057+.144*BlendAt(T*1.76)+.041*Bell((T-.61)/.083)-.061*Bell((T-.76)/.085);
            constexpr uint32 Dye[]={0x8b1022,0xdc352a,0xff7140,0x390f1e,0x220f24,0x71091a};
            constexpr double Levels[]={.117,.2,.262,.235,.121,.074};
            Pin(S*(2.-Opening-Lapel-.007*Q),V,Levels[Q],Dye[Q]);
        },S>0.);
        // Interlocked brass zipper teeth. Their rounded, beveled faces have
        // a deliberate stagger below the slider, meeting at the front seam.
        for(int32 I=0;I<62;++I){
            Panel(2,3,[&](double T,int32 Q){
                const double V=.048+.01364*I+(S>0.?.00682:0.)+.0065*T;
                const double Opening=std::max(0.,V-.335)*(.40+.10*BlendAt((V-.54)*2.8));
                constexpr double Across[]={.001,.004,.017,.021};
                constexpr uint32 Dye[]={0x804027,0xffdaa2,0xffbb60,0x8a4633};
                Pin(S*(2.-Opening-Across[Q]),V,.171+.035*std::sin(T*3.141593),Dye[Q],true);
            },S>0.);
        }
        // Tiny bar tacks on the pocket.
        for(int32 I=0;I<14;++I){
            Panel(1,1,[&](double T,int32 Q){
                const double F=.317+.029*I+.019*T;
                Pin(S*(2.-F),.344-.19*(F-.36)+.0035*Q,.144,0xfe7945);
            },S<0.);
        }
        Panel(67,6,[&](double T,int32 Q){
            constexpr double D[]={.025,.043,.055,.059,.071,.074,.078};
            constexpr uint32 Dye[]={0x1f1220,0x321828,0x1e111d,0x591224,0x351423,0xf33c29,0x83101c};
            Pin(S*1.97*T,D[Q],Q==5?.145:.082,Dye[Q]);
        },S>0.);
    }
    // Embroidered DRIV lettering. Sections in the local 22 by 6 patch
    // coordinate system trace the counterforms in D and R.
    auto Letter=[&](double X0,double X1,double X2,double X3,double Y0,double Y1){
        Panel(4,5,[&](double T,int32 Q){
            const double Y=Y0+(Y1-Y0)*T;
            const double L=X0+(X2-X0)*T,R=X1+(X3-X1)*T;
            const double X=L+(R-L)*Q/5.+.196*(Y-3.)-10.75;
            const double U=.0284*X;
            const double V=.366+.01665*Y-.038*U*U;
            constexpr uint32 Dye[]={0xffcf91,0xffebb9,0xfff0c4,0xffefbf,0xffe5b1,0xffce8f};
            Pin(U,V,.181,Dye[Q]);
        });
    };
    Letter(0,4.34,0,5.4,0,1.31);
    Letter(0,1.44,0,1.44,1.31,4.69);
    Letter(3.88,5.4,3.88,5.4,1.31,4.69);
    Letter(0,5.4,0,4.34,4.69,6);
    Letter(6.25,7.73,6.25,7.73,0,2.11);
    Letter(10.14,11.94,8.71,10.42,0,2.11);
    Letter(6.25,10.42,6.25,11.53,2.11,3.35);
    Letter(6.25,7.73,6.25,7.73,3.35,4.69);
    Letter(10.09,11.53,10.09,11.53,3.35,4.69);
    Letter(6.25,11.53,6.25,10.59,4.69,6.);
    Letter(12.68,14.28,12.68,14.28,0.,6.);
    Letter(17.03,19.31,16.26,20.08,0.,2.16);
    Letter(16.26,18.17,14.96,16.87,2.16,6.);
    Letter(18.17,20.08,19.48,21.39,2.16,6.);

    // Leg grippers are part of the shorts and remain in place when the
    // jacket opens. They use each knee's own ring rather than a rigid band.
    for(int32 SideIndex=0;SideIndex<2;++SideIndex){
        const int32 Start=96774+10938*SideIndex;
        const double Mid=SideIndex?16.5:5.5;
        const double Sign=SideIndex?-1.:1.;
        auto LegPin=[&](double Angle,double Row,double H,uint32 Colour){
            const double U=Angle-22.*std::floor(Angle/22.);
            const int32 I=int32(U),R=int32(Row);
            const double A=U-I,B=Row-R;
            const int32 F=Start+6*(R*22+I);
            auto Vtx=[&](int32 J){return int32(Clip.Index(F+J));};
            // Threshold above one holds shorts trim through the outfit change.
            if(A+B<=1.)Tailoring.push_back({Vtx(0),Vtx(1),Vtx(2),float(A),float(B),float(H),2.f,0});
            else Tailoring.push_back({Vtx(4),Vtx(2),Vtx(1),float(1.-A),float(1.-B),float(H),2.f,0});
            Append(Colour);
            UV[0][UV[0].Num()-1]=FVector2D(U/22.,Row/40.);
        };
        Panel(22,10,[&](double T,int32 Q){
            constexpr double Rows[]={5.27,5.51,5.58,5.67,5.78,6.,7.,7.85,8.,8.52,9.05};
            constexpr uint32 Dye[]={0x171524,0x221729,0xffc273,0xfbd49b,0x2a1120,0xc71221,0xff3120,0xd6191d,0x341120,0x191324,0x0d1023};
            LegPin(T*22.,Rows[Q],Q==2?.162:.087,Dye[Q]);
        },true);
        // Bound side panels. The diagonal inlays point forward on both legs.
        for(double S:{-1.,1.}){
            Panel(11,3,[&](double T,int32 Q){
                constexpr uint32 Dye[]={0x0e1022,0x4c4d61,0x282b41,0x181629};
                LegPin(Mid+S*(1.54+T*.72+Q*.055),1.42+T*3.79,.087,Dye[Q]);
            },S<0.);
            Panel(7,4,[&](double T,int32 Q){
                constexpr uint32 Dye[]={0xb1542c,0xffd884,0xfff2b9,0xffe5b6,0xfab25c};
                LegPin(Mid+.471*S+.158*(Q-2.)+Sign*(.41-.82*T),3.598+1.24*T,.106,Dye[Q]);
            });
        }
    }

    // Half-yoke seams curve around the saddle with the hip rings. Folded
    // seams and the heat-bonded rear tabs are sewn to the bib panel and
    // remain in place after the upper layer changes at high effort.
    for(double Mirror:{-1.,1.})
    {
        auto BibPin=[&](double U,double Row,double HeightCm,uint32 Ink){
            const double Turn=Mirror<0. ? U : 32.-U;
            const int32 Face=93378+6*(32*int32(Row)+int32(Turn));
            const double A=Turn-std::floor(Turn),B=Row-std::floor(Row);
            auto Id=[&](int32 K){return int32(Clip.Index(Face+K));};
            if(A+B<=1.)Tailoring.push_back({Id(0),Id(1),Id(2),float(A),float(B),float(HeightCm),2.f,0});
            else Tailoring.push_back({Id(4),Id(2),Id(1),float(1.-A),float(1.-B),float(HeightCm),2.f,0});
            Append(Ink);
            UV[0][UV[0].Num()-1]=FVector2D(Turn/32.,Row/16.);
        };
        Panel(19,4,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0x111021,0x262938,0x54586c,0x343948,0x141629};
            BibPin(9.7+.87*std::sin(2.82*T)+.065*Q,.24+14.83*T,.056+(Q==2?.038:0.),Dye[Q]);
        },Mirror<0.);
        Panel(21,3,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0x111221,0x35354b,0x4d5166,0x151826};
            BibPin(10.24+5.73*T,12.5-2.*std::sin(T*2.74)+.119*Q,.067,Dye[Q]);
        },Mirror>0.);
        Panel(8,3,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0x6b2027,0xdf362a,0xf34125,0x641723};
            BibPin(10.66+2.76*T,13.26-1.04*T+.22*Q,.097,Dye[Q]);
        },Mirror>0.);
        // A recessed divider on each side of the central stowage pocket.
        Panel(14,3,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0x700f20,0x491723,0xea5537,0x941121};
            Pin(Mirror*(.209+.012*T+.008*Q),.078+.127*T,.103,Dye[Q]);
        },Mirror<0.);
        Panel(13,3,[&](double T,int32 Q){
            constexpr uint32 Dye[]={0x8f1f22,0xf4be70,0xffeac7,0xbe5629};
            Pin(Mirror*(.295+.184*T),.119+.025*T+.008*Q,.129,Dye[Q]);
        },Mirror>0.);
    }

    // Fitted leather sleeves. Use exact barycentric positions on the animated
    // arm, with their own UVs, so a seam is still attached while steering.
    for(int32 SideIndex=0;SideIndex<2;++SideIndex){
        const int32 Start=102054+10938*SideIndex;
        const double Mid=SideIndex?13.5:4.5;
        const double Sign=SideIndex?-1.:1.;
        auto SleevePin=[&](double Angle,double Row,double H,uint32 Colour){
            const double U=Angle-18.*std::floor(Angle/18.);
            const int32 I=int32(U),R=int32(Row);
            const double A=U-I,B=Row-R;
            const int32 F=Start+6*(R*18+I);
            auto Vtx=[&](int32 J){return int32(Clip.Index(F+J));};
            const float At=float(.44+.445*Row/28.);
            if(A+B<=1.)Tailoring.push_back({Vtx(0),Vtx(1),Vtx(2),float(A),float(B),float(H),At,0});
            else Tailoring.push_back({Vtx(4),Vtx(2),Vtx(1),float(1.-A),float(1.-B),float(H),At,0});
            Append(Colour);
            UV[0][UV[0].Num()-1]=FVector2D(U/18.,Row/32.);
        };
        // Ribbed elastic facing with doubled champagne stripes. Each edge
        // wraps entirely around the arm with its seam on the inside.
        Panel(36,17,[&](double T,int32 Q){
            constexpr double Rows[]={8.61,8.76,8.85,9.,9.38,9.59,10.,10.16,10.35,10.42,11.,11.77,12.,12.24,13.,14.,14.26,14.43};
            constexpr double Levels[]={.056,.121,.168,.16,.148,.155,.145,.125,.13,.15,.128,.148,.165,.155,.143,.165,.132,.052};
            constexpr uint32 Ink[]={0x510c1e,0x260d1a,0xc5452c,0xe98654,0x171325,0x17172c,0xffcc79,0xfbe6ae,0x191629,0x201c31,0x1a182a,0x171222,0xffc87b,0xffecbc,0xffdea0,0xeea159,0x261326,0x630922};
            SleevePin(18.*T,Rows[Q],Levels[Q],Ink[Q]);
        },true);
        // Four individually padded channels over the deltoid.
        for(int32 Band=0;Band<4;++Band){
            Panel(16,5,[&](double T,int32 Q){
                const double U=2.*T-1.,R=2.05+.841*Band;
                const double Bellows=1.-std::pow(std::abs(U),4.);
                constexpr double D[]={-.416,-.34,-.235,.04,.28,.412};
                constexpr double W[]={.041,.108,.22,.39,.22,.048};
                constexpr uint32 Dye[]={0x341020,0x581125,0xff6239,0xc42121,0x8c1321,0x351023};
                SleevePin(Mid+Sign*(2.42*U-.28),R+D[Q]+.59*U*U-.27*U,
                    .073+W[Q]*Bellows,Dye[Q]);
            },SideIndex==0);
        }
        // A turned black piping and one thin shoulder welt.
        for(double S:{-1.,1.}){
            Panel(17,4,[&](double T,int32 Q){
                constexpr uint32 Dye[]={0x540e19,0x221324,0xef873f,0xffb75b,0x7c1520};
                const double U=S*(2.44+.064*Q)-.28;
                SleevePin(Mid+Sign*U,2.16-.27*S+6.61*T,.128+.061*(Q==2),Dye[Q]);
            },Sign*S<0.);
        }
        // Patch and matching two slashes on the outside of each sleeve.
        Panel(8,8,[&](double T,int32 Q){
            const double Y=T*2.-1.,X=(Q-4.)*.25;
            const double A=1.26*X*(1.-.15*Y*Y);
            const double B=.14*X+Y*(.87-.113*X*X);
            const bool Rim=Q==0||Q==8||T==0.||T==1.;
            SleevePin(Mid+A,6.76+B,Rim?.077:.168,Rim?0x85202b:0x251829);
        });
        for(double S:{-1.,1.}){
            Panel(6,3,[&](double T,int32 Q){
                SleevePin(Mid+.309*S+.135*(Q-1.5)+Sign*(.22-.44*T),6.27+1.004*T,.265,
                    Q==0?0xffb648:0xffe9bc);
            });
        }
        // Contrasting outer forearm panel, with topstitch on both sides.
        for(double S:{-1.,1.}){
            Panel(17,4,[&](double T,int32 Q){
                constexpr uint32 Dye[]={0x550e1a,0xb22924,0xff925c,0x301121,0x461626};
                const double A=Mid+S*(.65+1.63*std::sin(2.37*T)+Q*.053);
                SleevePin(A,19.18+7.95*T,.1+.068*(Q==1),Dye[Q]);
            },S<0.);
        }
        Panel(18,6,[&](double T,int32 Q){
            constexpr double Rows[]={26.61,26.69,26.73,26.88,27.48,27.53,27.64};
            constexpr uint32 Dye[]={0x4e111d,0xf3331c,0xffca71,0x201729,0x1a1526,0x9f1926,0x52101c};
            SleevePin(T*18.,Rows[Q],Q==2?.185:.128,Dye[Q]);
        },true);
    }


    // Raised collar, lining, folded rim and two-toned binding.
    // Attached to the neck rings so it follows head turns and shoulder sway.
    Panel(72,11,[&](double T,int32 Q){
        const double K=1.63+14.74*T;
        const int32 I=int32(K);
        auto Anchor=[&](int32 R,int32 U){return int32(Clip.Index(96450+6*(R*18+U%18)));};
        const double Rise=BlendAt(std::min(T,1.-T)*5.);
        constexpr double Y[]={-.36,-.11,.01,.42,.53,.58,.61,.64,.64,.6,.38,-.05};
        constexpr double Z[]={.85,1.42,1.57,1.98,2.18,2.12,1.95,1.77,.92,.69,.36,-.63};
        constexpr uint32 Ink[]={0x471321,0x200e18,0xe84326,0xc4121c,0x781526,0xf8aa51,0xffdb8b,0x461425,0x24152a,0x15111c,0x251631,0x201428};
        const double End=.09+.91*BlendAt(std::min(T,1.-T)*32.);
        const int32 A=std::max(0,Q-1),B=std::min(11,Q+1);
        const double DY=(Y[B]-Y[A])*5.72,DZ=(Z[B]-Z[A])*End;
        const double Inv=1./std::sqrt(DY*DY+DZ*DZ);
        Collar.push_back({Anchor(0,I),Anchor(0,I+1),Anchor(1,I),Anchor(1,I+1),
            float(K-I),float(Y[Q]+.25*Rise-.265+.29*End),float((Z[Q]+.29*Rise)*End-.57*(1.-End)),
            float(.13+.34*std::min(T,1.-T)*2.),float(DY*Inv),float(-DZ*Inv)});
        Append(Ink[Q]);
        UV[0][UV[0].Num()-1]=FVector2D(T,Q/11.);
    },true);
}
void PoseTrim(TArray<FVector>* P,TArray<FVector>* N) const
{
    int32 I=TrimStart;
    for(const auto& T:Tailoring){
        const auto Sample=[&](const TArray<FVector>& L){
            return L[T.A]*(1.-T.WB-T.WC)+L[T.B]*T.WB+L[T.C]*T.WC;
        };
        const FVector Normal=Sample(N[T.Section]).GetSafeNormal();
        const double Fade=BlendAt((OpenJacket-T.At+.035)*12.);
        P[0][I]=Sample(P[T.Section])+Normal*(T.Offset-(T.Section?1.64:.96)*Fade);
        N[0][I++]=Normal;
    }
    for(const auto& T:Collar){
        const auto Sample=[&](const TArray<FVector>& L){
            return (L[T.A]*(1.-T.WB)+L[T.B]*T.WB)*(1.-T.Row)
                  +(L[T.C]*(1.-T.WB)+L[T.D]*T.WB)*T.Row;
        };
        const FVector Normal=Sample(N[0]).GetSafeNormal();
        const double Fade=BlendAt((OpenJacket-T.At)*9.);
        P[0][I]=Sample(P[0])+Normal*(T.Offset-3.15*Fade);
        const FVector Along=(P[0][T.C]-P[0][T.A]).GetSafeNormal();
        N[0][I++]=(Normal*T.Radial+Along*T.Axial).GetSafeNormal();
    }
}
