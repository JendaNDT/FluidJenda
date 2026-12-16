#include "../../Lab/Range/Spacing.h"
#include <iostream>

int main() {
    using namespace FluidJenda;
    // One close pair crosses three cell boundaries. Another crosses the
    // footprint edge, so only its in-gap endpoint contributes to the view.
    std::vector<LiquidParticle> p={
        {{.0998,.1098,.0098},{}},{{.1002,.1102,.0102},{}},
        {{.088,.14,.006},{}},{{.091,.14,.006},{}},
        {{.152,.18,.011},{}},{{.159,.18,.011},{}},
        {{.145,.21,.03},{}},{{.1535,.21,.03},{}},{{.32,.26,.35},{}}};
    RangeLab::Spacing s;
    for (int pass=0;pass<2;++pass) {
        if (!s.measure(p,.0175)) return 1;
        double all=1,under=1;
        for (std::size_t i=0;i<p.size();++i) {
            double nearest=.0001;
            for (std::size_t j=0;j<p.size();++j) if (i!=j) {
                const auto a=p[i].position,b=p[j].position;
                const double r2=(a-b).SquaredLength();
                nearest=std::min(nearest,r2);
                all=std::min(all,r2);
                if (a.x>.09 && b.x>.09 && a.z<.0175 && b.z<.0175)
                    under=std::min(under,r2);
            }
            if (s.nearest2[i]!=nearest) return 2;
        }
        if (s.minimum!=1000*std::sqrt(all) || s.under!=1000*std::sqrt(under)) return 3;
        if (s.pairs1!=1 || s.pairs6!=2 || s.pairs8!=3 || s.under8!=2) return 4;
        std::reverse(p.begin(),p.end());
    }
    // A remote pair must not make a capped value look like a measured minimum.
    if (s.measure({{{.12,.13,.01},{}},{{.14,.13,.01},{}}},.0175)) return 5;
    return 0;
}
