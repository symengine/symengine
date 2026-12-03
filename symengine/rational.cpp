#include <symengine/rational.h>
#include <symengine/pow.h>
#include <symengine/symengine_exception.h>

#include <cmath>
#include <limits>

namespace SymEngine
{

double mp_get_d_rational(const integer_class &num, const integer_class &den)
{
    SYMENGINE_ASSERT(mp_sign(den) > 0)
    if (mp_sign(num) == 0) {
        return 0.0;
    }
    bool negative = mp_sign(num) < 0;
    integer_class a = mp_abs(num);
    long abits = static_cast<long>(mp_bit_length(a));
    long dbits = static_cast<long>(mp_bit_length(den));
    if (abits <= 53 and dbits <= 53) {
        // Both are exact doubles and IEEE division is correctly rounded
        double res = mp_get_d(a) / mp_get_d(den);
        return negative ? -res : res;
    }
    // Scale so that the quotient t = floor(a * 2**s / den) satisfies
    // 2**54 <= t < 2**56. Then |num/den| is t * 2**-s plus a remainder r.
    long s = 55 - (abits - dbits);
    integer_class b = den, t, r;
    if (s >= 0) {
        a <<= static_cast<unsigned long>(s);
    } else {
        b <<= static_cast<unsigned long>(-s);
    }
    mp_fdiv_qr(t, r, a, b);
    long tbits = static_cast<long>(mp_bit_length(t));
    // |num/den| is in [2**(tbits - 1 - s), 2**(tbits - s))
    if (tbits - 1 - s >= 1024) {
        // result overflows since IEEE-754 double exponent is
        // (-1022, 1023)
        return negative ? -std::numeric_limits<double>::infinity()
                        : std::numeric_limits<double>::infinity();
    }
    // Keep the leading 53 bits of t and drop the rest, rounding to nearest
    // with ties to even, using r as a sticky bit.
    long shift = tbits - 53;
    integer_class m = t;
    m >>= static_cast<unsigned long>(shift);
    integer_class rem = m;
    rem <<= static_cast<unsigned long>(shift);
    rem = t - rem;
    integer_class half(1);
    half <<= static_cast<unsigned long>(shift - 1);
    bool m_odd = mp_scan1(m) == 0;
    if (rem > half or (rem == half and (mp_sign(r) != 0 or m_odd))) {
        m += integer_class(1);
    }
    // m <= 2**53, so it converts exactly; ldexp overflows to inf
    double res = std::ldexp(mp_get_d(m), static_cast<int>(shift - s));
    return negative ? -res : res;
}

bool Rational::is_canonical(const rational_class &i) const
{
    rational_class x = i;
    canonicalize(x);
    // If 'x' is an integer, it should not be Rational:
    if (SymEngine::get_den(x) == 1)
        return false;
    // if 'i' is not in canonical form:
    if (SymEngine::get_num(x) != SymEngine::get_num(i))
        return false;
    if (SymEngine::get_den(x) != SymEngine::get_den(i))
        return false;
    return true;
}

RCP<const Number> Rational::from_mpq(const rational_class &i)
{
    // If the result is an Integer, return an Integer:
    if (SymEngine::get_den(i) == 1) {
        return integer(SymEngine::get_num(i));
    } else {
        rational_class j(i);
        return make_rcp<const Rational>(std::move(j));
    }
}

RCP<const Number> Rational::from_mpq(rational_class &&i)
{
    // If the result is an Integer, return an Integer:
    if (SymEngine::get_den(i) == 1) {
        return integer(SymEngine::get_num(i));
    } else {
        return make_rcp<const Rational>(std::move(i));
    }
}

RCP<const Number> Rational::from_two_ints(const Integer &n, const Integer &d)
{
    if (d.as_integer_class() == 0) {
        if (n.as_integer_class() == 0) {
            return Nan;
        } else {
            return ComplexInf;
        }
    }
#if SYMENGINE_INTEGER_CLASS == SYMENGINE_BOOSTMP
    // workaround https://github.com/boostorg/rational/issues/27
    rational_class q;
    if (d.as_integer_class() < 0) {
        q = rational_class(-n.as_integer_class(), -d.as_integer_class());
    } else {
        q = rational_class(n.as_integer_class(), d.as_integer_class());
    }
#else
    rational_class q(n.as_integer_class(), d.as_integer_class());
#endif
    // This is potentially slow, but has to be done, since 'n/d' might not be
    // in canonical form.
    canonicalize(q);

    return Rational::from_mpq(std::move(q));
}

RCP<const Number> Rational::from_two_ints(long n, long d)
{
    if (d == 0) {
        if (n == 0) {
            return Nan;
        } else {
            return ComplexInf;
        }
    }
#if SYMENGINE_INTEGER_CLASS == SYMENGINE_BOOSTMP
    // workaround https://github.com/boostorg/rational/issues/27
    if (d < 0) {
        d *= -1;
        n *= -1;
    }
#endif
    rational_class q(n, d);

    // This is potentially slow, but has to be done, since 'n/d' might not be
    // in canonical form.
    canonicalize(q);

    return Rational::from_mpq(q);
}

hash_t Rational::__hash__() const
{
    // only the least significant bits that fit into "signed long int" are
    // hashed:
    hash_t seed = SYMENGINE_RATIONAL;
    hash_combine<long long int>(seed, mp_get_si(SymEngine::get_num(this->i)));
    hash_combine<long long int>(seed, mp_get_si(SymEngine::get_den(this->i)));
    return seed;
}

bool Rational::__eq__(const Basic &o) const
{
    if (is_a<Rational>(o)) {
        const Rational &s = down_cast<const Rational &>(o);
        return this->i == s.i;
    }
    return false;
}

int Rational::compare(const Basic &o) const
{
    if (is_a<Rational>(o)) {
        const Rational &s = down_cast<const Rational &>(o);
        if (i == s.i)
            return 0;
        return i < s.i ? -1 : 1;
    }
    if (is_a<Integer>(o)) {
        const Integer &s = down_cast<const Integer &>(o);
        return i < s.as_integer_class() ? -1 : 1;
    }
    throw NotImplementedError("unhandled comparison of Rational");
}

void get_num_den(const Rational &rat, const Ptr<RCP<const Integer>> &num,
                 const Ptr<RCP<const Integer>> &den)
{
    *num = integer(SymEngine::get_num(rat.as_rational_class()));
    *den = integer(SymEngine::get_den(rat.as_rational_class()));
}

bool Rational::is_perfect_power(bool is_expected) const
{
    const integer_class &num = SymEngine::get_num(i);
    if (num == 1)
        return mp_perfect_power_p(SymEngine::get_den(i));

    const integer_class &den = SymEngine::get_den(i);
    // TODO: fix this
    if (not is_expected) {
        if (mp_cmpabs(num, den) > 0) {
            if (!mp_perfect_power_p(den))
                return false;
        } else {
            if (!mp_perfect_power_p(num))
                return false;
        }
    }
    integer_class prod = num * den;
    return mp_perfect_power_p(prod);
}

bool Rational::nth_root(const Ptr<RCP<const Number>> &the_rat,
                        unsigned long n) const
{
    if (n == 0)
        throw SymEngineException("i_nth_root: Can not find Zeroth root");
    SYMENGINE_ASSERT_MSG(n % 2 == 1 or not this->is_negative(),
                         "Rational::nth_root: even root of a negative number");

#if SYMENGINE_INTEGER_CLASS != SYMENGINE_BOOSTMP
    rational_class r;
    int ret = mp_root(SymEngine::get_num(r), SymEngine::get_num(i), n);
    if (ret == 0)
        return false;
    ret = mp_root(SymEngine::get_den(r), SymEngine::get_den(i), n);
    if (ret == 0)
        return false;
#else
    // boost::multiprecision::cpp_rational doesn't provide
    // non-const get_num and get_den
    integer_class num, den;
    int ret = mp_root(num, SymEngine::get_num(i), n);
    if (ret == 0)
        return false;
    ret = mp_root(den, SymEngine::get_den(i), n);
    if (ret == 0)
        return false;
    rational_class r(num, den);
#endif
    // No need to canonicalize since `this` is in canonical form
    *the_rat = make_rcp<const Rational>(std::move(r));
    return true;
}

RCP<const Basic> Rational::powrat(const Rational &other) const
{
    return SymEngine::mul(other.rpowrat(*this->get_num()),
                          other.neg()->rpowrat(*this->get_den()));
}

RCP<const Basic> Rational::rpowrat(const Integer &other) const
{
    if (other.is_one()) {
        return one;
    }
    RCP<const Integer> res;
    if (mp_fits_ulong_p(SymEngine::get_den(i))) {
        unsigned long den = mp_get_ui(SymEngine::get_den(i));
        if (other.is_negative()) {
            RCP<const Integer> neg_other = other.neg();
            if (not other.is_minus_one()
                and i_nth_root(outArg(res), *neg_other, den)) {
                return SymEngine::mul(this->rpowrat(*minus_one),
                                      res->powint(*get_num()));
            }
        } else if (i_nth_root(outArg(res), other, den)) {
            // res == other**(1/den)
            // return res**num
            return res->powint(*get_num());
        }
    }
    integer_class q, r;
    auto num = SymEngine::get_num(i);
    auto den = SymEngine::get_den(i);

    mp_fdiv_qr(q, r, num, den);
    // Here we make the exponent postive and a fraction between
    // 0 and 1. We multiply numerator and denominator appropriately
    // to achieve this
    RCP<const Number> coef = other.powint(*integer(q));
    map_basic_basic surd;

    if ((other.is_negative()) and den == 2) {
        imulnum(outArg(coef), I);
        // if other.neg() is one, no need to add it to dict
        if (not other.is_minus_one())
            insert(surd, other.neg(),
                   Rational::from_mpq(rational_class(r, den)));
    } else {
        insert(surd, other.rcp_from_this(),
               Rational::from_mpq(rational_class(r, den)));
    }
    return Mul::from_dict(coef, std::move(surd));
}

} // namespace SymEngine
