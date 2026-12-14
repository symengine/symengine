// Checks that the LLVM visitors work when the symengine shared library is
// loaded with dlopen(RTLD_LOCAL), as it is from a Python extension module.
// The libraries loaded with it (libstdc++, libgcc_s, ...) are then not in the
// global scope of the process, which is where the JIT looks for symbols that
// LLVM emits calls to, such as __powidf2 for llvm.powi on AArch64.
//
// This program is written in C and does not link to symengine, so that
// libgcc_s is not loaded globally by the program itself. Usage:
//     test_llvm_dlopen /path/to/libsymengine.so

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

typedef void *(*new_fn)(void);
typedef void (*free_fn)(void *);
typedef int (*symbol_set_fn)(void *, const char *);
typedef int (*integer_set_si_fn)(void *, long);
typedef int (*binary_op_fn)(void *, const void *, const void *);
typedef int (*vecbasic_push_back_fn)(void *, const void *);
typedef int (*visitor_init_fn)(void *, const void *, const void *, int, int);
typedef void (*double_call_fn)(void *, double *, const double *);
typedef void (*float_call_fn)(void *, float *, const float *);

static void *lib;

static void *load(const char *name)
{
    void *f = dlsym(lib, name);
    if (f == NULL) {
        fprintf(stderr, "dlsym(%s) failed: %s\n", name, dlerror());
        exit(1);
    }
    return f;
}

static int close_to(double a, double b)
{
    double d = a - b;
    double m = b < 0 ? -b : b;
    return (d < 0 ? -d : d) <= 1e-5 * (m > 1 ? m : 1);
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s /path/to/libsymengine.so\n", argv[0]);
        return 2;
    }
    lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (lib == NULL) {
        fprintf(stderr, "dlopen(%s) failed: %s\n", argv[1], dlerror());
        return 1;
    }

    new_fn basic_new_heap = (new_fn)load("basic_new_heap");
    free_fn basic_free_heap = (free_fn)load("basic_free_heap");
    symbol_set_fn symbol_set = (symbol_set_fn)load("symbol_set");
    integer_set_si_fn integer_set_si
        = (integer_set_si_fn)load("integer_set_si");
    binary_op_fn basic_pow = (binary_op_fn)load("basic_pow");
    binary_op_fn basic_mul = (binary_op_fn)load("basic_mul");
    new_fn vecbasic_new = (new_fn)load("vecbasic_new");
    free_fn vecbasic_free = (free_fn)load("vecbasic_free");
    vecbasic_push_back_fn vecbasic_push_back
        = (vecbasic_push_back_fn)load("vecbasic_push_back");

    new_fn double_new = (new_fn)load("llvm_double_visitor_new");
    visitor_init_fn double_init
        = (visitor_init_fn)load("llvm_double_visitor_init");
    double_call_fn double_call
        = (double_call_fn)load("llvm_double_visitor_call");
    free_fn double_free = (free_fn)load("llvm_double_visitor_free");
    new_fn float_new = (new_fn)load("llvm_float_visitor_new");
    visitor_init_fn float_init
        = (visitor_init_fn)load("llvm_float_visitor_init");
    float_call_fn float_call = (float_call_fn)load("llvm_float_visitor_call");
    free_fn float_free = (free_fn)load("llvm_float_visitor_free");

    // args = [x, y], exprs = [x**2, x**3*y, x**(-2)]
    void *x = basic_new_heap(), *y = basic_new_heap();
    void *n = basic_new_heap(), *e = basic_new_heap(), *t = basic_new_heap();
    void *args = vecbasic_new(), *exprs = vecbasic_new();
    symbol_set(x, "x");
    symbol_set(y, "y");
    vecbasic_push_back(args, x);
    vecbasic_push_back(args, y);
    integer_set_si(n, 2);
    basic_pow(e, x, n);
    vecbasic_push_back(exprs, e);
    integer_set_si(n, 3);
    basic_pow(t, x, n);
    basic_mul(e, t, y);
    vecbasic_push_back(exprs, e);
    integer_set_si(n, -2);
    basic_pow(e, x, n);
    vecbasic_push_back(exprs, e);

    const double expected[3] = {2.25, 6.75, 1 / 2.25};
    int failures = 0;
    int opt_level, i;
    for (opt_level = 0; opt_level <= 3; opt_level++) {
        void *v = double_new();
        int err = double_init(v, args, exprs, 0, opt_level);
        if (err) {
            fprintf(stderr,
                    "llvm_double_visitor_init failed at opt_level %d "
                    "(error %d)\n",
                    opt_level, err);
            failures++;
        } else {
            const double inps[2] = {1.5, 2.0};
            double outs[3];
            double_call(v, outs, inps);
            for (i = 0; i < 3; i++) {
                if (!close_to(outs[i], expected[i])) {
                    fprintf(stderr,
                            "double opt_level %d: output %d is %g, "
                            "expected %g\n",
                            opt_level, i, outs[i], expected[i]);
                    failures++;
                }
            }
        }
        double_free(v);

        v = float_new();
        err = float_init(v, args, exprs, 0, opt_level);
        if (err) {
            fprintf(stderr,
                    "llvm_float_visitor_init failed at opt_level %d "
                    "(error %d)\n",
                    opt_level, err);
            failures++;
        } else {
            const float inps[2] = {1.5f, 2.0f};
            float outs[3];
            float_call(v, outs, inps);
            for (i = 0; i < 3; i++) {
                if (!close_to(outs[i], expected[i])) {
                    fprintf(stderr,
                            "float opt_level %d: output %d is %g, "
                            "expected %g\n",
                            opt_level, i, (double)outs[i], expected[i]);
                    failures++;
                }
            }
        }
        float_free(v);
    }

    vecbasic_free(exprs);
    vecbasic_free(args);
    basic_free_heap(t);
    basic_free_heap(e);
    basic_free_heap(n);
    basic_free_heap(y);
    basic_free_heap(x);
    dlclose(lib);

    if (failures) {
        fprintf(stderr, "%d failures\n", failures);
        return 1;
    }
    return 0;
}
