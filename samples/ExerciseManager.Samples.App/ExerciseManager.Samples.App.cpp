#include "exercise_manager/samples/SampleRegistry.h"
#include "exercise_manager/samples/Samples.h"
#include "exercise_manager/samples/SamplesProgram.h"

#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[])
{
    using namespace exercise_manager::samples;

    try
    {
        SampleRegistry registry;
        registerAllSamples(registry);

        std::vector<std::string> arguments;
        for (int i = 1; i < argc; ++i)
        {
            arguments.emplace_back(argv[i]);
        }

        return runSamplesProgram(arguments, registry, std::cout, std::cerr);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Unexpected error: " << error.what() << '\n';
        return kExitSampleFailed;
    }
}
