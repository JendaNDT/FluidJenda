#include "ValleyView.h"
#include "Valley.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"

namespace
{
using Vec = FVector;
using UV = FVector2D;
using Tint = FLinearColor;
const Vec Up(0,0,1), East(1,0,0), North(0,1,0);

struct FSurface
{
    TArray<Vec> P,N;
    TArray<int32> I;
    TArray<UV> Tex,Flow;
    TArray<Tint> C;
    TArray<FProcMeshTangent> T;

    void Vertex(Vec Point, Vec Normal, UV Coord, Tint Color, Vec Tangent=East)
    {
        P.Add(Point*100);
        N.Add(Normal);
        Tex.Add(Coord);
        C.Add(Color);
        T.Emplace((Tangent-Normal*(Normal|Tangent)).GetSafeNormal(),false);
    }

    void Face(int A,int B,int D,int E)
    {
        I.Append({A,D,B,B,D,E});
    }

    void Panel(Vec A,Vec X,Vec Y,Tint Color,double Tile=2.)
    {
        const int Base=P.Num();
        const Vec Normal=(X^Y).GetSafeNormal();
        const double U=X.Size()/Tile, V=Y.Size()/Tile;
        Vertex(A,Normal,{0,0},Color,X);
        Vertex(A+X,Normal,{U,0},Color,X);
        Vertex(A+Y,Normal,{0,V},Color,X);
        Vertex(A+X+Y,Normal,{U,V},Color,X);
        Face(Base,Base+1,Base+2,Base+3);
    }

    void Box(Vec A,Vec Dimensions,Tint Color)
    {
        const Vec X=East*Dimensions.X,Y=North*Dimensions.Y,Z=Up*Dimensions.Z;
        Panel(A+Z,X,Y,Color); Panel(A,Y,X,Color);
        Panel(A,X,Z,Color); Panel(A+Y,Z,X,Color);
        Panel(A,Z,Y,Color); Panel(A+X,Y,Z,Color);
    }

    void Submit(UProceduralMeshComponent* Target, int Section=0) const
    {
        Target->CreateMeshSection_LinearColor(Section,P,I,N,Tex,Flow,{}, {},C,T,false,false);
    }
};

template<class T> T* Part(AActor* Owner)
{
    auto* Item=NewObject<T>(Owner);
    Item->SetMobility(EComponentMobility::Movable);
    if (!Owner->GetRootComponent()) Owner->SetRootComponent(Item);
    else Item->SetupAttachment(Owner->GetRootComponent());
    Item->RegisterComponent();
    return Item;
}

double Noise(double X,double Y,double F)
{
    return FMath::PerlinNoise2D(UV(X*F+23.47,Y*F+9.56));
}

// Extend the banks outside the numerical domain, with a continuous seam at its edge.
// The dam is a discontinuity. Never interpolate a corner across it.
double Elevation(const Lab::Valley& V,double X,double Y,bool Reservoir)
{
    const auto& F=V.field;
    const int L=Reservoir?0:F.section,R=Reservoir?F.section-1:F.nx-1;
    const double U=FMath::Clamp(X/F.dx-.5,double(L),double(R));
    const double W=FMath::Clamp(Y/F.dx-.5,0.,double(F.ny-1));
    const int A=int(U),B=int(W);
    auto Row=[&](int J) {
        const auto* C=&F.cells[J*F.nx];
        return FMath::Lerp(C[A].bed,C[FMath::Min(A+1,R)].bed,U-A);
    };
    double Z=FMath::Lerp(Row(B),Row(FMath::Min(B+1,F.ny-1)),W-B);
    // Close the dry shoulders above the highest impounded level. The field has
    // different left/right cross-sections, so joining them below the crest would
    // hide the hydraulic discontinuity.
    if (Z>3.) Z=3.+(Z-3.)/(1.+.064*(Z-3.));
    if (!Reservoir && X<49. && Z>2.65)
    {
        const double Shoulder=Elevation(V,36.,Y,true);
        const double Mix=FMath::SmoothStep(2.65,3.,Z)*(1.-FMath::SmoothStep(36.,49.,X));
        Z=FMath::Lerp(Z,Shoulder,Mix);
    }
    const double D=FMath::Max(FMath::Abs(X-64.)-64.,FMath::Abs(Y-32.)-32.);
    const double Margin=FMath::Max(0.,D);
    if(X<0) Z+=FMath::Min(2.,-X*.62);
    const double Rugged=FMath::SmoothStep(.3,4.,Z-(Reservoir?2.45:0.));
    Z+=FMath::SmoothStep(0.,6.,FMath::Abs(X-36))*Rugged*(Noise(X,Y,.26)*.46+Noise(X,Y,.072)*1.6);
    // Let the downstream river leave the scene below the last row of cells.
    if (X>128.) Z-=Margin*.14;
    const double Hills=9.+Margin*.22+Noise(X,Y,.021)*11.+Noise(X,Y,.071)*2.5;
    return FMath::Lerp(Z,Hills,FMath::SmoothStep(0.,X>128.?66.:29.,Margin));
}

double Land(const Lab::Valley& V,double X,double Y)
{
    return Elevation(V,X,Y,X<36.);
}

void Banks(const Lab::Valley& V,FSurface& S)
{
    for(int Side=0;Side<2;++Side)
    {
        auto Axis=[](int Size,bool ExtendLeft,bool ExtendRight) {
            TArray<double> Values;
            if(ExtendLeft) for(int K=80;K>0;--K) Values.Add(.0-K-.014*K*K);
            for(int K=0;K<=Size*2;++K) Values.Add(.5*K);
            if(ExtendRight) for(int K=1;K<=80;++K) Values.Add(Size+K+.014*K*K);
            return Values;
        };
        auto Xs=Axis(Side?92:36,!Side,Side!=0);
        auto Ys=Axis(64,true,true);
        const int Stride=Xs.Num();
        auto H=[&](double X,double Y) { return Elevation(V,X,Y,!Side); };
        for(int J=0;J<Ys.Num();++J) for(int K=0;K<Stride;++K)
        {
            const double X=Xs[K]+(Side?36:0),Y=Ys[J],Z=H(X,Y);
            const Vec Normal=Vec(H(X-.24,Y)-H(X+.24,Y),H(X,Y-.24)-H(X,Y+.24),.48).GetSafeNormal();
            const double Channel=Side?FMath::Abs(Y-32-7*FMath::Sin((X-36)*.084))-4.6:(Z-2.6)*2.2;
            const double Road=FMath::Min(FMath::Abs(X-65),FMath::Abs(X-102))+FMath::Max(0.,FMath::Abs(Y-32)-24.)*.57;
            const double Verge=FMath::SmoothStep(1.7,2.4,Road);
            const double Grass=FMath::SmoothStep(-.2,1.9,Channel+Noise(X,Y,.38)*1.25)*Verge;
            const double Rock=FMath::SmoothStep(.12,.43,1-Normal.Z+Noise(X,Y,.15)*.15)*Verge;
            const double Shade=.57+.26*Noise(X,Y,.08)+.12*Noise(X,Y,.4);
            const int A=S.P.Num();
            S.Vertex({X,Y,Z},Normal,{X*.36+.07*Z,Y*.36+.14*Z},Tint(Grass,Rock,Shade));
            if(J && K) S.Face(A-Stride-1,A-Stride,A-1,A);
        }
    }
}

void Boulder(FSurface& S, FRandomStream& Rand, Vec O, Vec Size)
{
    const double Gray=Rand.FRandRange(.32,.89);
    const int M=9;
    for(int J=0;J<=5;++J) for(int K=0;K<=M;++K)
    {
        const double Az=2*PI*K/M, El=PI*(J*.2-.5);
        const Vec D(FMath::Cos(Az)*FMath::Cos(El),FMath::Sin(Az)*FMath::Cos(El),FMath::Sin(El));
        const double R=1.+.32*FMath::PerlinNoise3D(D*1.6+O);
        const Vec A=O+Size*D*R;
        const int I=S.P.Num();
        S.Vertex(A,(D/Size).GetSafeNormal(),{K*Size.X*.34,J*Size.Z*.31},
            Tint(Gray,Gray*.96,Gray*.86),Vec(-FMath::Sin(Az),FMath::Cos(Az),0));
        if(J && K) S.Face(I-M-2,I-M-1,I-1,I);
    }
}

void Fir(FSurface& Trunks,FSurface& Tips,FRandomStream& Random,Vec Base,double Height,int Count)
{
    const double Width=Height*Random.FRandRange(.155,.24);
    const double Foot=Random.FRandRange(.035,.22);
    for(int J=0;J<=1;++J) for(int K=0;K<=9;++K)
    {
        const double A=K*2*PI/9;
        const Vec D(FMath::Cos(A),FMath::Sin(A),0);
        const int I=Trunks.P.Num();
        Trunks.Vertex(Base+D*(Height*(J?.002:.014))+Up*(Height*J),D,{K/9.,Height*J*.6},
                      Tint(.43f,.39f,.33f),Up^D);
        if(J && K) Trunks.Face(I-11,I-10,I-1,I);
    }
    const double Start=Random.FRand()*6.28, Value=Random.FRandRange(.48,1.);
    for(int I=0;I<Count;++I)
    {
        const double T=double(I)/Count;
        const double A=Start+I*2.39996+Random.FRandRange(-.3,.3);
        const Vec D(FMath::Cos(A),FMath::Sin(A),0);
        const Vec Right=Up^D;
        const double Radius=Width*FMath::Pow(1.-T,.71)*Random.FRandRange(.71,1.23);
        const Vec Stem=Base+Up*(Height*(Foot+(1-Foot)*T));
        const double Bright=Value*(.49+.46*T)*Random.FRandRange(.76,1.1);
        const double Bend=Random.FRandRange(-.48,.06)+T*.64;
        const double Roll=Random.FRandRange(-.65,.65);
        for(int J=0;J<=2;++J)
        {
            const double U=J*.5;
            const Vec Center=Stem+(D*U+Up*(U*Bend-.15*FMath::Sin(U*PI)))*Radius;
            const int Id=Tips.P.Num();
            for(int K : {-1,1})
            {
                const Vec P=Center+(Right+Up*Roll)*(K*Radius*.7);
                const Vec Normal=(Up*.83+D*.42-Right*Roll).GetSafeNormal();
                const double C=Bright*(.48+.52*U);
                Tips.Vertex(P,Normal,{K>0?1.:0.,1-U},Tint(.85*C,C,C*.93),Right);
            }
            if(J) Tips.Face(Id-2,Id-1,Id,Id+1);
        }
    }
}

void Wilderness(const Lab::Valley& V,FSurface& Rocks,FSurface& Trunks,FSurface& Tips,FSurface& Blades)
{
    FRandomStream R(6423);
    auto Range=[&](double A,double B){return R.FRandRange(float(A),float(B));};
    for(int K=0;K<2590;++K)
    {
        const double X=Range(-62,190),Y=Range(-64,128),Z=Land(V,X,Y);
        const bool Near=X>0 && X<128 && Y>0 && Y<64;
        if(Z<(X<36?3.2:1.55) || (Near && (FMath::Abs(X-36)<2 || FMath::Abs(X-65)<3 || FMath::Abs(X-102)<3))) continue;
        if(Noise(X,Y,.048)<-.23 || (Near && R.FRand()<.41)) continue;
        Fir(Trunks,Tips,R,{X,Y,Z-.48},Range(4.5,16.5),Near?198:81);
    }
    for(int K=0;K<1640;++K)
    {
        const double X=Range(.1f,128);
        const double Y=X<36?Range(4,59):32+7*FMath::Sin((X-36)*.084f)+(R.FRand()<.5f?-1.:1.)*Range(3.55f,13.);
        const double Z=Land(V,X,Y);
        if((X<36 && Z<2.13) || FMath::Abs(X-65)<2.1 || FMath::Abs(X-102)<2.4 || FMath::Abs(X-36)<1.3) continue;
        const double Size=.055+FMath::Pow(R.FRand(),4.f)*(Z>2.6?.97:.46);
        Boulder(Rocks,R,{X,Y,Z-Size*.19f},Vec(Size,Size*Range(.66f,1.4f),Size*Range(.53f,1.03f)));
    }
    // Broken bands of bank stone and young firs avoid a uniform tree line.
    for(int K=0;K<610;++K)
    {
        const double X=Range(0,128);
        const double Y=X<36?Range(4,60):32+7*FMath::Sin((X-36)*.084)+(R.FRand()<.5?-1.:1.)*Range(5.2,9.3);
        const double Z=Land(V,X,Y);
        if((X<36 && Z<2.57) || FMath::Abs(X-65)<2.2 || FMath::Abs(X-102)<2.3 ||
            FMath::Abs(X-36)<1.9 || Noise(X,Y,.15)<-.18) continue;
        if(K%3==0)
            Fir(Trunks,Tips,R,{X,Y,Z-.17},Range(.73,3.1),62);
        else
        {
            for(int J=0;J<6;++J)
            {
                const double U=X+Range(-1,1),W=Y+Range(-1,1),Rad=Range(.03,.24);
                Boulder(Rocks,R,{U,W,Land(V,U,W)-Rad*.13},{Rad,Rad*.78,Rad*.63});
            }
        }
    }
    for(int K=0;K<38800;++K)
    {
        const double X=Range(-3,131),Y=Range(-4,68);
        const double Z=Land(V,X,Y);
        if((X<36?Z<2.6:FMath::Abs(Y-32-7*FMath::Sin((X-36)*.084))<4.7) ||
           FMath::Abs(X-65)<2 || FMath::Abs(X-102)<2 || FMath::Abs(X-36)<1 || Noise(X,Y,.35)<-.12) continue;
        const double H=Range(.11f,.41f);
        const float Hue=Range(.65f,1.35f);
        for(int J=0;J<8;++J)
        {
            const double A=J*2.39f+Range(-.4f,.4f);
            const Vec Dir(FMath::Cos(A),FMath::Sin(A),0);
            const Vec Spot=Vec(X,Y,Z-.012f)+Dir*Range(.0f,.13f);
            const Vec Edge=(Dir^Up)*Range(.005f,.021f);
            const Tint Root(.027f,.043f,.012f), Tip(.18f*Hue,.22f*Hue,.044f*Hue);
            const int I=Blades.P.Num();
            Blades.Vertex(Spot-Edge,Up,{0,0},Root);
            Blades.Vertex(Spot+Edge,Up,{1,0},Root);
            Blades.Vertex(Spot+(Up*Range(.58f,1.1f)+Dir*Range(.2f,.82f))*H,Up,{.5f,1},Tip);
            Blades.I.Append({I,I+2,I+1});
        }
    }
}

void Structure(const Lab::Valley& V, FSurface& Wall, FSurface& Steel)
{
    const Tint Concrete(.57f,.56f,.52f), Dark(.055f,.078f,.075f), Rust(.49f,.15f,.035f);
    // Each transverse panel follows its own crest, including the expanding breach.
    const auto& F=V.field;
    for(int J=0;J<F.ny;++J)
    {
        const double Y=J*F.dx;
        const double Top=F.cells[J*F.nx+F.section-1].east;
        if (Top<=0) continue;
        const double Sill=Y>=29 && Y<35 && V.breachStart<0?.85*V.gate:-.25;
        if(Top>Sill) Wall.Box({35.56,Y,Sill},{.88,F.dx,Top-Sill},Concrete);
        if(Top<3.) continue;
        Wall.Box({35.48f,Y,3.},{1.04f,F.dx,.15f},Tint(.75f,.74f,.72f));
        if((Y<=25 || Y>=39) || V.breachStart<0)
        {
            if(FMath::IsNearlyZero(FMath::Fmod(Y,2.),.001))
                Steel.Box({36.29,Y,3.15},{.048,.048,.96},Rust);
            for(double Z:{3.65,4.08}) Steel.Box({36.29,Y,Z},{.041,F.dx,.041},Rust);
        }
    }
    for(int I=-6;I<=6;++I)
    {
        if(I==0 || (V.breachStart>=0 && FMath::Abs(I)<=2)) continue;
        const double Y=32.+I*3.25;
        Wall.Box({35.22,Y-.28,-.35},{1.74,.56,3.68},Concrete);
        Wall.Box({35.12,Y-.33,3.33},{1.94,.66,.13},Concrete);
    }
    if(V.breachStart<0)
    {
        const double Base=.85*V.gate;
        Steel.Box({36.446,29,Base},{.085,6,1.42},Dark);
        for(double Z:{.07,.75,1.35}) Steel.Box({36.53,29,Base+Z},{.12,6,.065},Rust);
        for(double Y:{29.3,30.4,31.5,32.5,33.6,34.7})
            Steel.Box({36.53,Y,Base},{.095,.055,1.42},Dark);
        for(double Y:{29.6,34.4})
        {
            Steel.Box({36.56,Y,Base+1.35},{.075,.075,2.4-Base},Dark);
            Steel.Box({36.27,Y-.16,3.18},{.48,.39,.61},Rust);
            Steel.Box({36.24,Y-.19,3.79},{.54,.45,.045},Dark);
            for(double Z:{3.36,3.42,3.48,3.54})
                Steel.Box({36.745,Y-.11,Z},{.02,.28,.024},Dark);
            Steel.Box({36.515,Y-.02,1.75},{.16,.145,1.52},Dark);
        }
    }
    // Graduated staff gauges are fixed to the two spillway piers.
    if(V.breachStart<0) for(double Y:{28.75,35.25})
    {
        Steel.Box({36.964,Y-.085,.02},{.022,.17,2.93},Tint(.85f,.81f,.66f));
        for(int I=1;I<30;++I)
            Steel.Box({36.987,Y-.08,I*.1},{.009,I%5==0?.16:.076,.042},I%10<5?Rust:Dark);
    }
    // Raised crossing on the second route. The solver uses a 65 cm deck offset.
    for(int J=7;J<57;++J)
    {
        const double Z=Land(V,102,J)+.65;
        const double Rise=Land(V,102,J+1)+.65-Z;
        const Vec Run(0,1,Rise);
        Wall.Panel({100,J+.0,Z},East*4,Run,Concrete);
        Wall.Panel({100,J+.0,Z-.25},Run,East*4,Concrete);
        Wall.Panel({100,J+.0,Z-.25},Up*.25,Run,Concrete);
        Wall.Panel({104,J+.0,Z-.25},Run,Up*.25,Concrete);
        for(double X:{100.1,103.84})
        {
            if(J%4==0) Wall.Box({X-.085,J-.12,Z-1.42},{.22,.25,1.18},Concrete);
            Steel.Box({X,J+.0,Z},{.065,.065,.75},Dark);
            Steel.Panel({X,J+.0,Z+.72},Run,Up*.07,Rust);
            Steel.Panel({X+.065,J+.0,Z+.72},Up*.07,Run,Rust);
            Steel.Panel({X,J+.0,Z+.79},East*.065,Run,Rust);
        }
    }
}

// Corners on each side of the barrier only average wet neighbours on that side.
// Leave the physics untouched. The second UV set carries velocity in m/s.
void Liquid(const Lab::Valley& V,FSurface& S)
{
    const auto& F=V.field;
    for(int Side=0;Side<2;++Side)
    {
        const int L=Side?F.section:0,R=Side?F.nx:F.section;
        const int Base=S.P.Num(),Stride=R-L+1;
        for(int J=0;J<=F.ny;++J) for(int I=L;I<=R;++I)
        {
            double Level=0,Depth=0,FluxX=0,FluxY=0;
            int Count=0;
            for(int Y=FMath::Max(J-1,0);Y<=FMath::Min(J,F.ny-1);++Y)
            for(int X=FMath::Max(I-1,L);X<=FMath::Min(I,R-1);++X)
            {
                const auto& C=F.cells[Y*F.nx+X];
                if(C.water.h<.001) continue;
                Level+=C.bed+C.water.h;
                Depth+=C.water.h;
                FluxX+=C.water.qx;
                FluxY+=C.water.qy;
                ++Count;
            }
            const double X=I*F.dx,Y=J*F.dx;
            const UV Vel=Depth>0?UV(FluxX/Depth,FluxY/Depth):UV::ZeroVector;
            const double Speed=Vel.Size();
            const double Spray=Side && X<44. && V.discharge>0. && Speed>.75 ? FMath::Max(0.,1.-(X-36.)*.125) : 0.;
            const double Foam=FMath::Clamp((Speed-2.65)*.126+Spray*.61,0.,.9);
            S.Vertex({X,Y,Count?Level/Count:0.},Up,{X,Y},
                     Tint(Count?FMath::Min(1.,Depth/Count*.58):0.,FMath::Min(1.,Speed*.29),Foam));
            S.Flow.Add(Vel);
        }
        for(int J=0;J<F.ny;++J) for(int I=L;I<R;++I)
        {
            const auto& C=F.cells[J*F.nx+I];
            if(C.water.h<.001) continue;
            const int A=Base+J*Stride+I-L;
            S.Face(A,A+1,A+Stride,A+Stride+1);
            const Vec Normal=((S.P[A+1]-S.P[A])^(S.P[A+Stride]-S.P[A])).GetSafeNormal();
            for(int Index:{A,A+1,A+Stride,A+Stride+1}) S.N[Index]+=Normal;
        }
    }
    // Reconnect only the submerged, breached intervals. A closed gate must
    // retain two separate water levels even when both adjoining cells are wet.
    if(V.breachStart>=0)
    {
        const int UpperStride=F.section+1, LowerStride=F.nx-F.section+1;
        const int Lower=(F.ny+1)*UpperStride;
        for(int J=0;J<F.ny;++J)
        {
            const auto& Left=F.cells[J*F.nx+F.section-1];
            const auto& Right=F.cells[J*F.nx+F.section];
            if(Left.water.h<.001 || Right.water.h<.001 || Left.east>=Left.bed+Left.water.h) continue;
            const int A=J*UpperStride+F.section,B=Lower+J*LowerStride;
            S.Face(A,B,A+UpperStride,B+LowerStride);
        }
    }
    for(int I=0;I<S.N.Num();++I)
    {
        S.N[I].Normalize();
        S.T[I]=FProcMeshTangent((East-S.N[I]*S.N[I].X).GetSafeNormal(),false);
    }
}
}

bool FValleyView::Start(UWorld& World,APlayerController& PC,const Lab::Valley& V)
{
    auto* Owner=World.SpawnActor<AActor>();
    Part<USceneComponent>(Owner);
    auto Mesh=[&](const TCHAR* Name)
    {
        auto* Item=Part<UProceduralMeshComponent>(Owner);
        Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Material=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Valley/M_%s.M_%s"),Name,Name));
        if(!Material) UE_LOG(LogTemp,Error,TEXT("Valley material missing: %s"),Name);
        Item->SetMaterial(0,Material);
        return Item;
    };
    {
        FSurface Dome;
        for(int J=0;J<=36;++J) for(int I=0;I<=72;++I)
        {
            const double A=2*PI*I/72, B=PI*(J/36.-.5);
            const Vec Dir(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B));
            const int K=Dome.P.Num();
            Dome.Vertex(Dir*2400,-Dir,{0,0},Tint::White);
            if(J && I) Dome.Face(K-74,K-73,K-1,K);
        }
        auto* Sky=Mesh(TEXT("Sky"));
        Sky->SetCastShadow(false);
        Dome.Submit(Sky);
    }
    {
        FSurface Terrain;
        Banks(V,Terrain);
        Terrain.Submit(Mesh(TEXT("Banks")));
    }
    {
        FSurface Rocks,Trunks,Tips,Grass;
        Wilderness(V,Rocks,Trunks,Tips,Grass);
        Rocks.Submit(Mesh(TEXT("Rock")));
        Trunks.Submit(Mesh(TEXT("Trunk")));
        Tips.Submit(Mesh(TEXT("Fir")));
        Grass.Submit(Mesh(TEXT("Grass")));
    }
    Gate=Mesh(TEXT("Concrete"));
    Gate->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Valley/M_Alloy.M_Alloy")));
    Water=Mesh(TEXT("Current"));
    Water->SetCastShadow(false);
    Current=Water->CreateDynamicMaterialInstance(0);
    if(!Current) return false;
    Refresh(V);

    auto* Sun=Part<UDirectionalLightComponent>(Owner);
    Sun->SetForwardShadingPriority(1);
    Sun->SetWorldRotation(FRotator(-41,116,0));
    Sun->SetIntensity(5.4f);
    // Broad, cool bounce from the open sky in the steep sided ravine.
    auto* Fill=Part<UDirectionalLightComponent>(Owner);
    Fill->SetCastShadows(false);
    Fill->SetWorldRotation(FRotator(-56,-45,0));
    Fill->SetIntensity(1.04f);
    Fill->SetLightColor(Tint(.62f,.78f,1.f));
    Sun->SetLightColor(Tint(1.f,.875f,.71f));
    Sun->SetDynamicShadowDistanceMovableLight(18000.f);
    Sun->SetDynamicShadowCascades(4);
    Sun->SetLightSourceAngle(1.3f);
    auto* Haze=Part<UExponentialHeightFogComponent>(Owner);
    Haze->SetFogDensity(.023f);
    Haze->SetFogHeightFalloff(.19f);
    Haze->SetFogInscatteringColor(Tint(.46f,.61f,.74f));
    Haze->SetStartDistance(2100.f);
    Haze->SetFogCutoffDistance(120000.f);
    auto* SkyLight=Part<USkyLightComponent>(Owner);
    SkyLight->SkyDistanceThreshold=55000.f;
    SkyLight->SetWorldLocation({6400,3200,4500});
    SkyLight->SetLowerHemisphereColor(Tint(.12f,.135f,.14f));
    SkyLight->SetIntensity(.95f);
    SkyLight->RecaptureSky();

    Camera=World.SpawnActor<ACameraActor>();
    auto* Lens=Camera->GetCameraComponent();
    Lens->SetConstraintAspectRatio(false);
    Lens->SetFieldOfView(78);
    auto& Post=Lens->PostProcessSettings;
    Post.bOverride_AutoExposureMethod=true;
    Post.AutoExposureMethod=AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_AutoExposureBias=true;
    Post.AutoExposureBias=0;
    Post.bOverride_MotionBlurAmount=true;
    Post.MotionBlurAmount=0;
    Post.bOverride_AmbientOcclusionIntensity=true;
    Post.AmbientOcclusionIntensity=1.1f;
    if(FParse::Param(FCommandLine::Get(),TEXT("ValleyTour"))) Tour=1;
    Preset(1);
    PC.SetViewTarget(Camera);
    PC.SetInputMode(FInputModeGameOnly());
    PC.SetShowMouseCursor(false);
    UE_LOG(LogTemp,Display,TEXT("FluidJenda Valley 3D ready (%dx%d)"),V.field.nx,V.field.ny);
    return true;
}

void FValleyView::Preset(int Index)
{
    Vec Look;
    switch(Index)
    {
        case 2: Eye={46,39,2.4}; Look={36,31,1.85}; break;
        case 3: Eye={71,35,2.1}; Look={57,38,1.1}; break;
        case 4: Eye={64,-9,91}; Look={64,26,0}; break;
        default: Eye={5,21,5.1}; Look={28,44,3.4}; break;
    }
    Aim=(Look-Eye).Rotation();
    Camera->SetActorLocationAndRotation(Eye*100,Aim);
}

void FValleyView::Refresh(const Lab::Valley& V)
{
    if(LastTick!=V.tick)
    {
        FSurface Sheet;
        Liquid(V,Sheet);
        Sheet.Submit(Water);
        LastTick=V.tick;
    }
    const double Progress=V.breachStart<0?-1.:FMath::Min(4.,V.field.time-V.breachStart);
    if(Opening!=V.gate || Failure!=Progress)
    {
        FSurface Stone,Metal;
        Structure(V,Stone,Metal);
        Stone.Submit(Gate);
        Metal.Submit(Gate,1);
        Failure=Progress;
        Opening=V.gate;
    }
}

void FValleyView::Frame(APlayerController& PC,const Lab::Valley& V,float Dt,bool Changed)
{
    if(Tour)
    {
        if(Tour==100) Preset(2);
        if(Tour==145) Preset(3);
        if(Tour==190) Preset(4);
        if(Tour==93 || Tour==138 || Tour==183 || Tour==228)
        {
            const FString Path=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/Valley-%d.png"),Tour);
            FScreenshotRequest::RequestScreenshot(Path,false,false);
        }
        if(Tour>=236) FPlatformMisc::RequestExit(false);
        ++Tour;
    }
    if(Changed) { LastTick=-1; Failure=-2; }
    Refresh(V);
    // Interpolate the optical detail between the solver's 100 ms ticks.
    if (Changed || Tour || V.field.time<DetailTime || V.field.time-DetailTime>.25)
        DetailTime=V.field.time;
    else DetailTime=FMath::Min(V.field.time,DetailTime+Dt);
    Current->SetScalarParameterValue(TEXT("Seconds"),DetailTime);
    if(PC.WasInputKeyJustPressed(EKeys::M)) Map=!Map;
    if(PC.WasInputKeyJustPressed(EKeys::Tab)) Overlay=!Overlay;
    if(Map) return;
    if(PC.WasInputKeyJustPressed(EKeys::One) || PC.WasInputKeyJustPressed(EKeys::NumPadOne)) Preset(1);
    if(PC.WasInputKeyJustPressed(EKeys::Two) || PC.WasInputKeyJustPressed(EKeys::NumPadTwo)) Preset(2);
    if(PC.WasInputKeyJustPressed(EKeys::Three) || PC.WasInputKeyJustPressed(EKeys::NumPadThree)) Preset(3);
    if(PC.WasInputKeyJustPressed(EKeys::Four) || PC.WasInputKeyJustPressed(EKeys::NumPadFour)) Preset(4);
    float DX,DY;
    PC.GetInputMouseDelta(DX,DY);
    auto Axis=[&](FKey Pos,FKey Neg){return int(PC.IsInputKeyDown(Pos))-int(PC.IsInputKeyDown(Neg));};
    Aim.Yaw+=DX*.14+Axis(EKeys::Right,EKeys::Left)*Dt*70;
    Aim.Pitch=FMath::Clamp(Aim.Pitch+DY*.14+Axis(EKeys::Up,EKeys::Down)*Dt*65,-89.,89.);
    const Vec Move=Aim.Vector()*Axis(EKeys::W,EKeys::S)+FRotator(0,Aim.Yaw+90,0).Vector()*Axis(EKeys::D,EKeys::A)+Up*Axis(EKeys::E,EKeys::Q);
    const double Speed=PC.IsInputKeyDown(EKeys::LeftShift)?23.:(PC.IsInputKeyDown(EKeys::LeftControl)?1.4:6.);
    Eye+=Move.GetSafeNormal()*(Speed*FMath::Min(Dt,.1f));
    Eye.X=FMath::Clamp(Eye.X,-11.,139.);
    Eye.Y=FMath::Clamp(Eye.Y,-12.,76.);
    Eye.Z=FMath::Clamp(Eye.Z,Land(V,Eye.X,Eye.Y)+.38,103.);
    Camera->SetActorLocationAndRotation(Eye*100,Aim);
}

