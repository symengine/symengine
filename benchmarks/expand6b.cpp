#include <iostream>
#include <chrono>

#include <symengine/expression.h>
#include <symengine/functions.h>

using SymEngine::Expression;
using SymEngine::symbol;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();
    int N;
    if (argc == 2) {
        N = std::atoi(argv[1]);
    } else {
        N = 100;
    }

    Expression e, f, s, a0, a1;
    a0 = symbol("a0");
    a1 = symbol("a1");
    e = a0 + a1;
    f = 0;
    for (long long i = 2; i < N; i++) {
        std::ostringstream o;
        o << "a" << i;
        s = symbol(o.str());
        e = e + sin(s);
        f = f + sin(s);
    }
    f = -f;
    auto t1 = std::chrono::high_resolution_clock::now();
    e = expand(pow(e, 2));
    e = e.subs({{a0, f}});
    e = expand(e);
    auto t2 = std::chrono::high_resolution_clock::now();

    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;
    std::cout << e << std::endl;

    return 0;
}
