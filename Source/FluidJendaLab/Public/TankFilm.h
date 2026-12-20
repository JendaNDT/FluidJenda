#pragma once
#include "TankCheckpoint.h"
#include <cmath>

namespace Lab {
// Film je posloupnost stavů nádrže v69 od nuly, zakončená patičkou.
// Číslo kroku chráněné kontrolním součtem určuje čas, stavidlo i událost.
// Soubor poskytuje stejné operace jako IFileHandle v Unrealu.
class TankFilm {
    using Word=std::uint64_t;
    static constexpr Word LegacyMagic=0x014D4C4946393646ULL;
    static constexpr Word Magic=0x024D4C4946393646ULL;
    static constexpr std::int64_t Bytes=FilmCheckpoint::Count*8;
    struct Footer { Word magic,last; };
    TankRun legacy;
    FilmRun decoded;
    bool fine=false;
    int last=-1,position=-1;
    FluidJenda::VolumeSnapshot current;

    template<class File>
    static bool ReadAt(File& file,std::int64_t offset,void* data,std::int64_t size) {
        return file.Seek(offset) && file.Read(static_cast<std::uint8_t*>(data),size)
            && file.Tell()==offset+size;
    }

    template<class Archive,class File,class Run>
    bool Decode(File& file,Run& run,int frame,bool opened) {
        constexpr std::int64_t stride=Archive::Count*8;
        std::vector<Word> words(Archive::Count);
        if(!ReadAt(file,stride*frame,words.data(),stride) || words[1]!=Word(frame)
           || !Archive::Load(run,words)) return false;
        auto state=run.world.AcquireSnapshot();
        if(opened) {
            auto marked=std::make_shared<FluidJenda::VolumeState>(*state);
            marked->events.push_back({TankRun::Dt,1,69});
            state=marked;
        }
        current=state;
        position=frame;
        return true;
    }
public:
    static constexpr int MaxFrame=6000;
    enum class Result { Saved, SolverError, FileError };

    // Jen zapisovač spouští řešič. Požadavek na ukončení platí až po
    // zapsání celého kroku. Čtenář neotevře nedokončený soubor.
    template<class File,class Progress>
    static Result Record(File& file,int end,Progress keepGoing) {
        if(end<1 || end>MaxFrame || file.Tell()!=0) return Result::FileError;
        FilmRun run;
        if(!run.Start()) return Result::SolverError;
        const double volume=run.world.AcquireSnapshot()->Find(69)->VolumeM3();
        for(;;) {
            const auto state=run.world.AcquireSnapshot();
            const auto& events=state->events;
            if(state->time!=run.frame*TankRun::Dt ||
               !(std::abs(state->Find(69)->VolumeM3()-volume)<=1.e-9) ||
               events.size()!=(run.frame==1 ? 1u : 0u) ||
               (!events.empty() && (events[0].id!=1 || events[0].region!=69 ||
                                    events[0].time!=TankRun::Dt))) return Result::SolverError;
            const auto words=FilmCheckpoint::Save(run);
            if(!file.Write(reinterpret_cast<const std::uint8_t*>(words.data()),Bytes))
                return Result::FileError;
            if(run.frame && (!keepGoing(run) || run.frame==end)) break;
            if(!run.Step()) return Result::SolverError;
        }
        const Footer footer{Magic,Word(run.frame)};
        if(!file.Write(reinterpret_cast<const std::uint8_t*>(&footer),sizeof footer)
           || !file.Flush() || file.Tell()!=Bytes*(run.frame+1)+std::int64_t(sizeof(Footer))) return Result::FileError;
        return Result::Saved;
    }

    template<class File>
    bool Open(File& file) {
        Footer footer{};
        const std::int64_t size=file.Size(),tail=sizeof footer;
        if(size<tail || !ReadAt(file,size-tail,&footer,tail)
           || (footer.magic!=Magic && footer.magic!=LegacyMagic)
           || !footer.last || footer.last>MaxFrame) return false;
        const bool nextFine=footer.magic==Magic;
        const std::int64_t stride=nextFine ? Bytes : TankCheckpoint::Count*8;
        if(size!=stride*(std::int64_t(footer.last)+1)+tail) return false;
        if(nextFine ? !Decode<FilmCheckpoint>(file,decoded,0,false)
                    : !Decode<TankCheckpoint>(file,legacy,0,false)) return false;
        fine=nextFine;
        last=int(footer.last);
        return true;
    }

    // Ruční posun zobrazí událost daného kroku. Při souvislém běhu
    // předáme událost právě jednou i při přeskočení času 0,01 s kamerou.
    template<class File>
    bool Seek(File& file,int frame,bool continuous=false) {
        if(frame<0 || frame>last || (continuous && frame<position)) return false;
        if(continuous && position==frame) return true;
        const bool opened=continuous ? position==0 && frame>=1 : frame==1;
        return fine ? Decode<FilmCheckpoint>(file,decoded,frame,opened)
                    : Decode<TankCheckpoint>(file,legacy,frame,opened);
    }
    int Last() const { return last; }
    int Position() const { return position; }
    FluidJenda::VolumeSnapshot Snapshot() const { return current; }
};
}
