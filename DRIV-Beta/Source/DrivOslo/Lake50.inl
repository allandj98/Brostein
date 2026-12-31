void FWorld::Lake()
{
    if (!Frame.bHasLake) return;
    // R2718044. The water surface stops at each surveyed shore and islet.
    // A small gravel lip runs into the terrain. Draw no water over this lip.
    using namespace Try50Water;
    const FVector C=Frame.LakeCentre;
    const auto P=[&](double X,double Y,double H){return C+FVector(X,Y,H)*100.;};
    const FColor Deep=Paint(0x365967), Sky=Paint(0x8ca2a6), Shallow=Paint(0x536f6a);
    const auto TintAt=[&](double X,double Y){
        const double Edge=Ease(1.+Shore(X,Y)/16.);
        return Shade(Mix(Deep,Shallow,Edge),.99+.037*std::sin(.26*X+.052*Y)+.024*std::sin(.048*X-.61*Y));
    };
    // Shared endpoints, with a centre sample in each strip to avoid sudden
    // contrasts between shallow and deep water. The geometry is all level.
    for(const Cell& Q:Cells)
    {
        const double M0=.5*(Q.LowL+Q.HighL), M1=.5*(Q.LowR+Q.HighR);
        const auto Point=[&](double X,double Y){return Batch.Vertex(P(X,Y,0.),Up,TintAt(X,Y));};
        const int32 A=Point(Q.L,Q.LowL),B=Point(Q.R,Q.LowR);
        const int32 D=Point(Q.L,M0),E=Point(Q.R,M1);
        const int32 G=Point(Q.L,Q.HighL),H=Point(Q.R,Q.HighR);
        if(Q.HighR-Q.LowR>.00001){Batch.Face(A,B,E);Batch.Face(D,E,H);}
        if(Q.HighL-Q.LowL>.00001){Batch.Face(A,E,D);Batch.Face(D,H,G);}
    }
    const FColor Gravel=Paint(0x807c65), Bank=Paint(0x616940), Moss=Paint(0x737f4e);
    // Close the interior of each island independently of the coarse hillside mesh.
    for(const Cell& Q:Isles){
        const FVector A=P(Q.L,Q.LowL,.018),B=P(Q.R,Q.LowR,.018);
        const FVector D=P(Q.L,Q.HighL,.018),E=P(Q.R,Q.HighR,.018);
        if(Q.HighR-Q.LowR>.00001) Batch.Tri(A,B,E,Bank);
        if(Q.HighL-Q.LowL>.00001) Batch.Tri(A,E,D,Bank);
    }
    int Begin=0;
    for(const int End:Ends){
        const auto Edge=[&](int K,double Offset,double Height){
            const XY A=Outline[K==Begin?End-1:K-1], B=Outline[K], D=Outline[K==End-1?Begin:K+1];
            const FVector Out=FVector(D.Y-A.Y,A.X-D.X,0.).GetSafeNormal();
            return P(B.X,B.Y,Height)+Out*(100.*Offset);
        };
        for(int I=Begin;I<End;++I){
            const int J=I==End-1?Begin:I+1;
            const double Width=Begin==0?3.3:.68;
            const double Outer=Begin==0?.36:.26;
            const double Ripple=1.+.058*std::sin(.47*I);
            const FVector A=Edge(I,0.,-.09), B=Edge(J,0.,-.09);
            const FVector D=Edge(I,.52,.12), E=Edge(J,.52,.12);
            const FVector F=Edge(I,Width,Outer), G=Edge(J,Width,Outer);
            Batch.Quad(A,D,E,B,Shade(Gravel,Ripple));
            Batch.Quad(D,F,G,E,Shade(I%9==0?Moss:Bank,Ripple));
            Batch.Quad(F,F-Up*390.,G-Up*390.,G,Shade(Bank,.66));
            // Reed clusters on the shallow south bank and island fringes.
            if(Outline[I].X<-92. || (Begin!=0 && I%4==0)){
                for(int K=0;K<8;++K){
                    const double T=(K+.45)/8., H=38.+21.*std::sin(K*5.+I*.63);
                    const FVector Q=D+(E-D)*T;
                    const FVector W=Radial(I*1.348+K*.265)*3.45;
                    const FColor Leaf=Shade(Moss,.82+.20*std::sin(I*.35+K*5.1));
                    Batch.Tri(Q-W,Q+W,Q+W*2.+Up*H,Leaf);
                    Batch.Tri(Q+W,Q-W,Q+W*2.+Up*H,Leaf);
                }
            }
        }
        Begin=End;
    }
    // Four deterministic draws per glint, as in the original lake.
    for(int I=0;I<330;++I){
        const double X=-143.+R()*290., Y=-82.+R()*156.;
        const double L=.32+R()*2.32, W=.025+R()*.077;
        if(Shore(X,Y)>-L-.24)continue;
        const FVector Mid=P(X,Y,.013);
        const FVector Long=FVector(0.,L*100.,0.), Short=FVector(-W*100.,0.,0.);
        Batch.Tri(Mid-Long,Mid+Long,Mid+Short,Mix(Deep,Sky,.16+.10*std::cos(.77*I)));
    }
}
