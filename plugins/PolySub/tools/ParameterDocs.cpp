// Prints docs/PARAMETERS.md:  polysub_params > docs/PARAMETERS.md

#include "ParameterDocs.h"

#include <cstdio>

int main()
{
    const auto text = parameterDocs();
    return std::fwrite(text.data(), 1, text.size(), stdout) == text.size() ? 0 : 1;
}
