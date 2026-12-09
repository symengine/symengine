#include <iostream>
#include <chrono>

#include <symengine/expression.h>

using SymEngine::Expression;
using SymEngine::symbol;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();
    int N;
    if (argc == 2) {
        N = std::atoi(argv[1]);
    } else {
        N = 20;
    }

    Expression x = symbol("x"), y = symbol("y"), e, f;
    e = pow(1 + (sqrt(Expression(3)) * x + sqrt(Expression(5)) * y), N);
    f = e * (e + sqrt(Expression(7)));
    auto t1 = std::chrono::high_resolution_clock::now();
    f = expand(f);
    auto t2 = std::chrono::high_resolution_clock::now();

    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;
    // std::cout << f << std::endl;

    return 0;
}
