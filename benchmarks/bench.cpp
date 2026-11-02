#include <benchmark/benchmark.h>
#include <symengine/expression.h>

using SymEngine::Expression;
using SymEngine::symbol;

void expand1(benchmark::State &state)
{
    Expression x = symbol("x"), y = symbol("y"), z = symbol("z"),
               w = symbol("w");
    Expression e, r;
    e = pow(x + y + z + w, state.range(0));
    for (auto _ : state) {
        r = expand(e);
    }
    state.SetComplexityN(state.range(0));
}

void expand2(benchmark::State &state)
{
    Expression x = symbol("x"), y = symbol("y"), z = symbol("z"),
               w = symbol("w");
    Expression e, r;
    e = pow(x + y + z + w, state.range(0));
    e = e * (e + w);
    for (auto _ : state) {
        r = expand(e);
    }
    state.SetComplexityN(state.range(0));
}

void expand3(benchmark::State &state)
{
    Expression x = symbol("x"), y = symbol("y"), z = symbol("z");
    Expression e, r;
    e = pow(pow(x, y) + pow(y, x) + pow(z, x), state.range(0));
    for (auto _ : state) {
        r = expand(e);
    }
    state.SetComplexityN(state.range(0));
}

BENCHMARK(expand1)->RangeMultiplier(2)->Range(2, 64)->Complexity();
BENCHMARK(expand2)->RangeMultiplier(2)->Range(2, 16)->Complexity();
BENCHMARK(expand3)->RangeMultiplier(2)->Range(2, 128)->Complexity();

BENCHMARK_MAIN();
