#include <iostream>
#include <chrono>
#include <symengine/parser.h>
#include <symengine/parser/parser.h>
#include <symengine/expression.h>

using SymEngine::Expression;
using SymEngine::parse;
using SymEngine::print_stack_on_segfault;

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();

    Expression a;
    int N;

    std::cout << "First call (initialization)" << std::endl;

    auto t1 = std::chrono::high_resolution_clock::now();
    a = parse("0");
    auto t2 = std::chrono::high_resolution_clock::now();
    std::cout << "parse('0') = " << a << ": "
              << std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1)
                     .count()
              << "us" << std::endl;

    std::cout << "Subsequent calls" << std::endl;

    for (int i = 0; i < 10; i++) {
        t1 = std::chrono::high_resolution_clock::now();
        a = parse("0");
        t2 = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration_cast<std::chrono::microseconds>(t2
                                                                           - t1)
                         .count()
                  << "us ";
    }
    std::cout << std::endl;

    /* ------------------------------------------------- */

    std::cout << std::endl << "Single long benchmark" << std::endl;

    N = 5000;
    std::string text;
    std::string t0 = "(x + y - sin(x)/(z**2-4) - x**(y**z))";
    text = t0;
    for (int i = 0; i < N; i++) {
        text = text + " * " + t0;
    }

    t1 = std::chrono::high_resolution_clock::now();
    a = parse(text);
    t2 = std::chrono::high_resolution_clock::now();
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;
    std::cout << a << std::endl;

    /* ------------------------------------------------- */

    std::cout << std::endl << "Repeated short benchmark" << std::endl;

    N = 3000;
    t1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < N; i++) {
        a = parse(t0);
    }
    t2 = std::chrono::high_resolution_clock::now();
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1)
                     .count()
              << "ms" << std::endl;

    return 0;
}
