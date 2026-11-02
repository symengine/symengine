#include <benchmark/benchmark.h>
#include <symengine/expression.h>
#include <symengine/functions.h>

using SymEngine::Expression;

Expression get_eval_double_expression(int n)
{
    Expression e = sin(Expression(1));

    for (int i = 0; i < n; i++) {
        e = pow((e + pow(Expression(2), -3)) * 3 + 1, Expression(2) / 3);
    }
    return e;
}

void eval_double(benchmark::State &state)
{
    auto e = get_eval_double_expression(state.range(0));
    double r{0};
    for (auto _ : state) {
        r += SymEngine::eval_double(e);
    }
    state.SetComplexityN(state.range(0));
}

BENCHMARK(eval_double)->Range(1 << 1, 1 << 14)->Complexity();

BENCHMARK_MAIN();
