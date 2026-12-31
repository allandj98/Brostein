// Secondary forest cells. Norway spruce, Scots pine and pale-stemmed birch.
// Stable seed per cell, separate from Wood(). Wind response is carried by the
// existing cooked canopy material; no new material slot or texture dependency.
static void Nordmarka50(FAutumn& G,FLeafLayer& Crowns,FLeafLayer& Detail,double First,double Last)
{
    const auto Prior=G.Stream;
    FRandomStream Seed(150700+int32(First)*31);
    auto R=[&](){return double(Seed.FRand());};
    for(double Sign:{-1.,1.}){
        for(double S=First;S<Last;S+=4.8+R()*5.4){
            if(S<1950. || S>5510.)continue;
            const double Both=2.1*std::sin(S*.018+.31*Sign)+std::cos(S*.043-1.7*Sign);
            const double Radius=3.1+3.85*R();
            const double Foot=(S<3460. && Sign>0.)?8.6:6.72;
            const double Offset=Foot+R()*12.5;
            const double Heading=R()*Circle;
            const int Count=Both>0.?4:2;
            for(int J=0;J<Count;J++){
                const double A=J*2.399+Heading;
                const double D=S+Radius*std::cos(A), Y=Sign*(Offset+Radius*.74*std::sin(A));
                const double Dist=std::abs(Y);
                if((D>=4250. && D<=4525. && J>1) || D<1940. || Dist<Foot || FDrivRoadFrame::Clearing(D,Y) ||
                   FDrivJunctions::Blocks(D,Y,2.2) || G.Sites.Occupied(D,Y,2.8) ||
                   !G.Bank.Fits(D,Y,2.1) || (D>=2140. && D<=2228. && Sign<0.) ||
                   (D>3300. && D<3430. && Dist<13.) || (D>4710. && D<4775. && Dist<14.))continue;
                const FVector Q=G.Bank.Ground(D,Y);
                if(G.Bank.bHasLake && G.Bank.LakeRadiusSquared(Q)<1.1)continue;
                const FVector Base=Q-ZAxis*22.;
                const double High=(320.+820.*R())*(J==0?1.34:.74)*(D<2430.?.65:1.);
                const bool Birch=R()<(D<3090.?.48:.22);
                const bool Pine=!Birch && R()<.33 && High>660.;
                const double Width=FMath::Min(High*(Birch?.25:Pine?.204:.165),84.*(Dist-4.8));
                if(Width<38.)continue;
                G.bOmit=Crowns.bOmit=Detail.bOmit=ArenaPaving50(G.Bank.Start+D,Y,Width*.012+.35);
                const FVector Lean=Direction(A)*(High*.036);
                const FVector Axis=ZAxis*High+Lean;
                const FColor Bark=Colour(Birch?0xc9c5b3:Pine?0x725344:0x594838);
                const FColor Hue=Tone(Colour(Birch?0x709051:Pine?0x42614c:0x304f3a),.77+.29*R());
                G.Limb(Base,Base+Axis*.83,High*.009,High*.0021,Bark,5);
                if(Birch){
                    for(int K=0;K<5;++K){
                        const FVector Centre=Base+Axis*(.19+K*.094);
                        const FVector X=Direction(Heading+K)*High*.0085;
                        const FVector U=FVector::CrossProduct(ZAxis,X)*1.08;
                        G.Tri(Centre-X+U,Centre+X+U,Centre+U+ZAxis*4.,Tone(Bark,.34),Tone(Bark,.53));
                    }
                    Crowns.CopseCrown(Base,Axis,Width,A,Hue,true);
                }else{
                    const double Low=Pine?.62:.16+R()*.16;
                    const int Boughs=Pine?17:23;
                    for(int K=0;K<Boughs;K++){
                        const double T=(K+R()*.7)/Boughs;
                        const FVector B=Base+Axis*(Low+(1.-Low)*T);
                        const FVector X=Direction(A+2.4*K+.23*R()),Yaxis=FVector::CrossProduct(ZAxis,X);
                        const double Span=Width*(.92+.24*R())*(Pine?.43+.55*std::sin(3.*T):1.04-.89*T);
                        const FVector Tip=B+(X+ZAxis*(Pine?.16+.22*R():-.32+.42*T))*Span;
                        const FVector Bend=ZAxis*(-.17*Span);
                        const FVector Lift=(ZAxis*.57+Yaxis*(R()-.5))*Span;
                        const FColor Shade=Tone(Hue,.74+.36*T+.13*R());
                        Crowns.Spray(B,Tip,Lift,Bend,11,Shade,.33+.35*T);
                        if(K%3==0 && Dist<10.)G.Limb(B,Tip,1.55,.39,Tone(Bark,.8),3);
                    }
                    Crowns.Foliage(Base+Axis*.78,Width*.38,High*.23,A,1,Hue,1,.58,Lean*.23);
                }
                // Radial roots and woodland floor, limited to camera-near stands.
                if(Dist<12. && High>440.){
                    for(int K=0;K<3;++K){
                        const double F=A+2.095*K;
                        G.Limb(Q+ZAxis*15.,G.Bank.Ground(D+std::cos(F)*.73,Y+std::sin(F)*.73)-ZAxis*1.4,5.1,1.1,Tone(Bark,.6),4);
                    }
                }
                if(Dist<14.)Detail.Foliage(Q-ZAxis*8.,32.+42.*R(),41.+48.*R(),A,7,Colour(0x4a6036),2,.31);
                G.bOmit=Crowns.bOmit=Detail.bOmit=false;
            }
        }
    }
    G.Stream=Prior;
}