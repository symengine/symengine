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
    int N;
    if (argc == 2) {
        N = std::atoi(argv[1]);
    } else {
        N = 15;
    }
    SymEngine::print_stack_on_segfault();

    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    Expression w = symbol("w");

    Expression e, f, r;

    e = pow(x + y + z + w, N);
    f = e * (e + w);

    // std::cout << "Expanding: " << f << std::endl;

    auto t1 = std::chrono::high_resolution_clock::now();
    r = expand(f);
    auto t2 = std::chrono::high_resolution_clock::now();
    // std::cout << r << std::endl;
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;
    assert(is_a<Add>(r));
    std::cout << "number of terms: "
              << rcp_static_cast<const Add>(r.get_basic())->get_dict().size()
              << std::endl;

    return 0;
}
