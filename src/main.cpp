#include <exception>
#include <stdio.h>

#include "core/application.hpp"

int main()
{
    try
    {
        app::Application application;
        return application.Run();
    }
    catch (const std::exception& e)
    {
        fprintf(stderr, "FATAL: %s\n", e.what()); fflush(stderr);
        return 1;
    }
    catch (...)
    {
        fprintf(stderr, "FATAL: unknown exception\n"); fflush(stderr);
        return 1;
    }
}
