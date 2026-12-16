#include "../../Lab/Hold/Layer.h"
#include <iomanip>
#include <iostream>
#include <sstream>

// Two contacts, opposing radial motion, and a sample on the centre line.
// The latter has a finite horizontal speed but no radial direction.
int main() {
    for (double radius:{.0038,.0048}) {
        constexpr double h=.0175;
        Dwell::Layer layer;
        layer.add({{.175,.135,.0048},{.003,0,.004}},h,radius);
        layer.add({{.165,.125,h-radius},{0,.001,-.002}},h,radius);
        layer.add({{.165,.135,h/2},{.002,0,0}},h,radius);
        std::ostringstream text;
        text<<std::setprecision(15);
        layer.write(text);
        std::istringstream input(text.str());
        char comma;
        const double expected[]={std::sqrt(34./3),std::sqrt(20./3),2./3,1,2,1,1};
        for (double target:expected) {
            double value;
            if (!(input>>comma>>value) || comma!=',' || !(std::abs(value-target)<1.e-10)) {
                std::cerr<<"Invalid layer measurement "<<text.str()<<'\n';
                return 1;
            }
        }
        if (input>>comma) return 2;
    }
}
