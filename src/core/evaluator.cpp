// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/evaluator.h"

#include <boost/math/constants/constants.hpp>

namespace pcalc {
namespace {

constexpr int kMaxDepth = 200;
constexpr size_t kMaxTokens = 1000;
constexpr int kMaxFactorial = 3248;     // 3249! passa de 10^10000

struct Failure { Error error; };

[[noreturn]] void fail(Error e) { throw Failure{e}; }

const Number &pi()
{
    static const Number v = boost::math::constants::pi<Number>();
    return v;
}

const Number &euler()
{
    static const Number v = boost::math::constants::e<Number>();
    return v;
}

Number checked(const Number &v)
{
    static const Number high("1e10000");
    static const Number low("1e-10000");
    if (!isfinite(v) || abs(v) >= high)
        fail(Error::Overflow);
    if (v != 0 && abs(v) < low)
        fail(Error::Underflow);
    return v;
}

// Soma em que o que sobra é só resíduo de arredondamento (ex.: √2² − 2) vira zero
Number add(const Number &a, const Number &b)
{
    static const Number eps("1e-95");
    const Number r = a + b;
    const Number m = abs(a) > abs(b) ? abs(a) : abs(b);
    if (r != 0 && abs(r) < m * eps)
        return 0;
    return checked(r);
}

Number divide(const Number &a, const Number &b)
{
    if (b == 0)
        fail(Error::DivisionByZero);
    return checked(a / b);
}

Number integerPower(Number base, unsigned long n)
{
    Number r = 1;
    while (n) {
        if (n & 1)
            r *= base;
        n >>= 1;
        if (n)
            base *= base;
    }
    return r;
}

Number power(const Number &base, const Number &exponent)
{
    if (exponent == 0)
        return 1;
    if (base == 0) {
        if (exponent < 0)
            fail(Error::DivisionByZero);
        return 0;
    }
    Number n;
    const bool integer = nearestInteger(exponent, n);
    if (base < 0 && !integer)
        fail(Error::PowerDomain);
    // Tamanho do resultado conhecido antes de calcular: evita contas enormes
    const Number magnitude = exponent * log10(abs(base));
    if (magnitude >= kMaxExponent)
        fail(Error::Overflow);
    if (magnitude <= -kMaxExponent)
        fail(Error::Underflow);
    if (integer && abs(n) <= 100000) {
        const unsigned long k = abs(n).convert_to<unsigned long>();
        const Number p = integerPower(base, k);
        return checked(n < 0 ? Number(1 / p) : p);
    }
    const Number p = exp(exponent * log(abs(base)));
    if (base < 0 && fmod(abs(n), Number(2)) == 1)
        return checked(-p);
    return checked(p);
}

Number root(const Number &x, int index)
{
    if (index < 1)
        fail(Error::Syntax);
    if (x == 0)
        return 0;
    if (x < 0 && index % 2 == 0)
        fail(Error::NegativeRoot);
    const Number a = abs(x);
    Number r = index == 2 ? Number(sqrt(a)) : Number(exp(log(a) / index));
    // Raiz exata (³√27 = 3): fica com o inteiro, sem resíduo
    Number n;
    if (nearestInteger(r, n) && n < Number("1e40") && integerPower(n, static_cast<unsigned long>(index)) == a)
        r = n;
    return x < 0 ? Number(-r) : r;
}

Number factorial(const Number &x)
{
    Number n;
    if (!nearestInteger(x, n) || n < 0)
        fail(Error::FactorialDomain);
    if (n > kMaxFactorial)
        fail(Error::Overflow);
    Number r = 1;
    for (int i = 2, last = n.convert_to<int>(); i <= last; ++i)
        r *= i;
    return r;
}

struct SinCos { Number sin, cos; };

SinCos sinCos(const Number &x, AngleUnit unit)
{
    // Acima disso os dígitos de π não bastam para saber em que ponto da volta o ângulo cai
    static const Number limit("1e50");
    static const Number zero("1e-45");
    if (abs(x) > limit)
        fail(Error::AngleTooLarge);
    Number r;
    if (unit == AngleUnit::Degrees) {
        const Number d = fmod(x, Number(360));    // exato: decimal
        Number q;
        // Múltiplos de 90° e 30° têm valor exato
        if (nearestInteger(d / 90, q)) {
            const int k = ((q.convert_to<int>() % 4) + 4) % 4;
            static const int s[] = {0, 1, 0, -1};
            static const int c[] = {1, 0, -1, 0};
            return {Number(s[k]), Number(c[k])};
        }
        r = d * pi() / 180;
    } else {
        const Number turn = pi() * 2;
        r = abs(x) > turn ? Number(x - turn * trunc(x / turn)) : x;
    }
    SinCos v{sin(r), cos(r)};
    // sin(π) e cos(π÷2): o que sobra é só o arredondamento de π
    if (abs(v.sin) < zero && abs(x) > Number(1))
        v.sin = 0;
    if (abs(v.cos) < zero)
        v.cos = 0;
    return v;
}

Number fromRadians(const Number &r, AngleUnit unit)
{
    if (unit == AngleUnit::Radians)
        return r;
    Number d = r * 180 / pi();
    Number n;
    return nearestInteger(d, n) ? n : d;
}

Number callFunction(const Token &f, const Number &x, AngleUnit unit)
{
    const std::string &name = f.text;
    if (name == "sqrt")
        return root(x, 2);
    if (name == "cbrt")
        return root(x, 3);
    if (name == "root")
        return root(x, f.index);
    if (name == "ln" || name == "log" || name == "log2") {
        if (x <= 0)
            fail(Error::LogDomain);
        const Number r = name == "ln" ? Number(log(x)) : name == "log" ? Number(log10(x)) : Number(log(x) / log(Number(2)));
        Number n;
        return name != "ln" && nearestInteger(r, n) ? n : r;
    }
    if (name == "sin")
        return sinCos(x, unit).sin;
    if (name == "cos")
        return sinCos(x, unit).cos;
    if (name == "tan") {
        const SinCos v = sinCos(x, unit);
        if (v.cos == 0)
            fail(Error::TangentUndefined);
        return v.sin / v.cos;
    }
    if (name == "asin" || name == "acos") {
        if (abs(x) > 1)
            fail(Error::InverseTrigDomain);
        return fromRadians(name == "asin" ? Number(asin(x)) : Number(acos(x)), unit);
    }
    if (name == "atan")
        return fromRadians(atan(x), unit);
    fail(Error::Syntax);
}

class Parser
{
public:
    Parser(const Tokens &t, AngleUnit unit) : m_t(t), m_unit(unit) {}

    Number run()
    {
        const Number v = expression();
        if (m_i != m_t.size())
            fail(Error::Syntax);
        return v;
    }

private:
    struct Term { Number value; bool percent = false; };

    const Token *peek() const { return m_i < m_t.size() ? &m_t[m_i] : nullptr; }
    bool isOperator(const char *text) const
    {
        const Token *t = peek();
        return t && t->type == TokenType::Operator && t->text == text;
    }

    Number expression()
    {
        if (++m_depth > kMaxDepth)
            fail(Error::TooComplex);
        Number left = term().value;
        while (isOperator("+") || isOperator("-")) {
            const bool minus = m_t[m_i++].text == "-";
            const Term right = term();
            // "200 + 10%": a porcentagem é do valor da esquerda
            const Number v = right.percent ? checked(left * right.value) : right.value;
            left = add(left, minus ? Number(-v) : v);
        }
        --m_depth;
        return left;
    }

    Term term()
    {
        Term t;
        t.value = unary();
        // Só um valor seguido de % (e mais nada) conta como porcentagem do valor da esquerda
        t.percent = m_percent;
        while (isOperator("*") || isOperator("/")) {
            const bool div = m_t[m_i++].text == "/";
            const Number right = unary();
            t.value = div ? divide(t.value, right) : checked(t.value * right);
            t.percent = false;
        }
        return t;
    }

    Number unary()
    {
        if (++m_depth > kMaxDepth)
            fail(Error::TooComplex);
        Number v;
        if (peek() && peek()->type == TokenType::Minus) {
            ++m_i;
            v = -unary();
        } else {
            v = postfix();
            if (isOperator("^")) {
                ++m_i;
                v = power(v, unary());      // da direita para a esquerda: 2^3^2 = 2^9
                m_percent = false;
            }
        }
        --m_depth;
        return v;
    }

    Number postfix()
    {
        Number v = primary();
        m_percent = false;
        while (peek() && peek()->type == TokenType::Postfix) {
            const std::string &p = m_t[m_i++].text;
            m_percent = p == "%";
            if (p == "%")
                v = v / 100;
            else if (p == "!")
                v = factorial(v);
            else
                v = checked(v * v);
        }
        return v;
    }

    Number primary()
    {
        const Token *t = peek();
        if (!t)
            fail(Error::Incomplete);
        ++m_i;
        switch (t->type) {
        case TokenType::Number: {
            Number v;
            if (!parseNumber(t->exact.empty() ? t->text : t->exact, v))
                fail(Error::Syntax);
            return v;
        }
        case TokenType::Constant:
            return t->text == "pi" ? pi() : euler();
        case TokenType::Open:
        case TokenType::Function: {
            const Number v = expression();
            const Token *c = peek();
            if (c) {
                if (c->type != TokenType::Close)
                    fail(Error::Syntax);
                ++m_i;
            }
            return t->type == TokenType::Open ? v : checked(callFunction(*t, v, m_unit));
        }
        default:
            fail(Error::Syntax);
        }
    }

    const Tokens &m_t;
    AngleUnit m_unit;
    size_t m_i = 0;
    int m_depth = 0;
    bool m_percent = false;     // o último valor lido terminou em %
};

}   // namespace

Result evaluate(const Tokens &tokens, AngleUnit unit)
{
    Result r;
    if (tokens.empty()) {
        r.error = Error::Incomplete;
        return r;
    }
    if (tokens.size() > kMaxTokens) {
        r.error = Error::TooComplex;
        return r;
    }
    try {
        r.value = checked(Parser(tokens, unit).run());
    } catch (const Failure &f) {
        r.error = f.error;
    } catch (const std::exception &) {      // erro inesperado da biblioteca numérica
        r.error = Error::Overflow;
    }
    return r;
}

}   // namespace pcalc
