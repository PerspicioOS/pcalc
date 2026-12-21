// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QSettings>

// Preferências em ~/.config/Perspicio/PCalc.conf ($XDG_CONFIG_HOME respeitado).
class Settings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed)          // system, light, dark
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed)             // basic, scientific, converter
    Q_PROPERTY(QString angleUnit READ angleUnit WRITE setAngleUnit NOTIFY changed)   // degrees, radians
    Q_PROPERTY(bool grouping READ grouping WRITE setGrouping NOTIFY changed)
    Q_PROPERTY(bool keepHistory READ keepHistory WRITE setKeepHistory NOTIFY changed)

public:
    // Sem construtor padrão: com ele, o QML criaria outra instância em vez de usar create()
    explicit Settings(const QString &file, QObject *parent = nullptr);
    static Settings *instance();
    static Settings *create(QQmlEngine *, QJSEngine *);

    QString theme() const { return choice("view/theme", {"system", "light", "dark"}); }
    void setTheme(const QString &v) { set("view/theme", v); }
    QString mode() const { return choice("view/mode", {"basic", "scientific", "converter"}); }
    void setMode(const QString &v) { set("view/mode", v); }
    QString angleUnit() const { return choice("calc/angleUnit", {"degrees", "radians"}); }
    void setAngleUnit(const QString &v) { set("calc/angleUnit", v); }
    bool grouping() const { return m_s.value(QStringLiteral("view/grouping"), true).toBool(); }
    void setGrouping(bool v) { set("view/grouping", v); }
    bool keepHistory() const { return m_s.value(QStringLiteral("history/keep"), true).toBool(); }
    void setKeepHistory(bool v) { set("history/keep", v); }

signals:
    void changed();

private:
    // Valor guardado, se for um dos conhecidos; senão, o primeiro da lista (o padrão)
    QString choice(const char *key, std::initializer_list<const char *> known) const;
    void set(const char *key, const QVariant &value);

    QSettings m_s;
};
