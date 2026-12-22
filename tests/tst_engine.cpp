// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QTest>

#include "core/expression.h"
#include "core/units.h"
#include "reference.h"

using namespace pcalc;

namespace {

const NumberFormat kBr{",", ".", true};
const NumberFormat kUs{".", ",", true};

Result calc(const char *text, AngleUnit unit = AngleUnit::Degrees)
{
    Expression e;
    if (!e.paste(text, kBr)) {
        Result r;
        r.error = Error::Syntax;
        return r;
    }
    return evaluate(e.complete(), unit);
}

std::string shown(const Result &r) { return r.ok() ? toDisplayString(r.value) : "erro"; }

std::string conv(const char *category, const char *from, const char *to, const char *value)
{
    return shown(convert(category, from, to, Number(value)));
}

}   // namespace

class TestEngine : public QObject
{
    Q_OBJECT
private slots:
    void reference()
    {
        int n = 0;
        for (const Reference &ref : kReference) {
            const Result r = calc(ref.expression, ref.unit == 'r' ? AngleUnit::Radians : AngleUnit::Degrees);
            QVERIFY2(r.ok(), ref.expression);
            Number expected;
            QVERIFY2(parseNumber(QByteArray(ref.value).replace("e+", "e").toStdString(), expected), ref.value);
            const std::string got = toDisplayString(r.value);
            QVERIFY2(got == toDisplayString(expected), qPrintable(QStringLiteral("%1: %2, esperado %3").arg(
                QString::fromUtf8(ref.expression), QString::fromStdString(got), QString::fromUtf8(ref.value))));
            ++n;
        }
        qInfo("%d valores de referência conferidos", n);
    }

    void exact_data()
    {
        QTest::addColumn<QByteArray>("expression");
        QTest::addColumn<QByteArray>("result");
        const char *const rows[][2] = {
            {"0,1+0,2", "0.3"}, {"0,3−0,1×3", "0"}, {"1÷3×3", "1"}, {"2+3×4", "14"}, {"(2+3)×4", "20"},
            {"100−25−25", "50"}, {"100÷5÷2", "10"}, {"2^3^2", "512"}, {"−2^2", "-4"}, {"(−2)^2", "4"}, {"2^−2", "0.25"},
            {"−3²", "-9"}, {"(−3)²", "9"}, {"8×−2", "-16"}, {"0^0", "1"}, {"(−8)^3", "-512"}, {"(−1)^1000001", "-1"},
            // Porcentagem
            {"200+10%", "220"}, {"200−10%", "180"}, {"200×10%", "20"}, {"50%", "0.5"}, {"200+10%+10%", "242"},
            {"200÷10%", "2000"}, {"200+10%×2", "200.2"}, {"200+2^10%", "201.0717734625363"},
            // Raízes, logaritmos e fatorial exatos
            {"√(144)", "12"}, {"√(2)²−2", "0"}, {"³√(27)", "3"}, {"³√(−27)", "-3"}, {"log(1000)", "3"}, {"log₂(1024)", "10"},
            {"ln(e)", "1"}, {"ln(e^5)", "5"}, {"0!", "1"}, {"5!", "120"}, {"20!", "2.43290200817664e18"}, {"3!!", "720"}, {"(1÷3×9)!", "6"},
            // Ângulos conhecidos
            {"sin(30)", "0.5"}, {"cos(60)", "0.5"}, {"sin(180)", "0"}, {"cos(90)", "0"}, {"tan(45)", "1"}, {"tan(180)", "0"},
            {"sin(−30)", "-0.5"}, {"sin(390)", "0.5"}, {"sin(36000000030)", "0.5"}, {"sin⁻¹(0,5)", "30"}, {"cos⁻¹(−1)", "180"}, {"tan⁻¹(1)", "45"},
            // Grandes e pequenos
            {"9999999999999999+1", "1e16"}, {"999999999999999+1", "1000000000000000"}, {"1÷3", "0.3333333333333333"}, {"2÷3", "0.6666666666666667"},
            {"10^70+1−10^70", "1"}, {"0,0000001", "0.0000001"}, {"0,00000001÷2", "5e-9"}, {"2^100", "1.267650600228229e30"},
            // Parênteses que faltam no fim
            {"2×(3+4", "14"}, {"√(9", "3"},
        };
        for (const auto &r : rows)
            QTest::newRow(r[0]) << QByteArray(r[0]) << QByteArray(r[1]);
    }
    void exact()
    {
        QFETCH(QByteArray, expression);
        QFETCH(QByteArray, result);
        const Result r = calc(expression.constData());
        QCOMPARE(int(r.error), int(Error::None));
        QCOMPARE(QByteArray::fromStdString(toDisplayString(r.value)), result);
    }

    void radians()
    {
        QCOMPARE(shown(calc("sin(π)", AngleUnit::Radians)), "0");
        QCOMPARE(shown(calc("cos(π÷2)", AngleUnit::Radians)), "0");
        QCOMPARE(shown(calc("sin(π÷6)", AngleUnit::Radians)), "0.5");
        QCOMPARE(int(calc("tan(π÷2)", AngleUnit::Radians).error), int(Error::TangentUndefined));
    }

    void errors_data()
    {
        QTest::addColumn<QByteArray>("expression");
        QTest::addColumn<int>("error");
        const std::pair<const char *, Error> rows[] = {
            {"5÷0", Error::DivisionByZero}, {"1÷(2−2)", Error::DivisionByZero}, {"0^−1", Error::DivisionByZero}, {"1÷(0,3−0,1×3)", Error::DivisionByZero},
            {"√(−4)", Error::NegativeRoot}, {"ln(0)", Error::LogDomain}, {"log(−1)", Error::LogDomain},
            {"sin⁻¹(2)", Error::InverseTrigDomain}, {"cos⁻¹(−1,01)", Error::InverseTrigDomain}, {"tan(90)", Error::TangentUndefined}, {"tan(−270)", Error::TangentUndefined},
            {"2,5!", Error::FactorialDomain}, {"(−3)!", Error::FactorialDomain}, {"3249!", Error::Overflow}, {"99999999999!", Error::Overflow},
            {"(−8)^0,5", Error::PowerDomain}, {"10^10000", Error::Overflow}, {"9^9^9^9", Error::Overflow}, {"10^−10001", Error::Underflow},
            {"sin(10^60)", Error::AngleTooLarge},
        };
        for (const auto &[e, err] : rows)
            QTest::newRow(e) << QByteArray(e) << int(err);
    }
    void errors()
    {
        QFETCH(QByteArray, expression);
        QFETCH(int, error);
        QCOMPARE(int(calc(expression.constData()).error), error);
    }

    void editing()
    {
        Expression e;
        // Operadores não se acumulam; o menos vale como sinal depois de × e ÷
        for (char c : std::string("5+*")) c >= '0' && c <= '9' ? e.digit(c) : e.op(c);
        QCOMPARE(e.text(kBr), "5 ×");
        e.op('-');
        QCOMPARE(e.text(kBr), "5 × −");
        e.op('+');
        QCOMPARE(e.text(kBr), "5 +");
        // × implícito aparece na tela
        e.digit('2');
        e.constant("pi");
        QCOMPARE(e.text(kBr), "5 + 2 × π");
        QVERIFY(!e.close());
        e.clear();
        QVERIFY(!e.postfix("%"));
        QVERIFY(!e.op('*'));
        // Zeros à esquerda e vírgula
        e.digit('0'); e.digit('0'); e.digit('7'); e.decimalPoint();
        QVERIFY(!e.decimalPoint());
        e.digit('5');
        QCOMPARE(e.text(kBr), "7,5");
        // Apagar passa por tudo, até esvaziar
        e.op('+'); e.function("sin"); e.digit('3');
        QCOMPARE(e.text(kBr), "7,5 + sin(3");
        for (int i = 0; i < 6; ++i) QVERIFY(e.backspace());
        QVERIFY(e.empty());
        QVERIFY(!e.backspace());
    }

    void sign()
    {
        Expression e;
        e.digit('5'); e.negate();
        QCOMPARE(e.text(kBr), "−5");
        e.postfix("2");
        QCOMPARE(e.text(kBr), "(−5)²");
        QCOMPARE(shown(evaluate(e.tokens(), AngleUnit::Degrees)), "25");
        e.clear();
        e.digit('8'); e.op('-'); e.digit('3'); e.negate();
        QCOMPARE(e.text(kBr), "8 − (−3)");
        QCOMPARE(shown(evaluate(e.tokens(), AngleUnit::Degrees)), "11");
        e.negate();
        QCOMPARE(e.text(kBr), "8 − 3");
        e.clear();
        e.digit('2'); e.op('*'); e.function("sqrt"); e.digit('9'); e.close(); e.negate();
        QCOMPARE(e.text(kBr), "2 × (−√(9))");
        e.negate();
        QCOMPARE(e.text(kBr), "2 × √(9)");
    }

    void nthRoot()
    {
        Expression e;
        QVERIFY(!e.nthRoot());
        e.digit('4');
        QVERIFY(e.nthRoot());
        QCOMPARE(e.text(kBr), "⁴√(");
        e.digit('1'); e.digit('6');
        QCOMPARE(shown(evaluate(e.tokens(), AngleUnit::Degrees)), "2");
        e.backspace(); e.backspace(); e.backspace();
        QCOMPARE(e.text(kBr), "4");
        e.clear(); e.digit('5'); e.nthRoot(); e.op('-'); e.digit('3'); e.digit('2');
        QCOMPARE(shown(evaluate(e.tokens(), AngleUnit::Degrees)), "-2");
        e.clear(); e.digit('1');
        QVERIFY(!e.nthRoot());
    }

    void numbers()
    {
        QCOMPARE(formatNumber("1234567.89", kBr), "1.234.567,89");
        QCOMPARE(formatNumber("-1234.5", kUs), "−1,234.5");
        QCOMPARE(formatNumber("999", kBr), "999");
        QCOMPARE(formatNumber("1.5e-20", kBr), "1,5×10⁻²⁰");
        QCOMPARE(formatPlain("1234.5", kBr), "1234,5");
        QCOMPARE(readNumber("1.234,56", kBr), "1234.56");
        QCOMPARE(readNumber("1,234.56", kBr), "1234.56");
        QCOMPARE(readNumber("1.234", kBr), "1234");
        QCOMPARE(readNumber("1.234", kUs), "1.234");
        QCOMPARE(readNumber("3.14", kBr), "3.14");
        QCOMPARE(readNumber("0.125", kBr), "0.125");
        QCOMPARE(readNumber("1.234.567", kUs), "1234567");
        QCOMPARE(readNumber("1 234 567,8", kBr), "1234567.8");
        QCOMPARE(readNumber(" −42\n", kBr), "-42");
        QCOMPARE(readNumber("2,5e3", kBr), "2.5e3");
        for (const char *bad : {"", "abc", "1.23.4", "1,2,3", "12.34.567", "--1", "1e", "inf", "nan", "1e99999"})
            QVERIFY2(readNumber(bad, kBr).empty(), bad);
    }

    void pasteRejects()
    {
        for (const char *bad : {"2 3", "2+*3", "sin 3", "rm -rf", "2+)", "=", "5 & 3", "1..2", "abc+1"}) {
            Expression e;
            e.digit('9');
            e.op('+');
            QVERIFY2(!e.paste(bad, kBr), bad);
            QCOMPARE(e.text(kBr), "9 +");
        }
    }

    void limits()
    {
        Expression e;
        for (int i = 0; i < 5000; ++i) e.open();
        QVERIFY(e.tokens().size() <= 400);
        Tokens deep(900, Token{TokenType::Open, "(", {}});
        QCOMPARE(int(evaluate(deep, AngleUnit::Degrees).error), int(Error::TooComplex));
        e.clear();
        for (int i = 0; i < 100; ++i) e.digit('9');
        QCOMPARE(e.tokens()[0].text.size(), size_t(32));
    }

    // ---------- Conversões ----------
    void units()
    {
        QCOMPARE(conv("length", "mi", "km", "1"), "1.609344");
        QCOMPARE(conv("length", "in", "cm", "1"), "2.54");
        QCOMPARE(conv("length", "ft", "in", "1"), "12");
        QCOMPARE(conv("length", "yd", "ft", "1"), "3");
        QCOMPARE(conv("length", "nmi", "m", "1"), "1852");
        QCOMPARE(conv("length", "m", "ft", "1"), "3.280839895013123");
        QCOMPARE(conv("mass", "lb", "kg", "1"), "0.45359237");
        QCOMPARE(conv("mass", "lb", "oz", "1"), "16");
        QCOMPARE(conv("mass", "st", "lb", "1"), "14");
        QCOMPARE(conv("mass", "t", "g", "2.5"), "2500000");
        QCOMPARE(conv("area", "ha", "m2", "1"), "10000");
        QCOMPARE(conv("area", "mi2", "ac", "1"), "640");
        QCOMPARE(conv("area", "ft2", "in2", "1"), "144");
        QCOMPARE(conv("area", "ac", "yd2", "1"), "4840");
        QCOMPARE(conv("area", "km2", "ha", "1"), "100");
        QCOMPARE(conv("volume", "gal", "l", "1"), "3.785411784");
        QCOMPARE(conv("volume", "gal", "in3", "1"), "231");
        QCOMPARE(conv("volume", "gal", "floz", "1"), "128");
        QCOMPARE(conv("volume", "gal", "cup", "1"), "16");
        QCOMPARE(conv("volume", "gal", "pt", "1"), "8");
        QCOMPARE(conv("volume", "gal", "qt", "1"), "4");
        QCOMPARE(conv("volume", "ft3", "in3", "1"), "1728");
        QCOMPARE(conv("volume", "galuk", "l", "1"), "4.54609");
        QCOMPARE(conv("volume", "m3", "cm3", "1"), "1000000");
        QCOMPARE(conv("speed", "ms", "kmh", "10"), "36");
        QCOMPARE(conv("speed", "mph", "kmh", "60"), "96.56064");
        QCOMPARE(conv("speed", "kn", "kmh", "1"), "1.852");
        QCOMPARE(conv("time", "wk", "h", "1"), "168");
        QCOMPARE(conv("time", "y", "d", "1"), "365.2425");
        QCOMPARE(conv("time", "y", "mo", "1"), "12");
        QCOMPARE(conv("time", "h", "ms", "1"), "3600000");
        QCOMPARE(conv("data", "GB", "GiB", "1"), "0.9313225746154785");
        QCOMPARE(conv("data", "TiB", "GiB", "1"), "1024");
        QCOMPARE(conv("data", "MB", "bit", "1"), "8000000");
        QCOMPARE(conv("data", "PiB", "bit", "1"), "9007199254740992");
    }

    void temperature()
    {
        QCOMPARE(conv("temperature", "C", "F", "100"), "212");
        QCOMPARE(conv("temperature", "C", "F", "-40"), "-40");
        QCOMPARE(conv("temperature", "F", "C", "98.6"), "37");
        QCOMPARE(conv("temperature", "C", "K", "0"), "273.15");
        QCOMPARE(conv("temperature", "K", "F", "0"), "-459.67");
        QCOMPARE(conv("temperature", "F", "K", "-459.67"), "0");
        QCOMPARE(int(convert("temperature", "C", "F", Number("-273.16")).error), int(Error::BelowAbsoluteZero));
        QCOMPARE(int(convert("temperature", "K", "C", Number(-1)).error), int(Error::BelowAbsoluteZero));
    }

    // Ida e volta entre todos os pares de cada categoria devolve o mesmo número
    void roundTrip()
    {
        int n = 0;
        for (const UnitCategory &c : unitCategories())
            for (const Unit &a : c.units)
                for (const Unit &b : c.units) {
                    const Result r = convert(c.id, a.id, b.id, Number("123.456789"));
                    QVERIFY(r.ok());
                    QCOMPARE(shown(convert(c.id, b.id, a.id, r.value)), "123.456789");
                    ++n;
                }
        QCOMPARE(int(unitCategories().size()), 8);
        qInfo("%d pares de unidades conferidos", n);
    }
};

QTEST_GUILESS_MAIN(TestEngine)
#include "tst_engine.moc"
