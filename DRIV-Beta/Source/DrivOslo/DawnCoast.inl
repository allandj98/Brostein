// Ingierstrand bad. Pier axis and tower foot from OpenStreetMap contributors
// (ODbL). The concrete cantilever and railings follow the historic profile.
// Oslo kommune lists diving heights of 2, 3, 5 and 10 metres.
static void DawnCoast(Batch& B)
{
    const V Foot(-14932.4,4196.1,0.), X=V(.722,-.692,0.).GetSafeNormal(), Y=V::CrossProduct(Z,X);
    const Tint Shell=Col(0xf7f5e9), Steel=Col(0x89979c), Shadow=Col(0x818989), Trim=Col(0x32485a);
    const auto At=[&](double U,double W,double H){return Foot+U*X+W*Y+H*Z;};
    // Low concrete jetty, trough beams and isolated piers on the rock shelf.
    B.Box(At(-11.,0.,1.03),X*14.,Y*1.68,Z*.14,Shell);
    for(double Side:{-1.,1.}){
        B.Box(At(-11.,Side*1.33,.80),X*14.,Y*.16,Z*.14,Shadow);
        for(int I=0;I<5;++I){
            const double D=-23.+5.7*I;
            B.Box(At(D,Side*1.20,.03),X*.31,Y*.31,Z*.80,Shadow);
        }
        for(int I=0;I<45;++I)
            B.Box(At(-24.6+.51*I,Side*1.61,1.23),X*.033,Y*.044,Z*.098,Steel);
        B.Box(At(-13.4,Side*1.61,1.34),X*11.4,Y*.054,Z*.044,Shell);
    }
    // Twin inclined cheeks with a central run of steps and projecting decks.
    const auto Spine=[](double H){return (H-1.17)*.413;};
    const V Run=Z+X*.413, Normal=(X-Z*.413).GetSafeNormal();
    for(double Side:{-1.,1.}){
        const V Centre=At(Spine(5.5),Side*.76,5.5);
        B.Box(Centre,Normal*.38,Y*.118,Run*4.4,Shell);
        B.Pole(Centre-X*.48-Run*4.33,Centre-X*.48+Run*4.40,.041,.041,Steel);
        for(int I=0;I<=9;++I){
            const V Start=Centre+Run*(.94*I-4.25);
            B.Pole(Start,Start-X*.49,.027,.027,Steel);
        }
    }
    for(int I=0;I<40;++I){
        const double H=1.29+.218*I;
        B.Box(At(Spine(H)-.18,0.,H),X*.145,Y*.665,Z*.041,Shadow);
    }
    for(double H:{2.,3.,5.,10.}){
        const double D=Spine(H), S=H==3.?1.:H==2.?-1.:0.;
        const double W=S*1.61, L=H>4.?3.08:1.82, R=H>4.?1.04:.61;
        B.Box(At(D+L*.5-.42,W,H-.106),X*(L*.5+.5),Y*R,Z*.106,Shell);
        B.Box(At(D+.54,W,H-.265),X*.68,Y*(R*.71),Z*.075,Shadow);
        if(S!=0.)B.Box(At(D-.22,S*.93,H-.11),X*.56,Y*.60,Z*.11,Shell);
        for(double Side:{-1.,1.}){
            const double W1=W+Side*(R-.055);
            for(int I=0;I<=3;++I){
                const double U=D-.86+I*(L+.28)/3.;
                B.Pole(At(U,W1,H),At(U,W1,H+.93),.032,.032,Steel);
            }
            for(double Rise:{.44,.93})
                B.Pole(At(D-.86,W1,H+Rise),At(D+L-.58,W1,H+Rise),.028,.028,Shell);
        }
    }
    B.Pole(At(3.12,.95,10.),At(3.12,.95,14.08),.043,.025,Shell);
    // Sailboats at centres of sampled sea-level water cells off the return leg.
    // A centre seam gives each sail a shallow camber. Both faces are visible.
    struct FBoatSite { double North,East,Yaw,Scale; };
    constexpr FBoatSite Sites[]={{-17832,3176,1.9,.92},{-17072,3216,.67,1.16},
        {-16272,3440,2.7,1.02},{-15568,3760,.33,1.09},{-15056,3984,2.55,1.23},
        {-14096,4528,.57,1.14},{-13800,4936,2.13,.87},{-13104,5392,1.08,1.04}};
    for(const FBoatSite& Site:Sites){
        const V O(Site.North,Site.East,0.);
        const V A=Dir(Site.Yaw)*Site.Scale, C=V::CrossProduct(Z,A), U=Z*Site.Scale;
        const auto Q=[&](double F,double S,double H){return O+A*F+C*S+U*H;};
        for(double Side:{-1.,1.}){
            const V Stern=Q(-4.8,Side*1.16,.84), Mid=Q(.3,Side*1.67,1.03), Bow=Q(5.85,0.,1.31);
            const V Below=Q(-4.2,Side*.79,-.23), Keel=Q(.24,Side*1.22,-.26), Nose=Q(5.05,0.,-.14);
            B.Quad(Stern,Mid,Keel,Below,Shell);
            B.Quad(Mid,Bow,Nose,Keel,Shell);
            B.Quad(Below,Keel,Mid,Stern,Shell);
            B.Quad(Keel,Nose,Bow,Mid,Shell);
            B.Pole(Stern,Mid,.076,.076,Trim);
            B.Pole(Mid,Bow,.076,.046,Trim);
        }
        B.Box(Q(-.6,0.,.91),A*3.6,C*1.08,U*.11,Shell);
        B.Box(Q(-.4,0.,1.27),A*1.87,C*.96,U*.28,Trim);
        B.Box(Q(-.4,0.,1.59),A*2.,C*1.02,U*.084,Shell);
        B.Pole(Q(.49,0.,1.),Q(.49,0.,14.63),.087,.052,Steel);
        B.Pole(Q(-4.34,-.8,2.39),Q(.49,0.,2.39),.075,.075,Trim);
        const auto Sail=[&](V P,V R,V T,Tint Hue){
            const V D=(P+R+T)/3.-C*.52;
            B.Tri(P,R,D,Hue); B.Tri(R,T,D,Shell); B.Tri(T,P,D,Hue);
            B.Tri(R,P,D,Hue); B.Tri(T,R,D,Shell); B.Tri(P,T,D,Hue);
        };
        Sail(Q(.34,0.,14.12),Q(-4.34,-.8,2.48),Q(.34,0.,2.48),Col(0xe7e8d9));
        Sail(Q(.79,0.,12.67),Q(5.32,0.,1.46),Q(1.02,-1.14,2.11),Col(0xfffdf2));
    }
}
