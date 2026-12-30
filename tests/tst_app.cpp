// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QClipboard>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QTest>

#include "app/calculator.h"
#include "app/converter.h"
#include "app/formatting.h"
#include "app/history.h"
#include "app/settings.h"

// Os números aparecem no formato regional de quem roda o teste; os testes comparam com ele.
class TestApp : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString historyPath() const { return m_dir.filePath(QStringLiteral("estado/pcalc/history.json")); }
    static QString f(const char *raw) { return QString::fromStdString(pcalc::formatNumber(raw, numberFormat())); }
    static void keys(Calculator &c, const QString &list)
    {
        for (const QString &k : list.split(QLatin1Char(' ')))
            c.press(k);
    }
    static QString clip() { return QGuiApplication::clipboard()->text(); }

private slots:
    void initTestCase()
    {
        new Settings(m_dir.filePath(QStringLiteral("PCalc.conf")), this);
        new History(historyPath(), this);
    }
    void init()
    {
        Settings::instance()->setAngleUnit(QStringLiteral("degrees"));
        Settings::instance()->setGrouping(true);
        Settings::instance()->setKeepHistory(true);
        History::instance()->clear();
    }

    void typing()
    {
        Calculator c;
        QCOMPARE(c.expression(), QStringLiteral("0"));
        QCOMPARE(c.result(), QString());
        keys(c, QStringLiteral("1 2 3 4 . 5"));
        QCOMPARE(c.expression(), f("1234.5"));
        QCOMPARE(c.result(), QString());        // número sozinho: sem prévia repetida
        keys(c, QStringLiteral("* 2"));
        QCOMPARE(c.result(), f("2469"));        // prévia
        QVERIFY(!c.finished());
        c.press(QStringLiteral("="));
        QVERIFY(c.finished());
        QCOMPARE(c.result(), f("2469"));
    }

    void continuesWithAllDigits()
    {
        Calculator c;
        keys(c, QStringLiteral("1 / 3 = * 3 ="));
        QCOMPARE(c.result(), QStringLiteral("1"));
        keys(c, QStringLiteral("clear 2 sqrt"));
        keys(c, QStringLiteral("clear sqrt 2 = sq ="));
        QCOMPARE(c.result(), QStringLiteral("2"));
        // Digitar um número depois do = começa outra conta
        c.press(QStringLiteral("7"));
        QCOMPARE(c.expression(), QStringLiteral("7"));
        // Resultado negativo ao quadrado é positivo
        keys(c, QStringLiteral("clear 2 - 7 = sq ="));
        QCOMPARE(c.result(), QStringLiteral("25"));
        // Operador com a tela vazia parte do zero
        keys(c, QStringLiteral("clear + 5 ="));
        QCOMPARE(c.result(), QStringLiteral("5"));
    }

    void backspaceReturnsToEditing()
    {
        Calculator c;
        keys(c, QStringLiteral("1 2 + 3 4 = back"));
        QVERIFY(!c.finished());
        QCOMPARE(c.expression(), QStringLiteral("12 + 34"));
        c.press(QStringLiteral("back"));
        QCOMPARE(c.expression(), QStringLiteral("12 + 3"));
        keys(c, QStringLiteral("clear"));
        QCOMPARE(c.expression(), QStringLiteral("0"));
    }

    void errorsAreShownAndRecoverable()
    {
        Calculator c;
        keys(c, QStringLiteral("5 / 0"));
        QCOMPARE(c.error(), QString());         // só reclama no =
        c.press(QStringLiteral("="));
        QVERIFY(!c.error().isEmpty());
        QCOMPARE(History::instance()->count(), 0);
        QVERIFY(!c.copy());
        keys(c, QStringLiteral("back 2 ="));
        QCOMPARE(c.error(), QString());
        QCOMPARE(c.result(), f("2.5"));
    }

    void angleUnit()
    {
        Calculator c;
        keys(c, QStringLiteral("sin 3 0 ="));
        QCOMPARE(c.result(), f("0.5"));
        Settings::instance()->setAngleUnit(QStringLiteral("radians"));
        QCOMPARE(c.result(), f("-0.9880316240928618"));
        QVERIFY(c.finished());
    }

    void clipboard()
    {
        Calculator c;
        keys(c, QStringLiteral("1 2 3 4 * 1 0 . 5 ="));
        QVERIFY(c.copy());
        QCOMPARE(clip(), QStringLiteral("12957"));
        keys(c, QStringLiteral("clear 7 / 2"));
        QVERIFY(c.copy());
        QCOMPARE(clip(), QString::fromStdString(pcalc::formatPlain("3.5", numberFormat())));
        // O que foi copiado cola de volta igual
        keys(c, QStringLiteral("clear 2 *"));
        QVERIFY(c.paste());
        QCOMPARE(c.result(), QStringLiteral("7"));
        QGuiApplication::clipboard()->setText(QStringLiteral("(2+3)*4"));
        c.press(QStringLiteral("clear"));
        QVERIFY(c.paste());
        QCOMPARE(c.result(), QStringLiteral("20"));
        QGuiApplication::clipboard()->setText(QStringLiteral("olá"));
        QVERIFY(!c.paste());
        QCOMPARE(c.result(), QStringLiteral("20"));
    }

    // pcalc --expression, com as formas que o Scout envia
    void openExpression()
    {
        const int before = History::instance()->rowCount();
        const QList<std::pair<const char *, const char *>> cases = {
            {"15%*200", "30"}, {"2*(-3)", "-6"}, {"-(2+2)", "-4"}, {"2^(-2)", "0.25"}, {"sqrt(144)+1", "13"}, {"200+10%", "220"},
            {"1234.1250*2", "2468.25"}, {"12.5+3.5", "16"}};
        for (const auto &[text, result] : cases) {
            Calculator c;
            QVERIFY2(c.open(QString::fromLatin1(text)), text);
            QCOMPARE(c.result(), f(result));
        }
        Calculator c;
        QVERIFY(!c.open(QStringLiteral("$(ls)")));
        QCOMPARE(c.expression(), QStringLiteral("0"));
        QCOMPARE(History::instance()->rowCount(), before);
        // No conversor a conta não apareceria
        Settings::instance()->setMode(QStringLiteral("converter"));
        QVERIFY(c.open(QStringLiteral("2+2")));
        QCOMPARE(Settings::instance()->mode(), QStringLiteral("basic"));
    }

    void history()
    {
        History *h = History::instance();
        Calculator c;
        keys(c, QStringLiteral("1 / 3 ="));
        keys(c, QStringLiteral("clear 2 + 2 ="));
        keys(c, QStringLiteral("clear 2 + 2 ="));   // igual à anterior: não repete
        keys(c, QStringLiteral("clear 9 ="));       // número sozinho não é conta
        QCOMPARE(h->count(), 2);
        QCOMPARE(h->data(h->index(0), History::ExpressionRole).toString(), QStringLiteral("2 + 2"));
        QCOMPARE(h->data(h->index(0), History::ResultRole).toString(), QStringLiteral("4"));
        h->copy(0);
        QCOMPARE(clip(), QStringLiteral("4"));
        // Reutilizar mantém todos os dígitos
        c.press(QStringLiteral("clear"));
        c.useHistory(1);
        keys(c, QStringLiteral("* 3 ="));
        QCOMPARE(c.result(), QStringLiteral("1"));

        // Está em disco, só para o dono, e outra instância lê igual
        QVERIFY(QFile::exists(historyPath()));
        QCOMPARE(int(QFile::permissions(historyPath()) & (QFileDevice::ReadGroup | QFileDevice::ReadOther)), 0);
        History other(historyPath());
        QCOMPARE(other.count(), 3);

        for (int i = 0; i < History::kLimit + 20; ++i)
            h->add({QStringLiteral("%1 + 0").arg(i), QString::number(i), QString::number(i)});
        QCOMPARE(h->count(), History::kLimit);
        h->clear();
        QCOMPARE(h->count(), 0);
        QVERIFY(!QFile::exists(historyPath()));

        Settings::instance()->setKeepHistory(false);
        keys(c, QStringLiteral("clear 1 + 1 ="));
        QCOMPARE(h->count(), 0);
        QVERIFY(!QFile::exists(historyPath()));
    }

    void damagedHistory()
    {
        const QString path = m_dir.filePath(QStringLiteral("ruim.json"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(R"({"entries":[{"expression":"1+1","result":"2","exact":"2"},{"expression":"x","result":"abc","exact":""},7]})");
        file.close();
        QCOMPARE(History(path).count(), 1);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("isto não é json");
        file.close();
        QCOMPARE(History(path).count(), 0);
    }

    void converter()
    {
        Converter c;
        QCOMPARE(c.categories().size(), 8);
        c.setFrom(QStringLiteral("km"));
        c.setTo(QStringLiteral("mi"));
        for (const char *k : {"clear", "1", "0", "0"}) c.press(QString::fromLatin1(k));
        QCOMPARE(c.input(), QStringLiteral("100"));
        QCOMPARE(c.output(), f("62.1371192237334"));
        c.press(QStringLiteral("swap"));
        QCOMPARE(c.output(), f("160.9344"));
        // Escolher a mesma unidade nos dois lados troca uma pela outra
        c.setFrom(QStringLiteral("km"));
        QCOMPARE(c.to(), QStringLiteral("mi"));
        QVERIFY(!c.press(QStringLiteral("neg")));

        c.setCategory(QStringLiteral("temperature"));
        for (const char *k : {"clear", "4", "0", "neg"}) c.press(QString::fromLatin1(k));
        QCOMPARE(c.output(), f("-40"));
        for (const char *k : {"0", "0"}) c.press(QString::fromLatin1(k));
        QVERIFY(!c.error().isEmpty());
        c.setCategory(QStringLiteral("mass"));      // negativo não faz sentido aqui
        QCOMPARE(c.input(), f("4000"));
        for (int i = 0; i < 9; ++i) c.press(QStringLiteral("back"));
        QCOMPARE(c.input(), QStringLiteral("0"));
        QGuiApplication::clipboard()->setText(QStringLiteral("12"));
        QVERIFY(c.paste());
        QCOMPARE(c.input(), QStringLiteral("12"));
    }

    void settings()
    {
        const QString path = m_dir.filePath(QStringLiteral("outra.conf"));
        {
            Settings s(path);
            QCOMPARE(s.mode(), QStringLiteral("basic"));
            QCOMPARE(s.theme(), QStringLiteral("system"));
            s.setMode(QStringLiteral("converter"));
            s.setGrouping(false);
        }
        Settings s(path);
        QCOMPARE(s.mode(), QStringLiteral("converter"));
        QVERIFY(!s.grouping());
        s.setMode(QStringLiteral("inexistente"));
        QCOMPARE(s.mode(), QStringLiteral("basic"));
    }
};

QTEST_MAIN(TestApp)
#include "tst_app.moc"
