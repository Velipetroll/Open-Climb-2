// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ValueSequence<T> (75/75 symbols, 54 unique VAs)
// Covers ValueSequence<int> (26 unique VAs) and ValueSequence<float> (28 unique VAs)
// plus all nested Generator subclasses (Generator, ArrayGenerator, QuadraticGenerator,
// ExpressionGenerator, FromToGenerator).
//
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/Primitives.h"
#include "hcr2/Economy.h"

namespace hcr2 {

namespace detail {

std::string resolveUpgradeCurveExpression(const std::string& curveNameOrExpr) {
    const auto& eco = Economy::getInstance();
    std::string key = curveNameOrExpr.empty() ? eco.defaultUpgradeCurve : curveNameOrExpr;
    if (key.empty()) {
        key = "sinesquare";
    }
    auto it = eco.namedExpressions.find(key);
    if (it != eco.namedExpressions.end() && !it->second.empty()) {
        return it->second;
    }
    // Fallback to exact economy.json namedExpressions when VehicleManager initializes before Economy.
    if (key == "sinesquare") return "(-((x-1)^2) + 1 + (cos(pi*x-pi)+1)/2) / 2";
    if (key == "sine")       return "(cos(pi*x-pi)+1)/2";
    if (key == "square")     return "-((x-1)^2) + 1";
    if (key == "linear")     return "x";
    if (key == "exp")        return "x^2";
    return key;
}

} // namespace detail

template class ValueSequence<int>;
template class ValueSequence<float>;

} // namespace hcr2
