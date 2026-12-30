// Extra shape keys in the verified DRV2 ring space. Each patch is skinned
// by the sampled surface itself. The saddle seam, cleats and distal ankle
// are deliberately outside the patch. No new draws or per-frame allocations.
struct FContourNode {
    int32 I,Left,Right,High,Low;
    float Rest,Push,Pull;
};
std::vector<FContourNode> Vectors[2];
double PressSide[2]={}, RecoverySide[2]={};
void BindContour(const FDrivMotion& Clip,TArray<FColor>& Palette)
{
    for(auto& Lane:Vectors)Lane.clear();
    if(Clip.Verts!=23563) return;
    const double Depth=(Persona==1 ? 1. : Persona?.51:.72)*(1.+.14*(Build-1));
    auto Node=[&](int32 Start,int32 N,int32 R,int32 Q)
    {return int32(Clip.Index(Start+6*(R*N+(Q+N)%N)));};
    auto Anchor=[&](int32 S,int32 Start,int32 N,int32 R,int32 Q,
                    double Rest,double Push,double Pull)
    {
        auto At=[&](int32 Row,int32 Col){return Node(Start,N,Row,Col);};
        const int32 I=At(R,Q);
        Vectors[S].push_back({I,At(R,Q-1),At(R,Q+1),At(R-1,Q),At(R+1,Q),
             float(Rest*Depth),float(Push*Depth),float(Pull*Depth)});
        return I;
    };
    auto Dye=[&](int32 I,FColor Target,double Weight){
        auto& V=Palette[I];
        const uint8 Material=V.A;
        V=Mix(V,Target,Weight);
        V.A=Material;
    };
    for(int32 S=0;S<2;++S)
    {
        const int32 Start=96774+10938*S;
        for(int32 R=1;R<=34;++R)for(int32 Q=0;Q<22;++Q)
        {
            const double U=6.28318530718*Q/22.;
            const double O=(S?-1.:1.)*std::sin(U), F=-std::cos(U);
            const double Face=BlendAt((F+.12)*1.28), Back=BlendAt((-F+.04)*1.18);
            const double Outer=BlendAt((O+.07)*1.21),Inner=BlendAt(-O*1.24);
            const double Root=BlendAt(R/3.);
            // Raised lateral and medial heads terminate above the patella.
            // Suppress expansion on the frame side as the thigh comes up.
            const double Vastus=Bell((R-5.1)/4.8)*Outer;
            const double Teardrop=Bell((R-11.6)/2.13)*Face*Inner;
            const double Rectus=Bell((R-5.3)/5.3)*Face;
            const double Groove=Bell((R-7.3)/4.8)*Bell((O-.54)/.147)*Face;
            const double Hamstring=Bell((R-4.1)/4.6)*Back*(.5+.5*Outer);
            const double Kneecap=Bell((R-16.)/1.72)*Face;
            const double Crease=Bell((R-17.5)/1.15)*Back;
            const double Twin=Bell((R-22.12+.48*O)/2.31)*Back;
            const double Sulcus=Twin*Bell((O-.035)/.19);
            const double Soleus=Bell((R-23.6)/2.38)*Outer;
            const double Tendon=Bell((R-30.)/4.5)*Back;
            const double Rib=Bell((R-31.)/3.4)*std::cos(9.*U);
            const double MuscleShape=Root*(.59*Vastus+.38*Rectus+.47*Teardrop-.22*Groove
                +.40*Hamstring+.18*Kneecap-.14*Crease+.28*Twin-.32*Sulcus+.23*Soleus
                +.096*Tendon+.042*Rib);
            const int32 I=Anchor(S,Start,22,R,Q,MuscleShape,
                Root*(.29*Vastus+.35*Rectus+.17*Teardrop+.11*Twin),
                Root*(.23*Hamstring+.17*Twin+.14*Soleus));
            // Graduated occlusion behind the knee and along the cuff. The thin
            // lateral vein stays in skin space as the knee flexes.
            if(Persona==1 && R>=10 && R<27){
                const double Vessel=Bell((O-.704-.113*std::sin(R*.94))/.13)*Face*Bell((R-14.)/4.1);
                Dye(I,FColor(122,56,49),.193*Crease+.21*Sulcus+.09*Groove+.12*Bell((R-10.)/1.2));
                Dye(I,FColor(110,117,121),.109*Vessel);
                Dye(I,FColor(253,197,156),.19*Kneecap+.14*Twin+.11*Teardrop);
            }
        }
        // Through the bibs the glutes follow the loaded leg. Fade to zero at
        // both joins and at the midline shared by the two sides.
        for(int32 R=1;R<16;++R)for(int32 K=1;K<16;++K)
        {
            const int32 Q=S?32-K:K;
            const double Profile=BlendAt(R/4.)*BlendAt((16.-R)/6.)*BlendAt((16.-K)/2.);
            const double Back=Bell((K-12.5)/3.18)*Profile;
            const double Fold=Bell((R-10.9+.74*(K-11.))/.94)*Back;
            const int32 I=Anchor(S,93378,32,R,Q,.51*Back-.11*Fold,.19*Back,.041*Back);
            if(Persona==1){
                Dye(I,FColor(11,14,24),.44*Fold);
                Dye(I,FColor(111,114,135),.18*Bell((K-10.4-.085*R)/.57)*Profile);
            }
        }
        // Deltoid cap and forearm flex against the opposite loaded leg.
        const int32 Sleeve=102054+10938*S;
        for(int32 R=2;R<28;++R)for(int32 Q=0;Q<18;++Q)
        {
            const double U=6.28318530718*Q/18.;
            const double O=(S?-1.:1.)*std::sin(U);
            const double Muscle=BlendAt((O+.34)*.87)*
               (.14*Bell((R-5.)/2.)+.18*Bell((R-10.)/4.)+.12*Bell((R-24.)/1.63));
            Anchor(S,Sleeve,18,R,Q,.21*Muscle,0.,Muscle);
        }
    }
}
void LoadStroke(double Cycle,double Torque,double Standing)
{
    // At phase zero the right crank is vertical. Offload through top dead
    // centre, then let the calf peak later than the quadriceps.
    const double Angle=6.28318530718*Cycle;
    const double Pressure=std::clamp(Torque*(.85+.15*Standing),0.,1.);
    for(int32 S=0;S<2;++S)
    {
        const double Sign=S?1.:-1.;
        PressSide[S]=Pressure*BlendAt(.46+.58*Sign*std::sin(Angle-.14));
        RecoverySide[S]=Pressure*BlendAt(.30-.72*Sign*std::sin(Angle-.78));
    }
}
void PoseContour(TArray<FVector>& P,TArray<FVector>& N) const
{
    for(int32 S=0;S<2;++S)
    {
        for(const auto& V:Vectors[S]){
            const double ReliefCm=V.Rest+V.Push*PressSide[S]+V.Pull*RecoverySide[S];
            P[V.I]=P[V.I]+N[V.I]*ReliefCm;
        }
    }
    for(const auto& Lane:Vectors)for(const auto& V:Lane)
    {
        const FVector T=P[V.Right]-P[V.Left],B=P[V.Low]-P[V.High];
        const FVector Axis=FVector::CrossProduct(T,B).GetSafeNormal();
        auto& Face=N[V.I];
        Face=(Face+Axis*(FVector::DotProduct(Face,Axis)<0.?-1.6:1.6)).GetSafeNormal();
    }
}
