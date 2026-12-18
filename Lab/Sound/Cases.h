#include "../../Source/FluidJendaLab/Public/SoundExperiments.h"
#include <cstdlib>
#include <iostream>
namespace SoundLab {
inline void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
}
