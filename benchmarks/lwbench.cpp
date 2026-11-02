#include <iostream>
#include <chrono>
#include <cstdlib>
#include <iomanip>

#include <symengine/ntheory.h>
#include <symengine/expression.h>

using SymEngine::Expression;
using SymEngine::factorial;
using SymEngine::gcd;
using SymEngine::Integer;
using SymEngine::integer;
using SymEngine::Number;
using SymEngine::one;
using SymEngine::pow;
using SymEngine::RCP;
using SymEngine::rcp_static_cast;
using SymEngine::symbol;

double A()
{
    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 1; i <= 100; i++) {
        Expression(factorial(1000 + i)) / factorial(900 + i);
    }
    auto t2 = std::chrono::high_resolution_clock::now();

    return std::chrono::duration<double>(t2 - t1).count();
}

double B()
{
    RCP<const Number> s = integer(0);

    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 1; i <= 1000; i++) {
        s = s->add(*one->div(*integer(i)));
    }
    auto t2 = std::chrono::high_resolution_clock::now();

    return std::chrono::duration<double>(t2 - t1).count();
}

double C()
{
    RCP<const Integer> x = integer(13 * 17 * 31);
    RCP<const Integer> y = integer(13 * 19 * 29);

    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 1; i <= 200; i++) {
        gcd(*rcp_static_cast<const Integer>(pow(x, integer(300 + i % 181))),
            *rcp_static_cast<const Integer>(pow(y, integer(200 + i % 183))));
    }
    auto t2 = std::chrono::high_resolution_clock::now();

    return std::chrono::duration<double>(t2 - t1).count();
}

double D()
{
    Expression s = 0;
    Expression y = symbol("y");
    Expression t = symbol("t");

    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 1; i <= 10; i++) {
        s = s + i * (y * pow(t, i)) / pow(y + i * t, i);
    }
    auto t2 = std::chrono::high_resolution_clock::now();

    return std::chrono::duration<double>(t2 - t1).count();
}

double E()
{
    Expression s = 0;
    Expression y = symbol("y");
    Expression t = symbol("t");

    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 1; i <= 10; i++) {
        s = s + i * (y * pow(t, i)) / pow(y + abs(5 - i) * t, i);
    }
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();

    std::cout << "Time for A : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << A() << std::endl;
    std::cout << "Time for B : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << B() << std::endl;
    std::cout << "Time for C : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << C() << std::endl;
    std::cout << "Time for D : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << D() << std::endl;
    std::cout << "Time for E : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << E() << std::endl;

    return 0;
}
