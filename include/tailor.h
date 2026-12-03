#ifndef TAILOR_H
#define TAILOR_H

#include "diff.h"

const char * const TAILOR_FORMULA_TEX =
    R"(f(x) = \sum_{k=0}^{n} \frac{f^{(k)}(0)}{k!} x^k + o\left(x^n\right), \qquad x \to 0.)";

err_t GetTailorExpression(const DiffContext * ctx, size_t order, binTree * result);

#endif // TAILOR_H
