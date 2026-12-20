#include "TankView.h"
#include "Async/Async.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformFileManager.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"

namespace {
FString FilmDirectory()
{
    return FPaths::ProjectSavedDir()/TEXT("Tank69Films");
}
}

void FTankView::Notify(const FString& Text)
{
    Message=Text;
    Notice=5;
}

void FTankView::RecordFilm()
{
    FString Directory=FilmDirectory();
#if !UE_BUILD_SHIPPING
    if(CheckTick>=0) Directory=FPaths::ProjectSavedDir()/TEXT("Automation/Tank69");
#endif
    const FString Name=FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S-%s-"))+FGuid::NewGuid().ToString();
    const FString Path=Directory/(Name+TEXT(".fjfilm"));
    FilmPath=Path;
    Written=0;
    StopRecording=false;
    Recording=Async(EAsyncExecution::ThreadPool,[this,Directory,Path]() {
        using Movie=Lab::TankFilm;
        auto& Files=FPlatformFileManager::Get().GetPlatformFile();
        if(!Files.CreateDirectoryTree(*Directory)) return Movie::Result::FileError;
        const FString Temp=Path+TEXT(".tmp");
        TUniquePtr<IFileHandle> Out(Files.OpenWrite(*Temp));
        if(!Out) return Movie::Result::FileError;
        auto Result=Movie::Record(*Out,FilmFrames,[this](const Lab::FilmRun& State) {
            Written=State.frame;
            return !StopRecording.load();
        });
        Out.Reset();
        if(Result==Movie::Result::Saved && Files.MoveFile(*Path,*Temp)) return Result;
        Files.DeleteFile(*Temp);
        return Result==Movie::Result::Saved ? Movie::Result::FileError : Result;
    });
}

void FTankView::OpenFilm(bool Latest)
{
    Playing=Preview=false;
    Clock=0;
    if(Latest) {
        const FString Directory=FilmDirectory();
        TArray<FString> Names;
        IFileManager::Get().FindFiles(Names,*(Directory/TEXT("*.fjfilm")),true,false);
        if(Names.IsEmpty()) {
            Notify(TEXT("Chybí záznam. Nádrž zůstala v pauze. Klávesou Z vytvoř film."));
            return;
        }
        Names.Sort();
        FilmPath=Directory/Names.Last();
    }
    auto& Files=FPlatformFileManager::Get().GetPlatformFile();
    TUniquePtr<IFileHandle> Input(Files.OpenRead(*FilmPath));
    if(!Input || !Film.Open(*Input)) {
        Notify(TEXT("Film nelze otevřít. Nádrž se nezměnila. Zkontroluj poslední soubor ve složce Tank69Films."));
        return;
    }
    FilmFile=MoveTemp(Input);
    Update();
}

bool FTankView::SeekFilm(int Frame,bool Continuous)
{
    if(!Film.Seek(*FilmFile,Frame,Continuous)) {
        Playing=false;
        Notify(TEXT("Snímek nelze načíst. Poslední obraz zůstal zachovaný. Klávesou J se vrať do nádrže."));
        return false;
    }
    Update();
    return true;
}

void FTankView::TickFilm(float Dt)
{
    const auto Key=[this](FKey K){ return PC->WasInputKeyJustPressed(K); };
    if(Recording.IsValid()) {
        if(Key(EKeys::Z)) StopRecording=true;
        if(!Recording.IsReady()) return;
        const auto Result=Recording.Get();
        Recording=TFuture<Lab::TankFilm::Result>();
        if(Result==Lab::TankFilm::Result::Saved) {
            OpenFilm(false);
            if(FilmFile) Notify(TEXT("Film uložen. Mezerníkem spusť přehrávání."));
        } else if(Result==Lab::TankFilm::Result::SolverError) {
            Notify(TEXT("Výpočet filmu selhal. Nádrž se nezměnila. Zkus kratší záznam."));
        } else {
            Notify(TEXT("Zápis filmu selhal. Nádrž se nezměnila. Zkontroluj místo na disku."));
        }
        return;
    }
    if(!FilmFile) {
        Complete();
        Playing=Preview=false;
        Clock=Notice=0;
        if(Key(EKeys::J)) OpenFilm(true);
        else RecordFilm();
        return;
    }
    if(Key(EKeys::J)) {
        FilmFile.Reset();
        Playing=false;
        Clock=Notice=0;
        Update();
        return;
    }
    if(Key(EKeys::Home) || Key(EKeys::End) || Key(EKeys::M) || Key(EKeys::N) || Key(EKeys::G)) {
        Notice=0;
        const int Jump=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift) ? 100 : 1;
        const int Target=Key(EKeys::Home) || Key(EKeys::G) ? 0 : Key(EKeys::End) ? Film.Last() :
            FMath::Clamp(DisplayFrame+(Key(EKeys::M) ? -Jump : Jump),0,Film.Last());
        Playing=SeekFilm(Target) && Key(EKeys::G);
        Clock=DisplayFrame*Lab::TankRun::Dt;
        return;
    }
    if(Key(EKeys::SpaceBar)) {
        Notice=0;
        Playing=!Playing;
        if(Playing && DisplayFrame==Film.Last()) {
            Clock=0;
            SeekFilm(0);
        }
        return;
    }
    if(Playing) AdvanceFilm(Dt);
}

void FTankView::AdvanceFilm(float Dt)
{
    Clock+=Dt;
    const int Target=FMath::Min(Film.Last(),FMath::FloorToInt(Clock/Lab::TankRun::Dt+1.e-6));
    if(Target>DisplayFrame) SeekFilm(Target,true);
    if(DisplayFrame==Film.Last()) Playing=false;
}
