#include <symengine/symengine_config.h>

#include <symengine/series_piranha.h>

#include <iostream>
#include <chrono>

#include <symengine/expression.h>

using SymEngine::cos;
using SymEngine::Expression;
using SymEngine::sin;
using SymEngine::symbol;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();

    Expression x = symbol("x");
    int N = 200;
    Expression arg = x + pow(x, 2);
    Expression ex = sin(arg) * cos(arg);

    auto t1 = std::chrono::high_resolution_clock::now();
    auto res = SymEngine::URatPSeriesPiranha::series(ex, "x", N);
    auto t2 = std::chrono::high_resolution_clock::now();
    // std::cout << *res[N-1] << std::endl;
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;

    return 0;
}
