#ifndef TAILOR_H
#define TAILOR_H

#include "diff.h"

const char * const TAILOR_FORMULA_TEX =
    R"(f(x) = \sum_{k=0}^{n} \frac{f^{(k)}(x_0)}{k!} (x-x_0)^k + o\left((x-x_0)^n\right), \qquad x \to x_0.)";

err_t GetTailorExpression(const DiffContext * ctx, size_t order, binTree * result);

#endif // TAILOR_H
