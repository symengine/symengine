#include <symengine/symengine_config.h>

#ifdef HAVE_SYMENGINE_PIRANHA

#include <iostream>
#include <chrono>

#include <symengine/expression.h>
#include <symengine/functions.h>
#include <symengine/series_piranha.h>

using SymEngine::cos;
using SymEngine::Expression;
using SymEngine::sin;
using SymEngine::symbol;
using SymEngine::UPSeriesPiranha;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();

    Expression x = symbol("x");
    int N = 100;
    Expression ex = sin(cos(x + 1));

    auto t1 = std::chrono::high_resolution_clock::now();
    auto ex1 = UPSeriesPiranha::series(ex, "x", N);
    auto t2 = std::chrono::high_resolution_clock::now();
    // std::cout << *res[N-1] << std::endl;
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;

    return 0;
}
#else

int main(int, char *[]) {}

#endif
