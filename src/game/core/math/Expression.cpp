// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Expression<float> (7/7 symbols)
// Reconstructed from 
// Wraps ExprTk symbol_table<float>, expression<float>, and parser<float>.
// ============================================================================


#include "hcr2/Primitives.h"

#include <exprtk.hpp>

#include <limits>
#include <memory>

namespace hcr2 {

struct Expression::Impl {
    std::unique_ptr<exprtk::symbol_table<float>> symbolTable;
    std::unique_ptr<exprtk::expression<float>> expression;
    std::unique_ptr<exprtk::parser<float>> parser;
};

Expression::Expression() : m_impl(std::make_unique<Impl>()) {
    m_impl->symbolTable = std::make_unique<exprtk::symbol_table<float>>();
    m_impl->symbolTable->add_constants();
}

Expression::~Expression() = default;

Expression::Expression(Expression&&) noexcept = default;
Expression& Expression::operator=(Expression&&) noexcept = default;

bool Expression::addVariable(const std::string& name, float& var) {
    if (!m_impl || !m_impl->symbolTable) {
        return false;
    }
    return m_impl->symbolTable->add_variable(name, var, false);
}

bool Expression::parse(const std::string& exprStr) {
    if (!m_impl || !m_impl->symbolTable) {
        return false;
    }
    m_impl->expression = std::make_unique<exprtk::expression<float>>();
    m_impl->expression->register_symbol_table(*m_impl->symbolTable);
    m_impl->parser = std::make_unique<exprtk::parser<float>>();
    return m_impl->parser->compile(exprStr, *m_impl->expression);
}

float Expression::evaluate() const {
    if (!m_impl || !m_impl->expression) {
        return 0.0f;
    }
    return m_impl->expression->value();
}

} // namespace hcr2
