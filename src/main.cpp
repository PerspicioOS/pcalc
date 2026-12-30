// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include <QCommandLineParser>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>

#include <time.h>

#include "app/calculator.h"
#include "ui/iconprovider.h"

Q_IMPORT_QML_PLUGIN(PCalcPlugin)

int main(int argc, char *argv[])
{
    QString expression;
    // 1) Linha de comando sem interface: "pcalc --help" e "pcalc --version" funcionam sem tela
    {
        QCoreApplication core(argc, argv);
        core.setApplicationName(QStringLiteral("pcalc"));
        core.setApplicationVersion(QStringLiteral(PCALC_VERSION));
        QCommandLineParser parser;
        parser.setApplicationDescription(QStringLiteral(
            "PCalc (Perspicio Calculator) - calculadora do Perspicio OS\n"
            "Modos básico, científico e conversor de unidades. Funciona sem internet."));
        const QCommandLineOption helpOption({QStringLiteral("h"), QStringLiteral("help")},
                                            QStringLiteral("Mostra esta ajuda e sai."));
        const QCommandLineOption versionOption({QStringLiteral("v"), QStringLiteral("version")},
                                               QStringLiteral("Mostra a versão e sai."));
        parser.addOption(helpOption);
        parser.addOption(versionOption);
        const QCommandLineOption expressionOption(QStringLiteral("expression"),
                                                  QStringLiteral("Abre com esta conta, sem gravar no histórico."),
                                                  QStringLiteral("conta"));
        parser.addOption(expressionOption);
        // Opções do próprio Qt (-platform etc.) já foram lidas; o resto precisa ser conhecido
        if (!parser.parse(core.arguments()) || !parser.positionalArguments().isEmpty()) {
            const QString what = parser.positionalArguments().isEmpty()
                ? parser.errorText()
                : QStringLiteral("argumento desconhecido: %1").arg(parser.positionalArguments().constFirst());
            QTextStream(stderr) << "pcalc: " << what << "\nUse pcalc --help para ver as opções.\n";
            return 2;
        }
        if (parser.isSet(helpOption)) {
            QTextStream(stdout) << parser.helpText();
            return 0;
        }
        if (parser.isSet(versionOption)) {
            QTextStream(stdout) << "pcalc " PCALC_VERSION "\n";
            return 0;
        }
        expression = parser.value(expressionOption);
    }

    // 2) Interface
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("PCalc"));
    app.setOrganizationName(QStringLiteral("Perspicio"));
    app.setApplicationDisplayName(QStringLiteral("PCalc"));
    app.setApplicationVersion(QStringLiteral(PCALC_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("pcalc"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("pcalc"), QIcon(QStringLiteral(":/pcalc/icons/pcalc.svg"))));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("pcalc"), new IconProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("PCalc", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    if (!expression.isEmpty()) {
        auto *calculator = engine.singletonInstance<Calculator *>("PCalc", "Calculator");
        if (!calculator || !calculator->open(expression))
            QTextStream(stderr) << "pcalc: conta não reconhecida: " << expression << "\n";
    }

    // Medição (docs/RELATORIO.md): com PCALC_BENCH=1, imprime quando o primeiro quadro apareceu
    // (relógio monotônico, em ms) e a memória do processo dois segundos depois, e sai.
    if (qEnvironmentVariableIsSet("PCALC_BENCH")) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QObject::connect(window, &QQuickWindow::frameSwapped, window, [] {
            timespec t{};
            clock_gettime(CLOCK_MONOTONIC, &t);
            QTextStream(stdout) << "FRAME " << (t.tv_sec * 1000 + t.tv_nsec / 1000000) << Qt::endl;
            QTimer::singleShot(2000, qApp, [] {
                QFile f(QStringLiteral("/proc/self/smaps_rollup"));
                if (f.open(QIODevice::ReadOnly))
                    for (const QByteArray &line : f.readAll().split('\n'))
                        if (line.startsWith("Rss:") || line.startsWith("Pss:") || line.startsWith("Private_"))
                            QTextStream(stdout) << line << '\n';
                QCoreApplication::quit();
            });
        }, Qt::SingleShotConnection);
    }
    return app.exec();
}
