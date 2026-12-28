// Workshop moves with the active Unreal player camera. No external movie player.
namespace Bench {
using V=FVector;
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
constexpr double pi=3.14159265358979323846;
constexpr int black=0x131a23,steel=0xaebcc7,rubber=0x11141a,orange=0xff5c27,navy=0x314256,oak=0xa96e43,white=0xeef2ee;
struct FShape {
    TArray<V> P,N; TArray<int32> Index; TArray<FColor> Colors;
    void tri(V a,V b,V c,V na,V nb,V nc,int col){
        const int32 n=P.Num();
        P.Append({a,b,c});N.Append({na,nb,nc});
        FColor shade((col>>16)&255,(col>>8)&255,col&255,255);
        Colors.Append({shade,shade,shade});
        if(V::DotProduct(V::CrossProduct(b-a,c-a),na)>0.)Index.Append({n,n+2,n+1});
        else Index.Append({n,n+1,n+2});
    }
    void box(V p,V dim,int col,double=0.){
        for(int f=0;f<3;f++)for(int i:{-1,1}){
            V u=X*dim.X*.5,v=Y*dim.Y*.5,w=Z*dim.Z*.5;
            if(f==1)Swap(u,w);
            if(f==2)Swap(v,w);
            w*=i;V n=w.GetSafeNormal();
            tri(p+w-u-v,p+w+u-v,p+w+u+v,n,n,n,col);
            tri(p+w-u-v,p+w+u+v,p+w-u+v,n,n,n,col);
        }
    }
    void rod(V a,V b,double r,int col,int n=12,double=0.){
        V axis=(b-a).GetSafeNormal(),u=V::CrossProduct(axis,FMath::Abs(axis.Z)>.97?Y:Z).GetSafeNormal(),v=V::CrossProduct(axis,u);
        V l=u;
        for(int j=1;j<=n;j++){
            double k=2*pi*j/n; V m=u*cos(k)+v*sin(k),tl=a+l*r,tr=a+m*r,bl=b+l*r,br=b+m*r;
            tri(tl,tr,br,l,m,m,col);tri(tl,br,bl,l,m,l,col);
            tri(a,tl,tr,-axis,-axis,-axis,col);tri(b,bl,br,axis,axis,axis,col);l=m;
        }
    }
    void ring(V p,V norm,double radius,double thick,int col,int n=64,double=0.){
        V u=V::CrossProduct(norm,FMath::Abs(norm.Z)>.97?Y:Z).GetSafeNormal(),v=V::CrossProduct(norm,u);
        auto q=[&](double a){return p+radius*(u*cos(a)+v*sin(a));};
        for(int i=0;i<n;++i)rod(q(2*pi*i/n),q((2*pi*i+2*pi+0.22)/n),thick,col,7);
    }
    void Draw(UProceduralMeshComponent* Mesh,int32 Part,bool Fresh)const{
        TArray<FProcMeshTangent> Tangents;
        TArray<FVector2D> UV;
        if(Fresh)Mesh->CreateMeshSection(Part,P,Index,N,UV,Colors,Tangents,false);
        else Mesh->UpdateMeshSection(Part,P,N,UV,Colors,Tangents);
    }
    #include "WorkshopSet.inl"
};
}
#include "WorkshopScene.inl"
