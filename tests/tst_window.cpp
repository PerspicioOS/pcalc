// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QClipboard>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include "app/calculator.h"
#include "app/converter.h"
#include "app/formatting.h"
#include "app/history.h"
#include "app/settings.h"
#include "ui/iconprovider.h"

Q_IMPORT_QML_PLUGIN(PCalcPlugin)

// Abre a janela de verdade (com a Perspicio UI instalada) e usa teclado e mouse nela.
class TestWindow : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QQmlApplicationEngine *m_engine = nullptr;
    QQuickWindow *m_win = nullptr;
    Calculator *m_calc = nullptr;

    static QString f(const char *raw) { return QString::fromStdString(pcalc::formatNumber(raw, numberFormat())); }

    QQuickItem *findKey(const QString &action, QQuickItem *from = nullptr) const
    {
        for (QQuickItem *i : (from ? from : m_win->contentItem())->childItems()) {
            if (i->isVisible() && i->property("action").toString() == action && i->property("kind").isValid())
                return i;
            if (QQuickItem *k = findKey(action, i))
                return k;
        }
        return nullptr;
    }
    void click(const QString &action)
    {
        QQuickItem *k = findKey(action);
        QVERIFY2(k, qPrintable(action));
        QTest::mouseClick(m_win, Qt::LeftButton, {}, k->mapToScene(QPointF(k->width() / 2, k->height() / 2)).toPoint());
    }
    void type(const QString &text)
    {
        for (QChar c : text)
            QTest::keyClick(m_win, c.toLatin1());
    }
    void mode(const char *m)
    {
        Settings::instance()->setMode(QString::fromLatin1(m));
        QCoreApplication::processEvents();
        QTest::qWait(30);
    }

private slots:
    void initTestCase()
    {
        QQuickStyle::setStyle(QStringLiteral("Basic"));
        new Settings(m_dir.filePath(QStringLiteral("PCalc.conf")), this);
        new History(m_dir.filePath(QStringLiteral("history.json")), this);
        m_engine = new QQmlApplicationEngine(this);
        connect(m_engine, &QQmlEngine::warnings, this, [](const QList<QQmlError> &list) {
            for (const QQmlError &e : list)     // só os nossos; avisos de outros módulos não contam
                if (e.url().toString().contains(QLatin1String("/PCalc/")))
                    QFAIL(qPrintable(e.toString()));
        });
        m_engine->addImageProvider(QStringLiteral("pcalc"), new IconProvider);
        m_engine->loadFromModule("PCalc", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        m_win = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
        QVERIFY(m_win);
        m_win->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(m_win));
        m_calc = m_engine->singletonInstance<Calculator *>("PCalc", "Calculator");
        QVERIFY(m_calc);
    }
    void init()
    {
        mode("basic");
        m_calc->press(QStringLiteral("clear"));
    }

    void modesAndSizes()
    {
        QCOMPARE(m_win->size(), QSize(380, 520));
        QVERIFY(!findKey(QStringLiteral("sin")));
        type(QStringLiteral("12+3"));
        mode("scientific");
        QCOMPARE(m_win->size(), QSize(680, 520));
        QVERIFY(findKey(QStringLiteral("sin")));
        QCOMPARE(m_calc->expression(), QStringLiteral("12 + 3"));   // a conta continua
        mode("converter");
        QCOMPARE(m_win->size(), QSize(380, 580));
        QVERIFY(!findKey(QStringLiteral("=")));
        m_win->resize(700, 700);
        mode("basic");
        QCOMPARE(m_win->size(), QSize(380, 520));
        // Também pelos atalhos
        QTest::keyClick(m_win, Qt::Key_2, Qt::ControlModifier);
        QTRY_COMPARE(m_win->width(), 680);
        QTest::keyClick(m_win, Qt::Key_1, Qt::ControlModifier);
        QTRY_COMPARE(m_win->width(), 380);
    }

    void keyboard()
    {
        type(QStringLiteral("1234.5*2"));
        QTest::keyClick(m_win, Qt::Key_Return);
        QCOMPARE(m_calc->result(), f("2469"));
        QTest::keyClick(m_win, Qt::Key_Escape);
        QCOMPARE(m_calc->expression(), QStringLiteral("0"));
        // Vírgula também é decimal; Enter do teclado numérico; Backspace; Delete
        type(QStringLiteral("0,1+0,29"));
        QTest::keyClick(m_win, Qt::Key_Backspace);
        QTest::keyClick(m_win, Qt::Key_Enter, Qt::KeypadModifier);
        QCOMPARE(m_calc->result(), f("0.3"));
        QTest::keyClick(m_win, Qt::Key_Delete);
        QCOMPARE(m_calc->expression(), QStringLiteral("0"));
        for (int k : {Qt::Key_8, Qt::Key_Slash, Qt::Key_4, Qt::Key_Minus, Qt::Key_1})
            QTest::keyClick(m_win, Qt::Key(k), Qt::KeypadModifier);
        QCOMPARE(m_calc->result(), QStringLiteral("1"));
        // Letras não fazem nada no modo básico
        QTest::keyClick(m_win, Qt::Key_Escape);
        type(QStringLiteral("9s"));
        QCOMPARE(m_calc->expression(), QStringLiteral("9"));
    }

    void scientificKeyboard()
    {
        mode("scientific");
        type(QStringLiteral("(2+3)^2-5!"));
        QTest::keyClick(m_win, Qt::Key_Equal);
        QCOMPARE(m_calc->result(), f("-95"));
        QTest::keyClick(m_win, Qt::Key_Escape);
        type(QStringLiteral("s30"));
        QTest::keyClick(m_win, Qt::Key_Return);
        QCOMPARE(m_calc->result(), f("0.5"));
        // ^ como tecla morta (teclados em português)
        QTest::keyClick(m_win, Qt::Key_Escape);
        type(QStringLiteral("2"));
        QKeyEvent dead(QEvent::KeyPress, Qt::Key_Dead_Circumflex, Qt::NoModifier);
        QCoreApplication::sendEvent(m_win, &dead);
        type(QStringLiteral("8"));
        QCOMPARE(m_calc->result(), QStringLiteral("256"));
    }

    void mouse()
    {
        for (const char *k : {"7", "*", "6", "="}) click(QString::fromLatin1(k));
        QCOMPARE(m_calc->result(), QStringLiteral("42"));
        click(QStringLiteral("neg"));
        QCOMPARE(m_calc->expression(), f("-42"));
        // Depois de clicar numa tecla, Enter continua sendo =
        click(QStringLiteral("+"));
        type(QStringLiteral("2"));
        QTest::keyClick(m_win, Qt::Key_Return);
        QCOMPARE(m_calc->result(), f("-40"));
        // Todas as teclas de todos os modos respondem sem erro
        mode("scientific");
        click(QStringLiteral("clear"));
        for (const char *k : {"sqrt", "1", "6", ")", "+", "log2", "8", ")", "+", "4", "nroot", "1", "6", ")", "+", "5", "!", "+", "3", "sq", "="})
            click(QString::fromLatin1(k));
        QCOMPARE(m_calc->result(), QStringLiteral("138"));
        for (const char *k : {"(", "sin", "cos", "tan", "asin", "acos", "atan", "ln", "log", "cbrt", "pi", "e", "exp", "^", "%", "back"})
            click(QString::fromLatin1(k));
    }

    void copyAndPaste()
    {
        type(QStringLiteral("6*7"));
        QTest::keyClick(m_win, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("42"));
        QTest::keyClick(m_win, Qt::Key_Escape);
        QTest::keyClick(m_win, Qt::Key_V, Qt::ControlModifier);
        QCOMPARE(m_calc->expression(), QStringLiteral("42"));
    }

    void converterKeyboard()
    {
        mode("converter");
        Converter *conv = nullptr;
        const auto all = m_win->findChildren<Converter *>();
        for (Converter *c : all) conv = c;
        if (!conv) {    // o objeto fica na árvore visual
            std::function<void(QQuickItem *)> walk = [&](QQuickItem *i) {
                if (Converter *c = i->findChild<Converter *>()) conv = c;
                for (QQuickItem *k : i->childItems()) walk(k);
            };
            walk(m_win->contentItem());
        }
        QVERIFY(conv);
        QTest::keyClick(m_win, Qt::Key_Escape);
        type(QStringLiteral("2,5"));
        QCOMPARE(conv->input(), f("2.5"));
        click(QStringLiteral("swap"));
        QCOMPARE(conv->from(), QStringLiteral("ft"));
        QCOMPARE(conv->output(), f("0.762"));
    }

    void historyDialog()
    {
        type(QStringLiteral("20+3"));
        QTest::keyClick(m_win, Qt::Key_Return);
        QTest::keyClick(m_win, Qt::Key_Escape);
        QTest::keyClick(m_win, Qt::Key_H, Qt::ControlModifier);
        QTRY_VERIFY(m_win->property("historyOpen").toBool());
        QTest::qWait(250);
        // Com o histórico aberto, as teclas da calculadora não recebem nada
        type(QStringLiteral("5"));
        QCOMPARE(m_calc->expression(), QStringLiteral("0"));
        QTest::keyClick(m_win, Qt::Key_Return);     // usa a conta selecionada (a mais nova)
        QTRY_VERIFY(!m_win->property("historyOpen").toBool());
        QCOMPARE(m_calc->expression(), QStringLiteral("23"));
        type(QStringLiteral("+1"));                 // o teclado volta para a calculadora
        QCOMPARE(m_calc->result(), QStringLiteral("24"));
    }

    void cleanupTestCase() { delete m_engine; }
};

QTEST_MAIN(TestWindow)
#include "tst_window.moc"
