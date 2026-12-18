// Compile this same probe against v57 and v62 (instructions in README).
#include "Valley.h"
#include <fstream>
#include <iterator>
#include <string>
int main(int argc,char** argv)
{
    if (argc!=3) return 1;
    if (std::string(argv[1])=="write") {
        Lab::Valley scene;scene.Ramp(.5);
        for (int i=0;i<5;++i) if (!scene.Tick()) return 1;
        const auto bytes=scene.Encode();
        std::ofstream out(argv[2],std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        return !bytes.empty() && out.flush()?0:1;
    }
    std::ifstream in(argv[2],std::ios::binary);
    std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(in),{});
    const auto scene=Lab::Valley::Decode(bytes);
    if (std::string(argv[1])=="reject") return !bytes.empty() && !scene?0:1;
    return scene && scene->field.Material()==FluidJenda::FluidMaterial::Water() &&
           scene->Encode()==bytes && scene->Tick()?0:1;
}
