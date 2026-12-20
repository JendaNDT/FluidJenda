#include "TankView.h"
#include "FluidJendaVolumeComponent.h"
#include "ProceduralMeshComponent.h"

// Surface nets on the dual (cell-centred) grid. The dry ghost layer
// closes the surface along walls. No assumption of one height per column.
void FTankView::Mesh()
{
    Stream->SetVisibility(Visible && !Cut);
    if(!Visible || Cut) return;
    auto State=Field->Acquire().Snapshot;
    const auto& Grid=*State->Find(69);
    const auto& Config=Grid.Config();
    TArray<FVector> P,N;
    TArray<int32> I,Node;
    TArray<FLinearColor> Dye;
    const int SX=Config.nx+1,SY=Config.ny+1,SZ=Config.nz+1;
    const int Stride[3]={1,SX,SX*SY};
    Node.Init(INDEX_NONE,SX*SY*SZ);
    auto Triangle=[&](int A,int B,int C) {
        const auto Cross=(P[B]-P[A])^(P[C]-P[A]);
        N[A]+=Cross; N[B]+=Cross; N[C]+=Cross;
        I.Append({A,C,B});
    };
    constexpr double Iso=.5;
    for(int K=-1;K<Config.nz;++K) for(int J=-1;J<Config.ny;++J) for(int X=-1;X<Config.nx;++X) {
        double V[8];
        int Mask=0;
        for(int B=0;B<8;++B) {
            const auto* Cell=Grid.Cell(X+(B&1),J+((B>>1)&1),K+(B>>2));
            V[B]=Cell ? Cell->alpha : 0.;
            if(V[B]>=Iso) Mask|=1<<B;
        }
        if(!Mask || Mask==255) continue;
        FVector Centre=FVector::ZeroVector;
        int Num=0;
        for(int Axis=0;Axis<3;++Axis) for(int B=0;B<8;++B) {
            const int Edge=1<<Axis;
            if((B&Edge) || (V[B]>=Iso)==(V[B+Edge]>=Iso)) continue;
            Centre+=FVector(B&1,(B>>1)&1,B>>2);
            Centre[Axis]+=(Iso-V[B])/(V[B+Edge]-V[B]);
            ++Num;
        }
        const int M=(X+1)+SX*((J+1)+SY*(K+1));
        const auto Point=(FVector(X+.5-Config.nx*.5,J+.5-Config.ny*.5,K+.5)+Centre/Num)*(100*Config.dx);
        Node[M]=P.Add(Point);
        N.Add(FVector::ZeroVector);
        for(int Axis=0;Axis<3;++Axis) {
            if((V[0]>=Iso)==(V[1ULL<<Axis]>=Iso)) continue;
            int U=Stride[(Axis+1)%3],VStride=Stride[(Axis+2)%3];
            if(V[0]<Iso) Swap(U,VStride);
            const int A=Node[M],B=Node[M-U],C=Node[M-U-VStride],D=Node[M-VStride];
            Triangle(A,B,C); Triangle(A,C,D);
        }
    }
    TArray<FProcMeshTangent> T;
    for(int Id=0;Id<P.Num();++Id) {
        auto& Normal=N[Id];
        if(!Normal.Normalize()) Normal=FVector::UpVector;
        const float Top=float(FMath::Max(Normal.Z,0.));
        const float Depth=float(FMath::Clamp((P[Id].Z-(P[Id].X<-45?60.:0.))/65.,0.,1.));
        Dye.Emplace(.005f+.06f*Top,.135f+.27f*Depth+.29f*Top,.37f+.4f*Depth+.21f*Top,.73f-.13f*Top);
        const auto Axis=FMath::Abs(Normal.X)<.85 ? FVector::ForwardVector : FVector::RightVector;
        T.Emplace((Axis-Normal*(Axis|Normal)).GetSafeNormal(),false);
    }
    Stream->CreateMeshSection_LinearColor(0,P,I,N,{}, {}, {}, {},Dye,T,false,false);
}

