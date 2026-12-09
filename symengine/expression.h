/**
 *  \file expression.h
 *  Includes the Expression class
 *
 **/

#ifndef SYMENGINE_EXPRESSION_H
#define SYMENGINE_EXPRESSION_H

#include <symengine/add.h>
#include <symengine/pow.h>
#include <symengine/symbol.h>
#include <symengine/complex_double.h>
#include <symengine/eval_double.h>
#include <symengine/printers.h>
#include <symengine/functions.h>

namespace SymEngine
{

// Forward declare these here to avoid including derivative.h and break the
// cycle
SYMENGINE_EXPORT
RCP<const Basic> diff(const RCP<const Basic> &arg, const RCP<const Symbol> &x,
                      bool cache);

SYMENGINE_EXPORT
RCP<const Basic> sdiff(const RCP<const Basic> &arg, const RCP<const Basic> &x,
                       bool cache);

class SYMENGINE_EXPORT Expression
{
private:
    RCP<const Basic> m_basic;

public:
    //! Plain constructor of Expression
    Expression() : m_basic(integer(0)) {}
    //! Construct Expression from integral types
    template <class T>
    Expression(
        T n,
        typename std::enable_if<std::is_integral<T>::value>::type * = nullptr)
        : m_basic(integer(n))
    {
    }
    //! Construct Expression from floating point types
    template <class T>
    Expression(T n,
               typename std::enable_if<std::is_floating_point<T>::value>::type
                   * = nullptr)
        : m_basic(real_double(n))
    {
    }
    //! Construct Expression from std::complex<> types
    template <class T>
    Expression(std::complex<T> n,
               typename std::enable_if<std::is_floating_point<T>::value>::type
                   * = nullptr)
        : m_basic(complex_double(n))
    {
    }

    Expression(const integer_class &n) : m_basic(integer(n)) {}

    Expression(const rational_class &n) : m_basic(Rational::from_mpq(n)) {}

    Expression(RCP<const Basic> &&o) : m_basic(o) {}

    Expression(const RCP<const Basic> &o) : m_basic(o) {}

    //! Construct Expression from RCP of a subclass of Basic, e.g.
    //! `Expression x = symbol("x");`
    template <class T>
    Expression(const RCP<const T> &o,
               typename std::enable_if<std::is_base_of<Basic, T>::value>::type
                   * = nullptr)
        : m_basic(o)
    {
    }

    Expression(const std::string &s);

    //! Construct Expression from Expression
    Expression(const Expression &) = default;
    //! Construct Expression from reference to Expression
    Expression(Expression &&other) SYMENGINE_NOEXCEPT
        : m_basic(std::move(other.m_basic))
    {
    }
    //! Overload assignment operator
    Expression &operator=(const Expression &) = default;
    //! Overload assignment operator for reference
    Expression &operator=(Expression &&other) SYMENGINE_NOEXCEPT
    {
        if (this != &other) {
            this->m_basic = std::move(other.m_basic);
        }
        return *this;
    }
    //! Destructor of Expression
    virtual ~Expression() SYMENGINE_NOEXCEPT {}
    //! Overload stream operator
    friend std::ostream &operator<<(std::ostream &os, const Expression &expr)
    {
        os << expr.m_basic->__str__();
        return os;
    }
    //! Overload addition
    friend Expression operator+(const Expression &a, const Expression &b)
    {
        return Expression(add(a.m_basic, b.m_basic));
    }
    //! Overload addition and assignment(+=)
    Expression &operator+=(const Expression &other)
    {
        m_basic = add(m_basic, other.m_basic);
        return *this;
    }
    //! Overload subtraction
    friend Expression operator-(const Expression &a, const Expression &b)
    {
        return Expression(sub(a.m_basic, b.m_basic));
    }
    operator const RCP<const Basic> &() const
    {
        return m_basic;
    }
    //! Differentiation
    Expression diff(const RCP<const Symbol> &x, bool cache = true) const
    {
        return Expression(SymEngine::diff(m_basic, x, cache));
    }
    //! Differentiation
    Expression diff(const RCP<const Basic> &x, bool cache = true) const
    {
        return Expression(sdiff(m_basic, x, cache));
    }
    //! Substitution
    Expression subs(const map_basic_basic &subs_map) const
    {
        return Expression(m_basic->subs(subs_map));
    }
    //! Real and imaginary parts, as a (real, imag) pair
    std::pair<Expression, Expression> as_real_imag() const
    {
        RCP<const Basic> real, imag;
        SymEngine::as_real_imag(m_basic, outArg(real), outArg(imag));
        return std::make_pair(Expression(real), Expression(imag));
    }
    //! Elementary functions of an Expression, e.g. `sin(x)`, returning an
    //! Expression. They are hidden friends, found only by argument-dependent
    //! lookup when the argument is an Expression, so calls with an RCP and
    //! uses of e.g. `&SymEngine::sin` still refer to the RCP<const Basic>
    //! overloads. They are also templates constrained to Expression, because
    //! MSVC makes friends visible to ordinary lookup, and a non-template
    //! friend would then make calls like `sqrt(pi)` (with an RCP<const T>
    //! argument) ambiguous.
#define SYMENGINE_EXPRESSION_FUNCTION(f)                                       \
    template <class T, typename std::enable_if<                                \
                           std::is_same<T, Expression>::value, int>::type      \
                       = 0>                                                    \
    friend Expression f(const T &arg)                                          \
    {                                                                          \
        return Expression(SymEngine::f(arg.get_basic()));                      \
    }
    SYMENGINE_EXPRESSION_FUNCTION(sqrt)
    SYMENGINE_EXPRESSION_FUNCTION(cbrt)
    SYMENGINE_EXPRESSION_FUNCTION(exp)
    SYMENGINE_EXPRESSION_FUNCTION(log)
    SYMENGINE_EXPRESSION_FUNCTION(abs)
    SYMENGINE_EXPRESSION_FUNCTION(sin)
    SYMENGINE_EXPRESSION_FUNCTION(cos)
    SYMENGINE_EXPRESSION_FUNCTION(tan)
    SYMENGINE_EXPRESSION_FUNCTION(asin)
    SYMENGINE_EXPRESSION_FUNCTION(acos)
    SYMENGINE_EXPRESSION_FUNCTION(atan)
    SYMENGINE_EXPRESSION_FUNCTION(sinh)
    SYMENGINE_EXPRESSION_FUNCTION(cosh)
    SYMENGINE_EXPRESSION_FUNCTION(tanh)
    SYMENGINE_EXPRESSION_FUNCTION(asinh)
    SYMENGINE_EXPRESSION_FUNCTION(acosh)
    SYMENGINE_EXPRESSION_FUNCTION(atanh)
#undef SYMENGINE_EXPRESSION_FUNCTION
    //! Evaluation to a floating point type
    template <typename T,
              typename
              = typename std::enable_if<std::is_arithmetic<T>::value>::type>
    explicit operator T() const
    {
        return T(eval_double(*get_basic()));
    }
    //! Evaluation to a complex floating point type
    template <typename T,
              typename
              = typename std::enable_if<std::is_arithmetic<T>::value>::type>
    explicit operator std::complex<T>() const
    {
        return std::complex<T>(eval_complex_double(*get_basic()));
    }
    operator const Basic &() const
    {
        return *m_basic;
    }
    //! Overload unary negative
    Expression operator-() const
    {
        Expression retval(*this);
        retval *= -1;
        return retval;
    }
    //! Overload subtraction and assignment(-=)
    Expression &operator-=(const Expression &other)
    {
        m_basic = sub(m_basic, other.m_basic);
        return *this;
    }
    //! Overload multiplication
    friend Expression operator*(const Expression &a, const Expression &b)
    {
        return Expression(mul(a.m_basic, b.m_basic));
    }
    //! Overload multiplication and assignment (*=)
    Expression &operator*=(const Expression &other)
    {
        m_basic = mul(m_basic, other.m_basic);
        return *this;
    }
    //! Overload Division
    friend Expression operator/(const Expression &a, const Expression &b)
    {
        return Expression(div(a.m_basic, b.m_basic));
    }
    //! Overload Division and assignment (/=)
    Expression &operator/=(const Expression &other)
    {
        m_basic = div(m_basic, other.m_basic);
        return *this;
    }
    //! Overload check equality (==)
    bool operator==(const Expression &other) const
    {
        return eq(*m_basic, *other.m_basic);
    }

    //! Overload check not equal (!=)
    bool operator!=(const Expression &other) const
    {
        return not(*this == other);
    }

    //! Method to get Basic from Expression
    const RCP<const Basic> &get_basic() const
    {
        return m_basic;
    }
};

namespace detail
{
template <class T>
struct is_rcp_basic : std::false_type {
};

template <class T>
struct is_rcp_basic<RCP<const T>> : std::is_base_of<Basic, T> {
};

// Types that pow and expand below accept. Other types convertible to
// Expression (integer_class, std::string, ...) are left out so that these
// templates don't hijack calls meant for overloads of those types.
template <class T>
struct is_expression_arg
    : std::integral_constant<bool, std::is_same<T, Expression>::value
                                       or is_rcp_basic<T>::value
                                       or std::is_arithmetic<T>::value> {
};

// pow and expand below are templates so that they don't take part in
// overload resolution for calls that the RCP<const Basic> overloads (or
// ::pow(double, double)) handle. Otherwise, since RCP<const T> converts
// implicitly to Expression, a call like `pow(x, integer(2))` with `x` an
// RCP<const Symbol> would be ambiguous.
template <class T, class U>
struct enable_expression_pow
    : std::enable_if<is_expression_arg<T>::value and is_expression_arg<U>::value
                     and not(is_rcp_basic<T>::value and is_rcp_basic<U>::value)
                     and not(std::is_arithmetic<T>::value
                             and std::is_arithmetic<U>::value)> {
};

template <class T>
struct enable_expression_expand
    : std::enable_if<is_expression_arg<T>::value
                     and not is_rcp_basic<T>::value> {
};
} // namespace detail

template <class T, class U,
          typename = typename detail::enable_expression_pow<T, U>::type>
inline Expression pow(const T &base, const U &exp)
{
    return pow(Expression(base).get_basic(), Expression(exp).get_basic());
}

inline void mp_pow_ui(Expression &res, const Expression &base,
                      unsigned long exp)
{
    res = pow(base, Expression(integer(static_cast<signed long>(exp))));
}

template <class T,
          typename = typename detail::enable_expression_expand<T>::type>
inline Expression expand(const T &arg)
{
    return expand(Expression(arg).get_basic());
}

inline bool unified_eq(const Expression &a, const Expression &b)
{
    return a == b;
}

inline int unified_compare(const Expression &a, const Expression &b)
{
    return unified_compare(a.get_basic(), b.get_basic());
}

// Utility functions for piranha

namespace detail
{
// This function must have external linkage
SYMENGINE_EXPORT std::string poly_print(const Expression &x);
} // namespace detail

} // namespace SymEngine

#ifdef HAVE_SYMENGINE_PIRANHA

#include <piranha/math.hpp>
#include <piranha/pow.hpp>
#include <piranha/print_coefficient.hpp>
namespace piranha
{
namespace math
{

template <typename T>
struct partial_impl<T, typename std::enable_if<std::is_same<
                           T, SymEngine::Expression>::value>::type> {
    /// Call operator.
    /**
     * @return an instance of Expression constructed from zero.
     */
    SymEngine::Expression operator()(const SymEngine::Expression &,
                                     const std::string &) const
    {
        return SymEngine::Expression(0);
    }
};

template <typename T, typename U>
struct pow_impl<
    T, U,
    typename std::enable_if<std::is_same<T, SymEngine::Expression>::value
                            && std::is_integral<U>::value>::type> {
    SymEngine::Expression operator()(const SymEngine::Expression &x,
                                     const U &y) const
    {
        return SymEngine::pow(SymEngine::Expression(x).get_basic(),
                              SymEngine::integer(y));
    }
};
} // namespace math

template <typename U>
struct print_coefficient_impl<U, typename std::enable_if<std::is_same<
                                     U, SymEngine::Expression>::value>::type> {
    auto operator()(std::ostream &os, const U &cf) const -> decltype(os << cf)
    {
        return os << SymEngine::detail::poly_print(cf);
    }
};
} // namespace piranha
#endif // HAVE_SYMENGINE_PIRANHA

// Utility functions for xeus-cling and xeus-cpp-lite
#if defined(__CLING__) || (defined(__CLANG_REPL__) && defined(__EMSCRIPTEN__))

// clang-format off
#if defined(__has_include) && __has_include(<nlohmann/json.hpp>)
// clang-format on
#include <nlohmann/json.hpp>

namespace SymEngine
{

inline nlohmann::json mime_bundle_repr(const Expression &i)
{
    auto bundle = nlohmann::json::object();
    bundle["text/plain"] = str(i);
    bundle["text/latex"] = "$" + latex(i) + "$";
    return bundle;
}

} // namespace SymEngine
#endif
#endif

#endif // SYMENGINE_EXPRESSION_H
