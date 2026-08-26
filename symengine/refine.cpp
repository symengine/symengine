#include <symengine/refine.h>
#include <symengine/number.h>
#include <symengine/mul.h>
#include <symengine/add.h>

namespace SymEngine
{

void RefineVisitor::bvisit(const Abs &x)
{
    auto farg = x.get_arg();
    auto newarg = apply(farg);
    if (is_true(is_nonnegative(*newarg, assumptions_))) {
        result_ = newarg;
    } else if (is_true(is_nonpositive(*newarg, assumptions_))) {
        result_ = neg(newarg);
    } else if (is_a<Conjugate>(*newarg)) {
        result_ = abs(down_cast<const Conjugate &>(*newarg).get_arg());
    } else {
        result_ = abs(newarg);
    }
}

void RefineVisitor::bvisit(const Sign &x)
{
    auto farg = x.get_arg();
    auto newarg = apply(farg);
    if (is_true(is_positive(*newarg, assumptions_))) {
        result_ = integer(1);
    } else if (is_true(is_negative(*newarg, assumptions_))) {
        result_ = integer(-1);
    } else if (is_true(is_zero(*newarg, assumptions_))) {
        result_ = integer(0);
    } else {
        result_ = sign(newarg);
    }
}

void RefineVisitor::bvisit(const Floor &x)
{
    auto farg = x.get_arg();
    auto newarg = apply(farg);
    if (is_true(is_integer(*newarg, assumptions_))) {
        result_ = newarg;
    } else if (could_extract_minus(*newarg)) {
        result_ = neg(ceiling(neg(newarg)));
    } else {
        result_ = floor(newarg);
    }
}

void RefineVisitor::bvisit(const Ceiling &x)
{
    auto farg = x.get_arg();
    auto newarg = apply(farg);
    if (is_true(is_integer(*newarg, assumptions_))) {
        result_ = newarg;
    } else if (could_extract_minus(*newarg)) {
        result_ = neg(floor(neg(newarg)));
    } else {
        result_ = ceiling(newarg);
    }
}

void RefineVisitor::bvisit(const Conjugate &x)
{
    auto farg = x.get_arg();
    auto newarg = apply(farg);
    if (is_true(is_real(*newarg, assumptions_))) {
        result_ = newarg;
    } else {
        result_ = conjugate(newarg);
    }
}

void RefineVisitor::bvisit(const Max &x)
{
    // positive > nonpositive
    // nonnegative and positive > negative
    vec_basic nonpositive;
    vec_basic negative;
    vec_basic keep;
    bool have_positive = false;
    bool have_nonnegative = false;
    for (auto arg : x.get_args()) {
        auto newarg = apply(arg);
        if (is_true(is_positive(*newarg, assumptions_))) {
            keep.push_back(newarg);
            have_positive = true;
        } else if (is_true(is_nonnegative(*newarg, assumptions_))) {
            keep.push_back(newarg);
            have_nonnegative = true;
        } else if (is_true(is_negative(*newarg, assumptions_))) {
            negative.push_back(newarg);
        } else if (is_true(is_nonpositive(*newarg, assumptions_))) {
            nonpositive.push_back(newarg);
        } else {
            keep.push_back(newarg);
        }
    }
    if (not have_positive and not have_nonnegative
        and not nonpositive.empty()) {
        std::copy(nonpositive.begin(), nonpositive.end(),
                  std::back_inserter(keep));
    }
    if (not have_nonnegative and not have_positive and not negative.empty()) {
        std::copy(negative.begin(), negative.end(), std::back_inserter(keep));
    }

    // Pairwise elimination: for max(a, b), if a is a nonpositive number
    // and b is nonnegative, then b >= 0 >= a so a is dominated.
    if (keep.size() > 1) {
        vec_basic result_keep;
        for (size_t i = 0; i < keep.size(); ++i) {
            bool dominated = false;
            if (is_true(is_nonpositive(*keep[i], assumptions_))) {
                for (size_t j = 0; j < keep.size(); ++j) {
                    if (i == j)
                        continue;
                    if (not eq(*keep[i], *keep[j])
                        and is_true(is_nonnegative(*keep[j], assumptions_))) {
                        dominated = true;
                        break;
                    }
                }
            }
            if (not dominated) {
                result_keep.push_back(keep[i]);
            }
        }
        keep = std::move(result_keep);
    }

    result_ = max(keep);
}

void RefineVisitor::bvisit(const Min &x)
{
    // negative < nonnegative
    // nonpositive and negative < positive
    vec_basic nonnegative;
    vec_basic positive;
    vec_basic keep;
    bool have_negative = false;
    bool have_nonpositive = false;
    for (auto arg : x.get_args()) {
        auto newarg = apply(arg);
        if (is_true(is_negative(*newarg, assumptions_))) {
            keep.push_back(newarg);
            have_negative = true;
        } else if (is_true(is_nonpositive(*newarg, assumptions_))) {
            keep.push_back(newarg);
            have_nonpositive = true;
        } else if (is_true(is_positive(*newarg, assumptions_))) {
            positive.push_back(newarg);
        } else if (is_true(is_nonnegative(*newarg, assumptions_))) {
            nonnegative.push_back(newarg);
        } else {
            keep.push_back(newarg);
        }
    }
    if (not have_negative and not have_nonpositive
        and not nonnegative.empty()) {
        std::copy(nonnegative.begin(), nonnegative.end(),
                  std::back_inserter(keep));
    }
    if (not have_nonpositive and not have_negative and not positive.empty()) {
        std::copy(positive.begin(), positive.end(), std::back_inserter(keep));
    }

    // Pairwise elimination: for min(a, b), if a is a nonnegative number
    // and b is nonpositive, then b <= 0 <= a so a is dominated.
    if (keep.size() > 1) {
        vec_basic result_keep;
        for (size_t i = 0; i < keep.size(); ++i) {
            bool dominated = false;
            if (is_true(is_nonnegative(*keep[i], assumptions_))) {
                for (size_t j = 0; j < keep.size(); ++j) {
                    if (i == j)
                        continue;
                    if (not eq(*keep[i], *keep[j])
                        and is_true(is_nonpositive(*keep[j], assumptions_))) {
                        dominated = true;
                        break;
                    }
                }
            }
            if (not dominated) {
                result_keep.push_back(keep[i]);
            }
        }
        keep = std::move(result_keep);
    }

    result_ = min(keep);
}

void RefineVisitor::bvisit(const Pow &x)
{
    auto exp = x.get_exp();
    auto newexp = apply(exp);
    auto base = x.get_base();
    auto newbase = apply(base);
    // Handle cases when (x**k)**n = x**(k*n) or = abs(x)**(k*n)
    if (is_a<Pow>(*newbase) and is_a_Number(*newexp)) {
        const Pow &inner_pow = down_cast<const Pow &>(*newbase);
        auto inner_exp = inner_pow.get_exp();
        auto inner_base = inner_pow.get_base();
        if (is_true(is_real(*inner_base, assumptions_))
            and is_a_Number(*inner_exp)
            and not down_cast<const Number &>(*inner_exp).is_complex()
            and not down_cast<const Number &>(*newexp).is_complex()) {
            if (is_true(is_positive(*inner_base, assumptions_))) {
                result_ = pow(inner_base, mul(newexp, inner_exp));
                return;
            } else if (is_true(is_even(*inner_exp, assumptions_))) {
                result_ = pow(abs(inner_base), mul(newexp, inner_exp));
                return;
            } else if (is_true(is_odd(*inner_exp, assumptions_))
                       and is_true(
                           is_even(*mul(newexp, sub(inner_exp, integer(1))),
                                   assumptions_))) {
                // For x < 0 and odd k: (x**k)**n = |x|**(k*n) * exp(I*pi*n)
                // and x**(k*n) = |x|**(k*n) * exp(I*pi*k*n), which are equal
                // iff n*(k - 1) is an even integer
                result_ = pow(inner_base, mul(newexp, inner_exp));
                return;
            }
        }
    }
    result_ = pow(newbase, newexp);
}

void RefineVisitor::bvisit(const Log &x)
{
    auto farg = x.get_arg();
    auto newarg = apply(farg);
    if (is_a<Pow>(*newarg)) {
        auto base = down_cast<const Pow &>(*newarg).get_base();
        if (is_true(is_positive(*base, assumptions_))) {
            auto exp = down_cast<const Pow &>(*newarg).get_exp();
            if (is_true(is_real(*exp, assumptions_))) {
                result_ = mul(exp, log(base));
                return;
            }
        }
    } else if (is_a<Integer>(*newarg)) {
        auto base_exp = mp_perfect_power_decomposition(
            down_cast<const Integer &>(*newarg).as_integer_class());
        if (base_exp.second != 1) {
            result_ = mul(make_rcp<const Integer>(base_exp.second),
                          log(make_rcp<const Integer>(base_exp.first)));
            return;
        }
    }
    result_ = log(newarg);
}

void RefineVisitor::bvisit(const Interval &x)
{
    if (eq(*x.get_start(), *SymEngine::infty(-1))
        and eq(*x.get_end(), *SymEngine::infty(1))) {
        result_ = reals();
        return;
    }
    result_ = x.rcp_from_this();
}

void RefineVisitor::bvisit(const Mul &x)
{
    // Apply to children first
    vec_basic newargs;
    for (const auto &a : x.get_args()) {
        newargs.push_back(apply(a));
    }
    RCP<const Basic> expr = mul(newargs);

    // Normalize sign: if Mul has coef=-1 and an Add factor with odd integer
    // exponent, absorb -1 into that Add (negating it).  This allows
    // recognizing e.g. -x/(1-(y-z)) == x/((y-z)-1).
    if (is_a<Mul>(*expr)) {
        const Mul &m = down_cast<const Mul &>(*expr);
        if (m.get_coef()->is_minus_one()) {
            const auto &d = m.get_dict();
            for (auto it = d.begin(); it != d.end(); ++it) {
                if (is_a<Integer>(*(it->second))
                    && is_true(is_odd(*(it->second)))
                    && is_a<Add>(*(it->first))) {
                    RCP<const Basic> exp = it->second;
                    const Add &a = down_cast<const Add &>(*(it->first));
                    umap_basic_num neg_dict;
                    for (const auto &p : a.get_dict()) {
                        neg_dict[p.first] = mulnum(minus_one, p.second);
                    }
                    RCP<const Basic> neg_key = Add::from_dict(
                        mulnum(minus_one, a.get_coef()), std::move(neg_dict));
                    map_basic_basic new_d = d;
                    new_d.erase(it->first);
                    new_d[neg_key] = exp;
                    result_ = Mul::from_dict(one, std::move(new_d));
                    return;
                }
            }
        }
    }
    result_ = expr;
}

RCP<const Basic> refine(const RCP<const Basic> &x,
                        const Assumptions *assumptions)
{
    RefineVisitor b(assumptions);
    return b.apply(x);
}

} // namespace SymEngine
