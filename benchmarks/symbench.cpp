#include <iostream>
#include <chrono>
#include <iomanip>

#include <symengine/expression.h>
#include <symengine/functions.h>

using SymEngine::Basic;
using SymEngine::Expression;
using SymEngine::integer;
using SymEngine::Number;
using SymEngine::RCP;
using SymEngine::rcp_static_cast;
using SymEngine::RCPBasicKeyLess;
using SymEngine::symbol;

const Expression I = SymEngine::I;

double R1();
double R2();
double R3();
double R5();
double R7();
double R8();
double S1();
double S2();
double S3();
double S3a();

int main(int argc, char *argv[])
{
    SymEngine::print_stack_on_segfault();
    std::cout << "Time for R1 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << R1() << std::endl;
    std::cout << "Time for R2 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << R2() << std::endl;
    std::cout << "Time for R3 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << R3() << std::endl;
    std::cout << "Time for R5 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << R5() << std::endl;
    std::cout << "Time for R7 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << R7() << std::endl;
    std::cout << "Time for R8 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << R8() << std::endl;
    std::cout << "Time for S1 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << S1() << std::endl;
    std::cout << "Time for S2 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << S2() << std::endl;
    std::cout << "Time for S3 : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << S3() << std::endl;
    std::cout << "Time for S3a : \t " << std::setw(15) << std::setprecision(9)
              << std::fixed << S3a() << std::endl;

    return 0;
}

Expression f(const Expression &z)
{
    return sqrt(Expression(1) / 3) * pow(z, 2) + I / 3;
}

double R1()
{
    Expression h = I / 2;
    auto t1 = std::chrono::high_resolution_clock::now();
    std::pair<Expression, Expression> g
        = f(f(f(f(f(f(f(f(f(f(h)))))))))).as_real_imag();
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

Expression hermite(int n, const Expression &y)
{
    if (n == 1)
        return 2 * y;
    if (n == 0)
        return 1;
    return expand(2 * y * hermite(n - 1, y)
                  - 2 * ((n - 1) * hermite(n - 2, y)));
}

double R2()
{
    Expression g;
    Expression y = symbol("y");
    auto t1 = std::chrono::high_resolution_clock::now();
    g = hermite(15, y);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double R3()
{
    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    Expression f = x + (y + z);
    std::vector<bool> vec;
    vec.reserve(10);
    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 10; i++) {
        vec.push_back(f == f);
    }
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double R5()
{
    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    std::vector<Expression> v;

    v.push_back(x);
    v.push_back(y);
    v.push_back(z);
    for (int i = 0; i < 8; i++) {
        v.push_back(v[i] + (v[i + 1] + v[i + 2]));
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    std::set<RCP<const Basic>, RCPBasicKeyLess> s(v.begin(), v.end());
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double R7()
{
    Expression x = symbol("x");
    Expression f
        = pow(x, 24)
          + (34 * pow(x, 12)
             + (45 * pow(x, 3)
                + (9 * pow(x, 18) + (34 * pow(x, 10) + 32 * pow(x, 21)))));
    std::vector<Expression> v;
    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 10000; ++i) {
        v.push_back(f.subs({{x, Expression(0.5)}}));
    }
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

Expression right(const Expression &f, const RCP<const Number> &a,
                 const RCP<const Number> &b, const Expression &x, int n)
{
    RCP<const Number> Deltax = b->sub(*a)->div(*integer(n));
    RCP<const Number> c = a;
    RCP<const Number> est = integer(0);
    for (int i = 0; i < n; i++) {
        c = c->add(*Deltax);
        est = est->add(
            *rcp_static_cast<const Number>(f.subs({{x, c}}).get_basic()));
    }
    return est->mul(*Deltax);
}

double R8()
{
    Expression x = symbol("x");
    auto t1 = std::chrono::high_resolution_clock::now();
    x = right(pow(x, 2), integer(0), integer(5), x, 10000);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double S1()
{
    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    Expression e;
    Expression f;

    e = pow(x + (y + (z + 1)), 7);
    f = e * (e + 1);

    auto t1 = std::chrono::high_resolution_clock::now();
    f = expand(f);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double S2()
{
    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    Expression e;
    Expression f;

    e = pow(pow(x, sin(x)) + (pow(y, cos(y)) + pow(z, x + y)), 100);

    auto t1 = std::chrono::high_resolution_clock::now();
    f = expand(e);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double S3()
{
    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    Expression e;
    Expression f;

    e = pow(pow(x, y) + (pow(y, z) + pow(z, x)), 50);
    e = expand(e);

    auto t1 = std::chrono::high_resolution_clock::now();
    f = e.diff(x);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

double S3a()
{
    Expression x = symbol("x");
    Expression y = symbol("y");
    Expression z = symbol("z");
    Expression e;
    Expression f;

    e = pow(pow(x, y) + (pow(y, z) + pow(z, x)), 500);
    e = expand(e);

    auto t1 = std::chrono::high_resolution_clock::now();
    f = e.diff(x);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}
