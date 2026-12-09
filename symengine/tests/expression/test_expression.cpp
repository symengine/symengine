#include "catch.hpp"
#include <chrono>

#include <symengine/expression.h>

using SymEngine::Basic;
using SymEngine::complex_double;
using SymEngine::cos;
using SymEngine::eq;
using SymEngine::Expression;
using SymEngine::integer;
using SymEngine::pi;
using SymEngine::RCP;
using SymEngine::real_double;
using SymEngine::sin;
using SymEngine::symbol;

TEST_CASE("Constructors of Expression", "[Expression]")
{
    Expression e0("x");
    REQUIRE(eq(*e0.get_basic(), *symbol("x")));

    e0 = e0 + sin(e0);
    e0 = cos(e0);
    e0 = e0 + integer(1);
    REQUIRE(eq(*e0.get_basic(),
               *add(cos(add(symbol("x"), sin(symbol("x")))), integer(1))));

    Expression e1 = 20;
    REQUIRE(eq(*e1.get_basic(), *integer(20)));

    Expression e2 = 10.0;
    REQUIRE(eq(*e2.get_basic(), *real_double(10.0)));

    Expression e3 = std::complex<double>(1.0, 2.0);
    REQUIRE(
        eq(*e3.get_basic(), *complex_double(std::complex<double>(1.0, 2.0))));

    Expression e4 = symbol("x");
    REQUIRE(eq(*e4.get_basic(), *symbol("x")));

    e4 = integer(5);
    REQUIRE(eq(*e4.get_basic(), *integer(5)));

    std::vector<Expression> v = {symbol("x"), integer(2)};
    REQUIRE(eq(*v[0].get_basic(), *symbol("x")));
    REQUIRE(eq(*v[1].get_basic(), *integer(2)));
}

TEST_CASE("Mixing Expression and RCP of Basic subclasses", "[Expression]")
{
    Expression x = symbol("x");
    auto y = symbol("y");
    auto i2 = integer(2);

    REQUIRE(x + y == y + x);
    REQUIRE(i2 / x == 2 / x);
    REQUIRE(x == symbol("x"));
    REQUIRE(x != y);

    Expression e = x;
    e += y;
    e *= i2;
    REQUIRE(e == 2 * (x + y));

    // pow of an Expression and an RCP
    REQUIRE(pow(x, sin(x)) == pow(x, Expression(sin(x.get_basic()))));
    REQUIRE(pow(y, x) == pow(Expression(y), x));
    // pow with an int still returns an Expression
    Expression p = pow(y, 2);
    REQUIRE(p == Expression(y) * y);
    // pow of two RCPs uses the RCP<const Basic> overload
    RCP<const Basic> q = pow(y, i2);
    REQUIRE(eq(*q, *p.get_basic()));

    REQUIRE(expand(x * (x + y)) == x * x + x * y);
    // expand of an RCP uses the RCP<const Basic> overload
    RCP<const Basic> r = expand(mul(y, add(y, i2)));
    REQUIRE(eq(*r, *add(mul(y, y), mul(i2, y))));

    // unified_eq and unified_compare accept a mix of Expression and RCP
    REQUIRE(unified_eq(x, symbol("x")));
    REQUIRE(unified_eq(symbol("x"), x));
    REQUIRE(not unified_eq(x, y));
    REQUIRE(unified_compare(x, symbol("x")) == 0);
    REQUIRE(unified_compare(x, y) == -unified_compare(Expression(y), x));
}

TEST_CASE("Printing of Expression", "[Expression]")
{
    Expression e0("x");
    std::stringstream s;
    s << e0;
    REQUIRE(s.str() == "x");
}

TEST_CASE("Arithmetic of Expression", "[Expression]")
{
    Expression x("x"), y("y");
    auto z = x + y;
    std::cout << z << std::endl;
    z += y;
    std::cout << z << std::endl;
    REQUIRE(z == x + y + y);
    REQUIRE(z == x + 2 * y);
    std::cout << pow(z, z) << std::endl;
    std::cout << pow(z, 45) << std::endl;
    auto t1 = std::chrono::high_resolution_clock::now();
    auto res = expand(pow(z, 45) * pow(z, 45));
    auto t2 = std::chrono::high_resolution_clock::now();
    std::cout
        << std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count()
        << "ns" << std::endl;
    std::cout << res << std::endl;
}

TEST_CASE("Real and imaginary parts of Expression", "[Expression]")
{
    const Expression I = SymEngine::I;
    const Expression e = (3 + 4 * I) / 2;
    std::pair<Expression, Expression> re_im = e.as_real_imag();
    REQUIRE(re_im.first == Expression(3) / 2);
    REQUIRE(re_im.second == 2);

    re_im = pow(1 + I, 2).as_real_imag();
    REQUIRE(re_im.first == 0);
    REQUIRE(re_im.second == 2);
}

TEST_CASE("Elementary functions of Expression", "[Expression]")
{
    Expression x = symbol("x");
    auto y = symbol("y");
    const RCP<const Basic> &b = x.get_basic();

    // Called with an Expression, these return an Expression
    static_assert(std::is_same<decltype(sin(x)), Expression>::value, "");
    static_assert(std::is_same<decltype(sqrt(x)), Expression>::value, "");
    // Called with an RCP, the RCP<const Basic> overloads are used
    static_assert(std::is_same<decltype(sin(y)), RCP<const Basic>>::value, "");
    static_assert(
        std::is_same<decltype(SymEngine::sqrt(y)), RCP<const Basic>>::value,
        "");
    // and the RCP<const Basic> overload is picked when converting to a
    // function pointer. (Converting `SymEngine::sin` directly to a
    // std::function is not supported, since with MSVC the friend
    // overloads are visible to ordinary lookup.)
    RCP<const Basic> (*fp)(const RCP<const Basic> &) = SymEngine::sin;
    std::function<RCP<const Basic>(const RCP<const Basic> &)> f = fp;
    REQUIRE(eq(*f(y), *sin(y)));

    REQUIRE(sqrt(x) == SymEngine::sqrt(b));
    REQUIRE(cbrt(x) == SymEngine::cbrt(b));
    REQUIRE(exp(x) == SymEngine::exp(b));
    REQUIRE(log(x) == SymEngine::log(b));
    REQUIRE(abs(x) == SymEngine::abs(b));
    REQUIRE(sin(x) == SymEngine::sin(b));
    REQUIRE(cos(x) == SymEngine::cos(b));
    REQUIRE(tan(x) == SymEngine::tan(b));
    REQUIRE(asin(x) == SymEngine::asin(b));
    REQUIRE(acos(x) == SymEngine::acos(b));
    REQUIRE(atan(x) == SymEngine::atan(b));
    REQUIRE(sinh(x) == SymEngine::sinh(b));
    REQUIRE(cosh(x) == SymEngine::cosh(b));
    REQUIRE(tanh(x) == SymEngine::tanh(b));
    REQUIRE(asinh(x) == SymEngine::asinh(b));
    REQUIRE(acosh(x) == SymEngine::acosh(b));
    REQUIRE(atanh(x) == SymEngine::atanh(b));

    // results are Expressions, so they can be combined directly
    Expression arg = x + y;
    REQUIRE(sin(arg) * cos(arg)
            == Expression(mul(sin(add(b, y)), cos(add(b, y)))));
    REQUIRE(sqrt(Expression(4)) == 2);
    REQUIRE(sin(Expression(0)) == 0);
}

TEST_CASE("Substitution of Expression", "[Expression]")
{
    const Expression x("x");
    const Expression f_x = 2 * x * x;
    const Expression f_x_subs = f_x.subs({{x, integer(2)}});
    REQUIRE(f_x_subs == 8);
}

TEST_CASE("Conversion of Expression", "[Expression]")
{
    const Expression x("x");
    const Expression f_x = x * x;

    REQUIRE(static_cast<int>(f_x.subs({{x, integer(2)}})) == 4);
    REQUIRE(static_cast<double>(f_x.subs({{x, real_double(3.5)}})) == 12.25);
    REQUIRE(static_cast<float>(f_x.subs({{x, real_double(3.5)}})) == 12.25f);
    REQUIRE(std::abs(static_cast<std::complex<double>>(
                         f_x.subs({{x, complex_double({0.0, 2.0})}}))
                     - std::complex<double>(-4, 0))
            < 1e-12);
    REQUIRE(std::abs(static_cast<std::complex<float>>(
                         f_x.subs({{x, complex_double({0.0f, 2.0f})}}))
                     - std::complex<float>(-4, 0))
            < 1e-12);
}

TEST_CASE("Differentiation of Expression", "[Expression]")
{
    const Expression x("x");
    const Expression f_x = x * x;
    const Expression df_dx = f_x.diff(x);
    REQUIRE(df_dx == 2 * x);

    const auto symb_x = symbol("x");
    const Expression df_dsx = f_x.diff(symb_x);
    REQUIRE(df_dsx == 2 * Expression(symb_x));
}
