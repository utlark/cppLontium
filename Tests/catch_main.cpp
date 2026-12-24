// Catch2 main for the unit tests (a separate translation unit,
// because the header is include-once elsewhere).
//
// Catch2 v2 header-only pattern: this single translation unit compiles the
// framework implementation; the test translation units include <catch.hpp>
// for the declarations only.
#define CATCH_CONFIG_RUNNER

#include <catch.hpp>

int main (int argc, char *argv[])
{
    return Catch::Session().run(argc, argv);
}
