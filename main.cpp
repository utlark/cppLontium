#include <exception>
#include <iostream>

#include "App.h"

int main (const int argc, char **argv)
{
    try
    {
        return App(argc, argv).Run();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
