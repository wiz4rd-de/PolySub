#pragma once

#include "Format.h"

#include <string>

/** The text of docs/PARAMETERS.md, generated from the parameter table (SPEC.md §9.4). */
inline std::string parameterDocs()
{
    using namespace polysub;
    struct Defaults : PositionSource
    {
        double position(int i) const override { return paramInfo(i).defaultPosition; }
    } defaults;

    const auto law = [](const ParamInfo& p) -> std::string
    {
        const auto range = [&p] { return "(" + number3(p.a) + ", " + number3(p.b) + ")"; };
        switch (p.law)
        {
            case Law::Lin: return "LIN" + range();
            case Law::Exp: return "EXP" + range();
            case Law::Pow: return "POW(" + number3(p.p) + "; " + number3(p.a) + ", " + number3(p.b) + ")";
            case Law::Bip: return "BIP(" + number3(p.p) + "; " + number3(p.b) + ")";
            case Law::Gain: return "GAIN";
            case Law::Int:
                return "INT(" + std::to_string(static_cast<int>(p.a)) + ", " + std::to_string(static_cast<int>(p.b)) + ")";
            case Law::Switch: return "SW";
            case Law::Depth: return "depth, full scale " + number3(p.b) + ", curve " + paramInfo(p.curveParam).id;
            case Law::Position: return "position, law from " + paramInfo(p.styleParam).id;
            case Law::Choice:
            {
                std::string s = "CHOICE(";
                for (const auto& l : *p.labels)
                    s += (s.back() == '(' ? "" : ", ") + l;
                return s + ")";
            }
        }
        return {};
    };

    std::string s = "# Parameters\n\n"
                    "Generated from the parameter table in `plugins/PolySub/core/Params.cpp` by the tool `polysub_params`.\n"
                    "Do not edit. The laws are explained in SPEC.md §4.1. Continuous parameters are positions from 0 to 1\n"
                    "for the host; the default is shown as the interface shows it.\n\n"
                    "| No. | ID | Name | Law | Default | Default position | Discrete | Panel |\n"
                    "| --- | --- | --- | --- | --- | --- | --- | --- |\n";
    for (int i = 0; i < numParams; ++i)
    {
        const auto& p = paramInfo(i);
        char x[32];
        std::snprintf(x, sizeof(x), "%.6f", p.defaultPosition);
        s += "| " + std::to_string(i) + " | `" + p.id + "` | " + p.name + " | " + law(p) + " | "
             + valueText(i, p.defaultPosition, defaults) + " | " + x + " | " + (p.isDiscrete() ? "yes" : "no") + " | "
             + p.panel + " |\n";
    }
    return s;
}
