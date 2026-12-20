#include "TankView.h"
#include "FluidJendaVolumeComponent.h"
#include "GameFramework/HUD.h"

namespace {
const FLinearColor Ink(.83f,.92f,.98f),Aqua(.17f,.86f,1.f),Amber(1.f,.49f,.13f),Panel(.006f,.017f,.034f,.88f);
}

void FTankView::Draw(AHUD& HUD,float W,float H)
{
    if(!Field) return;
    const float S=FMath::Min(W/1440.f,H/810.f);
    if(Cut && Visible) Section(HUD,W,H,S);
    if(!Overlay) return;
    const auto State=Field->Acquire().Snapshot;
    const auto* Grid=State->Find(69);
    auto Text=[&](const FString& T,float X,float Y,FLinearColor Color,float Size) {
        HUD.DrawText(T,Color,X*S,Y*S,nullptr,Size*S);
    };
    HUD.DrawRect(Panel,26*S,23*S,352*S,69*S);
    HUD.DrawRect(Aqua,26*S,23*S,4*S,69*S);
    Text(TEXT("FLUIDJENDA    /    NÁDRŽ  01"),47,32,Ink,1.42f);
    if(Recording.IsValid())
        Text(FString::Printf(TEXT("ZÁZNAM     %.2f / %.2f s"),Written.load()*Lab::TankRun::Dt,FilmFrames*Lab::TankRun::Dt),47,62,Amber,1.03f);
    else if(FilmFile)
        Text(FString::Printf(TEXT("FILM     %.2f / %.2f s"),State->time,Film.Last()*Lab::TankRun::Dt),47,62,Aqua,1.03f);
    else Text(TEXT("STAVIDLO      3,00 × 0,90 × 1,50 m"),47,62,Aqua,1.03f);
    const float R=W/S-372;
    HUD.DrawRect(Panel,R*S,23*S,346*S,69*S);
    Text(Playing?TEXT("BĚŽÍ"):TEXT("PAUZA"),R+16,33,Playing?Aqua:Amber,1.28f);
    Text(FString::Printf(TEXT("t   %.2f s"),State->time),R+215,33,Ink,1.28f);
    const auto& C=Grid->Config();
    Text(FString::Printf(TEXT("%.1f l     /     %d × %d × %d     /     výstup 10 ms"),Grid->VolumeM3()*1000,C.nx,C.ny,C.nz),R+16,62,Ink,1.02f);
    const float Y=H/S-86;
    HUD.DrawRect(Panel,(W-1080*S)*.5f,Y*S,1080*S,65*S);
    const float L=(W/S-1080)*.5f+22;
    if(Notice>0) {
        HUD.DrawRect(Panel,(W-1080*S)*.5f,(Y-38)*S,1080*S,33*S);
        Text(Message,L,Y-32,Amber,1.12f);
    }
    if(Recording.IsValid())
        Text(TEXT("Počítám film na síti 80 × 24 × 40. Nádrž zůstává v pauze.       Z   dokončit záznam dříve"),L,Y+9,Amber,1.16f);
    else if(FilmFile) {
        HUD.DrawRect(Aqua,(W-1080*S)*.5f,Y*S,1080*S*DisplayFrame/Film.Last(),2*S);
        Text(TEXT("MEZERNÍK   běh / pauza     M / N   zpět / vpřed (se Shift o 1 s)     Home / End   začátek / konec     G   znovu     J   zpět do nádrže"),L,Y+9,Aqua,1.12f);
    }
    else
        Text(TEXT("MEZERNÍK   běh / pauza      N   krok      G   znovu      R   zavřít      K / L   uložit / načíst      Z   nahrát film      J   otevřít film"),L,Y+9,Aqua,1.12f);
    Text(TEXT("Šipky   otáčet     Kolečko   přiblížit     B / F / 3   šikmo / čelně / shora     C   řez     PgUp / PgDn   posun     V   voda     Tab   panel     P   snímek"),L,Y+36,Ink,1.02f);
}

void FTankView::Section(AHUD& HUD,float W,float H,float Scale)
{
    using R=Lab::TankRun;
    const auto B=Field->Acquire();
    const auto& C=B.Snapshot->Find(69)->Config();
    const float D=FMath::Min(W*.78f/C.nx,(H-265*Scale)/C.nz);
    const float X0=(W-C.nx*D)*.5f,Bottom=(H+C.nz*D)*.5f+15*Scale;
    const double Cm=100*C.dx;
    HUD.DrawRect(FLinearColor(.003f,.009f,.019f,.97f),0,0,W,H);
    HUD.DrawText(FString::Printf(TEXT("ŘEZ  XZ     /     Y  %+.3f cm       •       tlak  0 až 7 kPa       •       šipky  rychlost XZ"),(Slice+.5-C.ny*.5)*Cm),
        Ink,X0,Bottom-C.nz*D-36*Scale,nullptr,1.2f*Scale);
    for(int K=0;K<C.nz;++K) for(int I=0;I<C.nx;++I) {
        const float X=X0+D*I,Y=Bottom-D*(K+1);
        FluidJenda::VolumeProbe P;
        if(!B.Read(FVector(I+.5-C.nx*.5,Slice+.5-C.ny*.5,K+.5)*Cm,P)) continue;
        const float Pressure=FMath::Clamp(float(P.cell.pressurePa/7000.),0.f,1.f);
        const FLinearColor Water(.015f,.22f+.65f*Pressure,.82f-.35f*Pressure);
        const FLinearColor Air(.016f,.038f,.068f);
        const float Fill=float(P.cell.alpha);
        HUD.DrawRect(P.cell.beta?Air:FLinearColor(.21f,.28f,.33f),X,Y,D-1,D-1);
        if(Fill>.001f) HUD.DrawRect(Water,X,Y+(1-Fill)*(D-1),D-1,(D-1)*Fill);
        if(Fill<.1f || (I+K)%2) continue;
        FVector2D V(P.velocity.x,-P.velocity.z);
        const double Speed=V.Size();
        if(Speed<.05) continue;
        V/=Speed;
        FVector2D A(X+.5*D,Y+.5*D),End=A+V*(D*FMath::Min(1.25,Speed*.4));
        HUD.DrawLine(A.X,A.Y,End.X,End.Y,Ink,1.4f*Scale);
        for(int Sign:{-1,1}) {
            auto Tip=End-(V+FVector2D(-V.Y,V.X)*(.55*Sign))*(D*.16);
            HUD.DrawLine(Tip.X,Tip.Y,End.X,End.Y,Ink,1.4f*Scale);
        }
    }
    const float BaseCell=D*C.nx/R::X;
    HUD.DrawRect(Amber,X0+BaseCell*R::Gate-2*Scale,Bottom-D*C.nz,4*Scale,BaseCell*(R::Z-R::Sill-(DisplayFrame?R::Lift:0)));
}
