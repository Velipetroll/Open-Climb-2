#pragma once
// ============================================================================
// Phase 2 PC Native Header: Primitives & Template Classes
// ============================================================================

#include <Box2D/Common/b2Math.h>
#include <json/json.h>
#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif
#include <math/CCGeometry.h>

#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace hcr2 {

class PhysicsObject;

// ============================================================================
// 1. FSVec2
// ============================================================================
class FSVec2 {
public:
    float x = 0.0f;
    float y = 0.0f;

    constexpr FSVec2() noexcept = default;
    constexpr FSVec2(float x_, float y_) noexcept : x(x_), y(y_) {}

    float length() const;
    cocos2d::Size toSize() const;
};

// ============================================================================
// 2. VarFloat
// ============================================================================
class VarFloat {
public:
    float base = 0.0f;
    float variance = 0.0f;

    constexpr VarFloat() noexcept = default;
    constexpr VarFloat(float base_, float variance_ = 0.0f) noexcept
        : base(base_), variance(variance_) {}

    float getVar(int seed = -1) const;
};

// ============================================================================
// 3. FSTimer
// ============================================================================
class FSTimer {
public:
    FSTimer();
    uint32_t restart();

    uint32_t getStartTime() const noexcept { return m_startTime; }

private:
    uint32_t m_startTime = 0u;
};

// ============================================================================
// 4. FSComponent
// ============================================================================
class FSComponent {
public:
    FSComponent() = default;
    virtual ~FSComponent();
    virtual void onSimulate(double dt);
    virtual void beginCollision(PhysicsObject* other);
    virtual void endCollision(PhysicsObject* other);
};

// ============================================================================
// 5. FSDisposable & FSCompositeDisposable
// ============================================================================
class FSDisposable {
public:
    virtual void dispose() = 0;
    virtual ~FSDisposable() = default;
};

class FSCompositeDisposable {
public:
    FSCompositeDisposable() = default;
    ~FSCompositeDisposable() = default;

    void dispose();
    void add(FSDisposable* item);

private:
    std::vector<FSDisposable*> m_disposables;
};

// ============================================================================
// 6. FSEvent<Args...> & EventHandler
// ============================================================================
template <typename... Args>
class FSEvent {
public:
    class EventHandler : public FSDisposable {
    public:
        EventHandler(FSEvent* parent, std::function<void(Args...)> func)
            : m_parent(parent), m_func(std::move(func)) {}

        ~EventHandler() override = default;

        void dispose() override {
            if (m_parent != nullptr) {
                m_parent->removeHandler(this);
            }
        }

        FSEvent* m_parent = nullptr;
        std::function<void(Args...)> m_func;
    };

    FSEvent() = default;

    ~FSEvent() {
        for (EventHandler*& handler : m_handlers) {
            if (handler != nullptr) {
                delete handler;
                handler = nullptr;
            }
        }
        m_handlers.clear();
    }

    FSEvent(const FSEvent&) = delete;
    FSEvent& operator=(const FSEvent&) = delete;

    EventHandler* addHandler(std::function<void(Args...)> func) {
        auto* handler = new EventHandler(this, std::move(func));
        m_handlers.push_back(handler);
        return handler;
    }

    void removeHandler(EventHandler* handler) {
        for (auto it = m_handlers.begin(); it != m_handlers.end(); ++it) {
            if (*it == handler) {
                delete handler;
                m_handlers.erase(it);
                return;
            }
        }
    }

    void operator()(Args... args) {
        const std::vector<EventHandler*> snapshot = m_handlers;
        for (EventHandler* handler : snapshot) {
            if (handler != nullptr && static_cast<bool>(handler->m_func)) {
                handler->m_func(args...);
            }
        }
    }

private:
    std::vector<EventHandler*> m_handlers;
};

// ============================================================================
// 7. Expression (PIMPL hiding ExprTk from headers)
// ============================================================================
class Expression {
public:
    Expression();
    ~Expression();

    Expression(const Expression&) = delete;
    Expression& operator=(const Expression&) = delete;
    Expression(Expression&&) noexcept;
    Expression& operator=(Expression&&) noexcept;

    bool addVariable(const std::string& name, float& var);
    bool parse(const std::string& exprStr);
    float evaluate() const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

// ============================================================================
// 8. ValueSequence<T> & Nested Generators
// ============================================================================
namespace detail {

std::string resolveUpgradeCurveExpression(const std::string& curveNameOrExpr);

template <typename T>
inline T castSequenceResult(float val) noexcept {
    if constexpr (std::is_integral_v<T>) {
        if (std::isnan(val)) {
            return static_cast<T>(0);
        }
        if (val >= static_cast<float>(std::numeric_limits<int32_t>::max())) {
            return static_cast<T>(std::numeric_limits<int32_t>::max());
        }
        if (val <= static_cast<float>(std::numeric_limits<int32_t>::min())) {
            return static_cast<T>(std::numeric_limits<int32_t>::min());
        }
        return static_cast<T>(static_cast<int32_t>(val));
    } else {
        return static_cast<T>(val);
    }
}

template <typename T>
inline T parseJsonScalar(const Json::Value& val) {
    if constexpr (std::is_integral_v<T>) {
        return static_cast<T>(val.asInt());
    } else {
        return static_cast<T>(val.asFloat());
    }
}

} // namespace detail

template <typename T>
class ValueSequence {
public:
    class Generator {
    public:
        explicit Generator(int size = 0) noexcept : m_size(size) {}
        virtual ~Generator() = default;

        virtual T operator[](int index) const = 0;

        virtual int size() const { return m_size; }
        virtual void setSize(int size) { m_size = size; }

    protected:
        int m_size = 0;
    };

    class ArrayGenerator : public Generator {
    public:
        ArrayGenerator() : Generator(-1) {}
        explicit ArrayGenerator(std::vector<T> values, int size = -1)
            : Generator(size), m_values(std::move(values)) {}
        ~ArrayGenerator() override = default;

        T operator[](int index) const override {
            const int count = static_cast<int>(m_values.size());
            if (index < count) {
                return (index >= 0) ? m_values[static_cast<size_t>(index)] : T{};
            }
            if (count > 0) {
                return m_values[static_cast<size_t>(count - 1)];
            }
            return T{};
        }

        int size() const override {
            if (this->m_size == -1) {
                return static_cast<int>(m_values.size());
            }
            return this->m_size;
        }

        const std::vector<T>& values() const noexcept { return m_values; }

    private:
        std::vector<T> m_values;
    };

    class QuadraticGenerator : public Generator {
    public:
        QuadraticGenerator(float base, float linear, float exp, int offset = 0) noexcept
            : Generator(std::numeric_limits<int32_t>::max()),
              m_base(base),
              m_linear(linear),
              m_exp(exp),
              m_offset(offset) {}

        ~QuadraticGenerator() override = default;

        T operator[](int index) const override {
            const float x = static_cast<float>(index + m_offset);
            const float p = std::pow(m_exp + 1.0f, x);
            const float lin = x * m_linear;
            const float res = lin + (m_base * p);
            return detail::castSequenceResult<T>(res);
        }

    private:
        float m_base = 0.0f;
        float m_linear = 0.0f;
        float m_exp = 0.0f;
        int m_offset = 0;
    };

    class ExpressionGenerator : public Generator {
    public:
        explicit ExpressionGenerator(const std::string& exprStr, int size = std::numeric_limits<int32_t>::max())
            : Generator(size), m_expr(std::make_unique<Expression>()) {
            m_expr->addVariable("x", m_varX);
            m_expr->parse(exprStr);
        }

        ~ExpressionGenerator() override = default;

        T operator[](int index) const override {
            m_varX = static_cast<float>(index);
            const float res = m_expr ? m_expr->evaluate() : 0.0f;
            return detail::castSequenceResult<T>(res);
        }

    private:
        std::unique_ptr<Expression> m_expr;
        mutable float m_varX = 0.0f;
    };

    class FromToGenerator : public Generator {
    public:
        FromToGenerator(float from, float to, const std::string& curveExpr, int size = 0)
            : Generator(size),
              m_from(from),
              m_to(to),
              m_curve(std::make_shared<Expression>()) {
            m_curve->addVariable("x", m_varX);
            m_curve->parse(curveExpr);
        }

        ~FromToGenerator() override = default;

        T operator[](int index) const override {
            const float t = (this->m_size > 1)
                ? (static_cast<float>(index) / static_cast<float>(this->m_size - 1))
                : 0.0f;
            m_varX = t;
            const float w = m_curve ? m_curve->evaluate() : 0.0f;
            const float invW = 1.0f - w;
            const float res = (w * m_to) + (invW * m_from);
            return detail::castSequenceResult<T>(res);
        }

    private:
        float m_from = 0.0f;
        float m_to = 0.0f;
        std::shared_ptr<Expression> m_curve;
        mutable float m_varX = 0.0f;
    };

    ValueSequence() = default;
    explicit ValueSequence(std::shared_ptr<Generator> gen) noexcept
        : m_generator(std::move(gen)) {}
    ValueSequence(float base, float linear, float exp)
        : m_generator(std::make_shared<QuadraticGenerator>(base, linear, exp, 0)) {}
    ValueSequence(const ValueSequence&) = default;
    ValueSequence& operator=(const ValueSequence&) = default;
    ValueSequence(ValueSequence&&) noexcept = default;
    ValueSequence& operator=(ValueSequence&&) noexcept = default;
    virtual ~ValueSequence() = default;

    T operator[](int index) const {
        if (!m_generator) {
            return static_cast<T>(-1);
        }
        return (*m_generator)[index];
    }

    int size() const {
        return m_generator ? m_generator->size() : 0;
    }

    void setSize(int size) {
        if (m_generator) {
            m_generator->setSize(size);
        }
    }

    void parseJson(const Json::Value& json) {
        if (json.isNull()) {
            m_generator.reset();
            return;
        }
        if (json.isArray()) {
            std::vector<T> vals;
            vals.reserve(json.size());
            for (const Json::Value& item : json) {
                vals.push_back(detail::parseJsonScalar<T>(item));
            }
            m_generator = std::make_shared<ArrayGenerator>(std::move(vals), -1);
            return;
        }
        if (json.isNumeric()) {
            std::vector<T> vals{detail::parseJsonScalar<T>(json)};
            m_generator = std::make_shared<ArrayGenerator>(std::move(vals), -1);
            return;
        }
        if (json.isString()) {
            m_generator = std::make_shared<ExpressionGenerator>(json.asString());
            return;
        }
        if (json.isObject()) {
            if (json.isMember("QuadraticExpression")) {
                const Json::Value& q = json["QuadraticExpression"];
                const float base = q.isMember("base") ? q["base"].asFloat() : 0.0f;
                const float linear = q.isMember("linear") ? q["linear"].asFloat() : 0.0f;
                const float exp = q.isMember("exp") ? q["exp"].asFloat() : 0.0f;
                const int offset = q.isMember("offset") ? q["offset"].asInt() : 0;
                m_generator = std::make_shared<QuadraticGenerator>(base, linear, exp, offset);
                return;
            }
            if (json.isMember("FromToExpression")) {
                const Json::Value& ft = json["FromToExpression"];
                const float from = ft.isMember("from") ? ft["from"].asFloat() : 0.0f;
                const float to = ft.isMember("to") ? ft["to"].asFloat() : 0.0f;
                const std::string rawCurve = ft.isMember("curve") ? ft["curve"].asString() : std::string();
                const std::string curve = detail::resolveUpgradeCurveExpression(rawCurve);
                const int sz = ft.isMember("size") ? ft["size"].asInt() : 0;
                m_generator = std::make_shared<FromToGenerator>(from, to, curve, sz);
                return;
            }
            if (json.isMember("base") || json.isMember("linear") || json.isMember("exp")) {
                const float base = json.isMember("base") ? json["base"].asFloat() : 0.0f;
                const float linear = json.isMember("linear") ? json["linear"].asFloat() : 0.0f;
                const float exp = json.isMember("exp") ? json["exp"].asFloat() : 0.0f;
                const int offset = json.isMember("offset") ? json["offset"].asInt() : 0;
                m_generator = std::make_shared<QuadraticGenerator>(base, linear, exp, offset);
                return;
            }
            if (json.isMember("from") || json.isMember("to")) {
                const float from = json.isMember("from") ? json["from"].asFloat() : 0.0f;
                const float to = json.isMember("to") ? json["to"].asFloat() : 0.0f;
                const std::string rawCurve = json.isMember("curve") ? json["curve"].asString() : std::string();
                const std::string curve = detail::resolveUpgradeCurveExpression(rawCurve);
                const int sz = json.isMember("size") ? json["size"].asInt() : 0;
                m_generator = std::make_shared<FromToGenerator>(from, to, curve, sz);
                return;
            }
        }
    }

    const std::shared_ptr<Generator>& generator() const noexcept { return m_generator; }

private:
    std::shared_ptr<Generator> m_generator;
};

template <typename T>
inline void parseJson(const Json::Value& json, ValueSequence<T>& out) {
    out.parseJson(json);
}

extern template class ValueSequence<int>;
extern template class ValueSequence<float>;

// ============================================================================
// 9. VectorSequence
// ============================================================================
class VectorSequence {
public:
    ValueSequence<float> x;
    ValueSequence<float> y;

    VectorSequence() = default;
    virtual ~VectorSequence() = default;

    b2Vec2 operator[](int index) const {
        return b2Vec2(x[index], y[index]);
    }

    void parseJson(const Json::Value& json) {
        if (json.isArray()) {
            if (json.size() >= 1u) {
                x.parseJson(json[0u]);
            }
            if (json.size() >= 2u) {
                y.parseJson(json[1u]);
            }
        } else if (json.isObject()) {
            if (json.isMember("x")) {
                x.parseJson(json["x"]);
            }
            if (json.isMember("y")) {
                y.parseJson(json["y"]);
            }
        }
    }
};

inline void parseJson(const Json::Value& json, VectorSequence& out) {
    out.parseJson(json);
}

} // namespace hcr2
