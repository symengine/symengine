#include <iostream>
#include <chrono>

#include <symengine/expression.h>

using SymEngine::Add;
using SymEngine::Expression;
using SymEngine::is_a;
using SymEngine::rcp_static_cast;
using SymEngine::symbol;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();

    Expression x = symbol("x");
    Expression a, c;
    int N;

    N = 3000;
    a = x;
    c = 1;
    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < N; i++) {
        a = a + c * pow(x, i);
        c = c * -1;
    }
    auto t2 = std::chrono::high_resolution_clock::now();
    // std::cout << a << std::endl;
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;
    assert(is_a<Add>(a));
    std::cout << "number of terms: "
              << rcp_static_cast<const Add>(a.get_basic())->get_dict().size()
              << std::endl;

    return 0;
}
