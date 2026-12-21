// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "core/expression.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace pcalc {
namespace {

constexpr size_t kMaxDigits = 32;       // dígitos por número digitado
const char *const kSuperscript[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};

bool isDigit(char c) { return c >= '0' && c <= '9'; }

std::string superscript(const std::string &digits)
{
    std::string r;
    for (char c : digits)
        r += c == '-' ? std::string("⁻") : isDigit(c) ? std::string(kSuperscript[c - '0']) : std::string();
    return r;
}

std::string functionLabel(const Token &t)
{
    if (t.text == "sqrt") return "√";
    if (t.text == "cbrt") return "³√";
    if (t.text == "root") return superscript(std::to_string(t.index)) + "√";
    if (t.text == "asin") return "sin⁻¹";
    if (t.text == "acos") return "cos⁻¹";
    if (t.text == "atan") return "tan⁻¹";
    if (t.text == "log2") return "log₂";
    return t.text;
}

size_t digitCount(const std::string &s)
{
    return static_cast<size_t>(std::count_if(s.begin(), s.end(), isDigit));
}

bool startsWith(const std::string &s, size_t at, const std::string &what)
{
    return !what.empty() && s.compare(at, what.size(), what) == 0;
}

}   // namespace

// ---------- Números na tela ----------

std::string formatNumber(const std::string &raw, const NumberFormat &f)
{
    std::string s = raw;
    std::string out;
    if (!s.empty() && s[0] == '-') {
        out = "−";
        s.erase(0, 1);
    }
    std::string exponent;
    const size_t e = s.find('e');
    if (e != std::string::npos) {
        exponent = std::to_string(std::atoi(s.c_str() + e + 1));
        s.erase(e);
    }
    const size_t dot = s.find('.');
    const std::string integer = s.substr(0, dot);
    for (size_t i = 0; i < integer.size(); ++i) {
        if (f.grouping && i > 0 && (integer.size() - i) % 3 == 0)
            out += f.group;
        out += integer[i];
    }
    if (dot != std::string::npos)
        out += f.decimal + s.substr(dot + 1);
    if (!exponent.empty())
        out += "×10" + superscript(exponent);
    return out;
}

std::string formatPlain(const std::string &raw, const NumberFormat &f)
{
    std::string s = raw;
    const size_t dot = s.find('.');
    if (dot != std::string::npos)
        s.replace(dot, 1, f.decimal);
    return s;
}

std::string readNumber(const std::string &text, const NumberFormat &f)
{
    std::string s;
    for (size_t i = 0; i < text.size();) {
        // Espaços (inclusive os que não quebram linha) servem de milhar em vários países
        if (std::isspace(static_cast<unsigned char>(text[i]))) { s += ' '; ++i; continue; }
        if (startsWith(text, i, "\u00A0")) { s += ' '; i += 2; continue; }
        if (startsWith(text, i, "\u202F")) { s += ' '; i += 3; continue; }
        if (startsWith(text, i, "−")) { s += '-'; i += std::string("−").size(); continue; }
        if (startsWith(text, i, "’")) { s += ' '; i += std::string("’").size(); continue; }
        s += text[i++];
    }
    const auto trim = [&s] {
        s.erase(0, std::min(s.find_first_not_of(' '), s.size()));
        s.erase(s.find_last_not_of(' ') + 1);
    };
    trim();
    std::string sign;
    if (!s.empty() && (s[0] == '-' || s[0] == '+')) {
        if (s[0] == '-')
            sign = "-";
        s.erase(0, 1);
        trim();
    }
    std::string exponent;
    const size_t e = s.find_first_of("eE");
    if (e != std::string::npos) {
        exponent = "e" + s.substr(e + 1);
        s.erase(e);
    }
    // Qual dos dois sinais é o decimal? O último, se aparecem os dois; se aparece um só, uma
    // vez, é o decimal, a não ser que seja o de milhar daqui e venha em grupo de três ("1.500").
    const size_t lastDot = s.rfind('.');
    const size_t lastComma = s.rfind(',');
    char decimal = 0;
    if (lastDot != std::string::npos && lastComma != std::string::npos) {
        decimal = lastDot > lastComma ? '.' : ',';
    } else if (lastDot != std::string::npos || lastComma != std::string::npos) {
        const char c = lastDot != std::string::npos ? '.' : ',';
        const size_t at = s.rfind(c);
        const bool single = s.find(c) == at;
        const bool looksGrouped = at >= 1 && at <= 3 && s[0] != '0' && s.size() - at - 1 == 3;
        if (single && !(f.group == std::string(1, c) && looksGrouped))
            decimal = c;
    }
    std::string r;
    size_t sinceGroup = 0;
    bool grouped = false;
    bool fraction = false;
    for (char c : s) {
        if (isDigit(c)) {
            r += c;
            ++sinceGroup;
        } else if (c == decimal && !fraction) {
            if (grouped && sinceGroup != 3)
                return {};
            fraction = true;
            r += '.';
        } else if ((c == '.' || c == ',' || c == ' ') && !fraction) {
            // Milhar: de 1 a 3 dígitos antes do primeiro, três em cada um dos seguintes
            if (sinceGroup == 0 || sinceGroup > 3 || (grouped && sinceGroup != 3))
                return {};
            grouped = true;
            sinceGroup = 0;
        } else {
            return {};
        }
    }
    if (grouped && !fraction && sinceGroup != 3)
        return {};
    if (digitCount(r) == 0)
        return {};
    if (r[0] == '.')
        r = "0" + r;
    if (r.back() == '.')
        r.pop_back();
    const size_t dot = r.find('.');
    const size_t integerSize = dot == std::string::npos ? r.size() : dot;
    r.erase(0, std::min(r.find_first_not_of('0'), integerSize - 1));
    r = sign + r + exponent;
    Number check;
    return parseNumber(r, check) ? r : std::string();
}

// ---------- Edição ----------

bool Expression::endsWithOperand() const
{
    if (m_tokens.empty())
        return false;
    const TokenType t = m_tokens.back().type;
    return t == TokenType::Number || t == TokenType::Constant || t == TokenType::Close || t == TokenType::Postfix;
}

// "2π", "3(4)" e "5√9" ganham o × que falta, à vista de todos
void Expression::multiplyIfNeeded()
{
    if (endsWithOperand())
        m_tokens.push_back({TokenType::Operator, "*", {}});
}

bool Expression::digit(char d)
{
    if (!isDigit(d))
        return false;
    if (!m_tokens.empty() && m_tokens.back().type == TokenType::Number && m_tokens.back().exact.empty()) {
        std::string &s = m_tokens.back().text;
        if (digitCount(s) >= kMaxDigits || s.find('e') != std::string::npos)
            return false;
        if (s == "0")
            s.clear();
        s += d;
        return true;
    }
    if (full())
        return false;
    multiplyIfNeeded();
    m_tokens.push_back({TokenType::Number, std::string(1, d), {}});
    return true;
}

bool Expression::decimalPoint()
{
    if (!m_tokens.empty() && m_tokens.back().type == TokenType::Number && m_tokens.back().exact.empty()) {
        std::string &s = m_tokens.back().text;
        if (s.find_first_of(".e") != std::string::npos)
            return false;
        s += '.';
        return true;
    }
    if (!digit('0'))
        return false;
    m_tokens.back().text += '.';
    return true;
}

// "−5" vindo da tecla ± ou de um resultado é um número negativo: antes de elevar vira "(−5)",
// e (−5)² dá 25. Já "−5²" digitado com a tecla menos segue a matemática: −25.
void Expression::protectSign()
{
    if (!endsWithOperand())
        return;
    const size_t start = lastOperandStart();
    if (start == 0 || m_tokens[start - 1].type != TokenType::Minus || m_tokens[start - 1].text != "±")
        return;
    m_tokens.insert(m_tokens.begin() + static_cast<long>(start) - 1, {TokenType::Open, "(", {}});
    m_tokens.push_back({TokenType::Close, ")", {}});
}

bool Expression::op(char o)
{
    if (full())
        return false;
    if (o == '^')
        protectSign();
    if (!endsWithOperand()) {
        // Menos na frente de um valor: no começo, depois de "(", ×, ÷ ou ^
        const bool afterOperator = !m_tokens.empty() && m_tokens.back().type == TokenType::Operator;
        const std::string last = afterOperator ? m_tokens.back().text : std::string();
        if (o == '-' && last != "+" && last != "-") {
            if (!m_tokens.empty() && m_tokens.back().type == TokenType::Minus)
                return false;
            m_tokens.push_back({TokenType::Minus, "-", {}});
            return true;
        }
        // Outro operador: troca o que estava pendente
        size_t n = m_tokens.size();
        if (n && m_tokens[n - 1].type == TokenType::Minus)
            --n;
        if (n == 0 || m_tokens[n - 1].type != TokenType::Operator)
            return false;
        m_tokens.resize(n - 1);
    }
    m_tokens.push_back({TokenType::Operator, std::string(1, o), {}});
    return true;
}

bool Expression::open()
{
    if (full())
        return false;
    multiplyIfNeeded();
    m_tokens.push_back({TokenType::Open, "(", {}});
    return true;
}

bool Expression::close()
{
    if (full() || openParens() == 0 || !endsWithOperand())
        return false;
    m_tokens.push_back({TokenType::Close, ")", {}});
    return true;
}

bool Expression::function(const std::string &name)
{
    if (full())
        return false;
    multiplyIfNeeded();
    m_tokens.push_back({TokenType::Function, name, {}});
    return true;
}

bool Expression::constant(const std::string &name)
{
    if (full())
        return false;
    multiplyIfNeeded();
    m_tokens.push_back({TokenType::Constant, name, {}});
    return true;
}

bool Expression::postfix(const std::string &name)
{
    if (full() || !endsWithOperand())
        return false;
    if (name != "%")
        protectSign();
    m_tokens.push_back({TokenType::Postfix, name, {}});
    return true;
}

bool Expression::nthRoot()
{
    if (m_tokens.empty() || m_tokens.back().type != TokenType::Number)
        return false;
    const std::string &s = m_tokens.back().text;
    if (s.size() > 3 || digitCount(s) != s.size() || std::atoi(s.c_str()) < 2)
        return false;
    const int index = std::atoi(s.c_str());
    m_tokens.back() = {TokenType::Function, "root", {}, index};
    return true;
}

size_t Expression::lastOperandStart() const
{
    size_t i = m_tokens.size() - 1;
    while (i > 0 && m_tokens[i].type == TokenType::Postfix)
        --i;
    if (m_tokens[i].type == TokenType::Close) {
        int depth = 0;
        for (;; --i) {
            const TokenType t = m_tokens[i].type;
            if (t == TokenType::Close)
                ++depth;
            else if ((t == TokenType::Open || t == TokenType::Function) && --depth == 0)
                break;
            if (i == 0)
                break;
        }
    }
    return i;
}

bool Expression::negate()
{
    if (full())
        return false;
    if (!endsWithOperand()) {
        if (!m_tokens.empty() && m_tokens.back().type == TokenType::Minus) {
            m_tokens.pop_back();
            return true;
        }
        if (!m_tokens.empty() && m_tokens.back().type == TokenType::Operator
            && (m_tokens.back().text == "+" || m_tokens.back().text == "-"))
            m_tokens.push_back({TokenType::Open, "(", {}});
        m_tokens.push_back({TokenType::Minus, "-", {}});
        return true;
    }
    const auto begin = m_tokens.begin();
    const size_t start = lastOperandStart();
    // Já está como "(−x)": volta a ser x
    if (m_tokens[start].type == TokenType::Open && m_tokens.back().type == TokenType::Close
        && start + 1 < m_tokens.size() && m_tokens[start + 1].type == TokenType::Minus) {
        Expression inner;
        inner.m_tokens.assign(begin + static_cast<long>(start) + 2, m_tokens.end() - 1);
        if (inner.endsWithOperand() && inner.lastOperandStart() == 0) {
            m_tokens.pop_back();
            m_tokens.erase(m_tokens.begin() + static_cast<long>(start), m_tokens.begin() + static_cast<long>(start) + 2);
            return true;
        }
    }
    // Menos simples na frente (começo, depois de "(" ou de ×): tira
    if (start > 0 && m_tokens[start - 1].type == TokenType::Minus) {
        m_tokens.erase(begin + static_cast<long>(start) - 1);
        return true;
    }
    // Sozinho no começo (ou logo depois de um parêntese): basta o menos na frente
    if (start == 0 || m_tokens[start - 1].type == TokenType::Open || m_tokens[start - 1].type == TokenType::Function) {
        m_tokens.insert(begin + static_cast<long>(start), {TokenType::Minus, "±", {}});
        return true;
    }
    m_tokens.insert(begin + static_cast<long>(start), {{TokenType::Open, "(", {}}, {TokenType::Minus, "±", {}}});
    m_tokens.push_back({TokenType::Close, ")", {}});
    return true;
}

bool Expression::backspace()
{
    if (m_tokens.empty())
        return false;
    Token &t = m_tokens.back();
    if (t.type == TokenType::Function && t.text == "root") {
        t = {TokenType::Number, std::to_string(t.index), {}};
        return true;
    }
    if (t.type == TokenType::Number && t.exact.empty() && t.text.size() > 1 && t.text.find('e') == std::string::npos)
        t.text.pop_back();
    else
        m_tokens.pop_back();
    return true;
}

bool Expression::value(const std::string &raw, const std::string &exact)
{
    Number check;
    if (full() || !parseNumber(raw, check) || (!exact.empty() && !parseNumber(exact, check)))
        return false;
    // Colar em cima de um número que estava sendo digitado troca o número
    if (!m_tokens.empty() && m_tokens.back().type == TokenType::Number)
        m_tokens.pop_back();
    multiplyIfNeeded();
    const bool negative = raw[0] == '-';
    const bool wrap = negative && !m_tokens.empty();
    if (wrap)
        m_tokens.push_back({TokenType::Open, "(", {}});
    if (negative)
        m_tokens.push_back({TokenType::Minus, "±", {}});
    Token t{TokenType::Number, negative ? raw.substr(1) : raw, negative && !exact.empty() ? exact.substr(1) : exact};
    // Um resultado que cabe na tela inteiro vira um número comum, que dá para continuar editando
    Number shown;
    if (!t.exact.empty() && parseNumber(t.text, shown) && parseNumber(t.exact, check) && shown == check)
        t.exact.clear();
    m_tokens.push_back(t);
    if (wrap)
        m_tokens.push_back({TokenType::Close, ")", {}});
    return true;
}

bool Expression::paste(const std::string &text, const NumberFormat &f)
{
    if (text.size() > 2000)
        return false;
    // Um número sozinho, com milhares ou não
    const std::string single = readNumber(text, f);
    if (!single.empty())
        return value(single);

    // Nomes mais longos primeiro ("log2" antes de "log")
    static const std::vector<std::pair<std::string, std::string>> functions = {
        {"sin⁻¹", "asin"}, {"cos⁻¹", "acos"}, {"tan⁻¹", "atan"}, {"asin", "asin"}, {"acos", "acos"}, {"atan", "atan"},
        {"sin", "sin"}, {"sen", "sin"}, {"cos", "cos"}, {"tan", "tan"}, {"log₂", "log2"}, {"log2", "log2"},
        {"log", "log"}, {"ln", "ln"}, {"sqrt", "sqrt"}, {"cbrt", "cbrt"}, {"³√", "cbrt"}, {"√", "sqrt"}};
    static const std::vector<std::pair<std::string, char>> operators = {
        {"+", '+'}, {"-", '-'}, {"−", '-'}, {"–", '-'}, {"*", '*'}, {"×", '*'}, {"·", '*'}, {"/", '/'}, {"÷", '/'}, {"^", '^'}};

    Expression work = *this;
    size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        if (std::isspace(static_cast<unsigned char>(c))) { ++i; continue; }
        if (startsWith(text, i, "\u00A0")) { i += 2; continue; }
        if (startsWith(text, i, "\u202F")) { i += 3; continue; }
        if (c == '=' && text.find_first_not_of(" \t\r\n", i + 1) == std::string::npos)
            break;
        if (isDigit(c) || ((c == '.' || c == ',') && i + 1 < text.size() && isDigit(text[i + 1]))) {
            size_t j = i;
            while (j < text.size() && (isDigit(text[j]) || text[j] == '.' || text[j] == ','))
                ++j;
            if (j < text.size() && (text[j] == 'e' || text[j] == 'E')) {
                size_t k = j + 1;
                if (k < text.size() && (text[k] == '-' || text[k] == '+'))
                    ++k;
                if (k < text.size() && isDigit(text[k])) {
                    while (k < text.size() && isDigit(text[k]))
                        ++k;
                    j = k;
                }
            }
            const std::string raw = readNumber(text.substr(i, j - i), f);
            // Dois números seguidos ("12 34") não formam uma conta
            if (raw.empty() || work.endsWithOperand() || !work.value(raw))
                return false;
            i = j;
            continue;
        }
        bool matched = false;
        for (const auto &[label, name] : functions) {
            if (!startsWith(text, i, label))
                continue;
            size_t j = i + label.size();
            while (j < text.size() && std::isspace(static_cast<unsigned char>(text[j])))
                ++j;
            if (j >= text.size() || text[j] != '(' || !work.function(name))
                return false;
            i = j + 1;
            matched = true;
            break;
        }
        if (matched)
            continue;
        for (const auto &[label, o] : operators) {
            if (!startsWith(text, i, label))
                continue;
            // Colar não "conserta" operadores repetidos como o teclado faz
            if (o != '-' && !work.endsWithOperand())
                return false;
            if (o == '-' && !work.endsWithOperand() && !work.m_tokens.empty()
                && (work.m_tokens.back().type == TokenType::Minus || work.m_tokens.back().type == TokenType::Operator)
                && (work.m_tokens.back().text == "-" || work.m_tokens.back().text == "+"))
                return false;
            if (!work.op(o))
                return false;
            i += label.size();
            matched = true;
            break;
        }
        if (matched)
            continue;
        bool ok = false;
        size_t used = 1;
        if (c == '(') ok = work.open();
        else if (c == ')') ok = work.close();
        else if (c == '%' || c == '!') ok = work.postfix(std::string(1, c));
        else if (startsWith(text, i, "²")) { ok = work.postfix("2"); used = std::string("²").size(); }
        else if (startsWith(text, i, "π")) { ok = work.constant("pi"); used = std::string("π").size(); }
        else if (startsWith(text, i, "pi")) { ok = work.constant("pi"); used = 2; }
        else if (c == 'e') ok = work.constant("e");
        if (!ok)
            return false;
        i += used;
    }
    if (work.m_tokens.size() == m_tokens.size())
        return false;
    m_tokens = work.m_tokens;
    return true;
}

// ---------- Leitura ----------

int Expression::openParens() const
{
    int n = 0;
    for (const Token &t : m_tokens) {
        if (t.type == TokenType::Open || t.type == TokenType::Function)
            ++n;
        else if (t.type == TokenType::Close)
            --n;
    }
    return n;
}

Tokens Expression::complete() const
{
    Tokens t = m_tokens;
    while (!t.empty() && (t.back().type == TokenType::Operator || t.back().type == TokenType::Minus
                          || t.back().type == TokenType::Open || t.back().type == TokenType::Function))
        t.pop_back();
    return t;
}

bool Expression::usesAngles() const
{
    return std::any_of(m_tokens.begin(), m_tokens.end(), [](const Token &t) {
        return t.type == TokenType::Function
            && (t.text == "sin" || t.text == "cos" || t.text == "tan" || t.text == "asin" || t.text == "acos" || t.text == "atan");
    });
}

std::string Expression::text(const NumberFormat &f, bool closed) const
{
    std::string s;
    for (const Token &t : m_tokens) {
        switch (t.type) {
        case TokenType::Number: {
            const bool scientific = t.text.find('e') != std::string::npos;
            const bool wrap = scientific && m_tokens.size() > 1;
            s += (wrap ? "(" : "") + formatNumber(t.text, f) + (wrap ? ")" : "");
            break;
        }
        case TokenType::Operator:
            if (t.text == "^") s += "^";
            else s += t.text == "+" ? " + " : t.text == "-" ? " − " : t.text == "*" ? " × " : " ÷ ";
            break;
        case TokenType::Minus: s += "−"; break;
        case TokenType::Open: s += "("; break;
        case TokenType::Close: s += ")"; break;
        case TokenType::Function: s += functionLabel(t) + "("; break;
        case TokenType::Constant: s += t.text == "pi" ? "π" : "e"; break;
        case TokenType::Postfix: s += t.text == "2" ? "²" : t.text; break;
        }
    }
    if (closed)
        s += std::string(static_cast<size_t>(std::max(0, openParens())), ')');
    while (!s.empty() && s.back() == ' ')
        s.pop_back();
    return s;
}

}   // namespace pcalc
