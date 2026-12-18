#include "Valley.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <new>
#include <thread>

// Standalone, single-threaded lifetime probe. Count live C++ allocations
// at identical boundaries, after the complete scene and save have died.
namespace {
std::size_t live=0;
bool cycle() {
    Lab::Valley scene;
    scene.Ramp(.5);
    if (!scene.Tick()) return false;
    const auto bytes=scene.Encode();
    auto copy=Lab::Valley::Decode(bytes);
    return copy && copy->Encode()==bytes && copy->Tick();
}
}
void* operator new(std::size_t n) {
    if (auto* p=std::malloc(n?n:1)) {++live;return p;}
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {if (p) {--live;std::free(p);}}
void operator delete(void* p,std::size_t) noexcept {::operator delete(p);}
int main(int argc,char** argv) {
    using namespace std::chrono;
    const int seconds=argc==1?1800:std::atoi(argv[1]);
    if (seconds<1 || seconds>86400 || !cycle()) return 1;
    std::cout<<"cycles,elapsed_s,live_delta"<<std::endl;
    const auto initial=live;
    const auto start=steady_clock::now();
    for (int i=1;i<=seconds;++i) {
        if (!cycle() || live!=initial) return 2;
        std::this_thread::sleep_until(start+std::chrono::seconds(i));
        if (i%60==0 || i==seconds)
            std::cout<<i<<','<<duration<double>(steady_clock::now()-start).count()<<','<<live-initial<<std::endl;
    }
}
