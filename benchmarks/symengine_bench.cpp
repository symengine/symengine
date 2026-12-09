/*
    This benchmark is used for benchmarking the speed of symbolics and not
    for benchmarking series expansion.
*/

#include <symengine/symengine_config.h>
#include <symengine/series_generic.h>

#include <iostream>
#include <chrono>

#include <symengine/expression.h>
#include <symengine/functions.h>
#include <symengine/series.h>

using SymEngine::Expression;
using SymEngine::symbol;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();

    Expression x = symbol("x");
    int N;
    if (argc == 2) {
        N = std::atoi(argv[1]);
    } else {
        N = 15;
    }
    Expression ex = sin(cos(1 + x));

    auto t1 = std::chrono::high_resolution_clock::now();
    auto res = SymEngine::UnivariateSeries::series(ex, "x", N);
    auto t2 = std::chrono::high_resolution_clock::now();
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;

    return 0;
}
