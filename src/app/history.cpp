// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#include "app/history.h"

#include "app/formatting.h"
#include "app/settings.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
History *g_instance = nullptr;

QString defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + QStringLiteral("/pcalc/history.json");
}
}   // namespace

History::History(const QString &file, QObject *parent)
    : QAbstractListModel(parent)
    , m_path(file)
{
    if (!g_instance)
        g_instance = this;
}

History *History::instance()
{
    if (!g_instance)
        g_instance = new History(defaultPath());
    return g_instance;
}

History *History::create(QQmlEngine *, QJSEngine *)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

// O arquivo só é lido quando o histórico é usado: não pesa na abertura
void History::load() const
{
    if (!m_loaded)
        read();
}

void History::read() const
{
    m_loaded = true;
    m_entries.clear();
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 4 * 1024 * 1024)
        return;
    const QJsonArray list = QJsonDocument::fromJson(f.readAll()).object().value(QLatin1String("entries")).toArray();
    for (const QJsonValue &v : list) {
        const QJsonObject o = v.toObject();
        Entry e{o.value(QLatin1String("expression")).toString(), o.value(QLatin1String("result")).toString(),
                o.value(QLatin1String("exact")).toString()};
        // Arquivo mexido ou estragado: aproveita só o que ainda é número
        pcalc::Number n;
        if (e.expression.isEmpty() || !pcalc::parseNumber(e.result.toStdString(), n)
            || !pcalc::parseNumber(e.exact.toStdString(), n))
            continue;
        m_entries.append(e);
        if (m_entries.size() >= kLimit)
            break;
    }
}

bool History::save() const
{
    if (!QDir().mkpath(QFileInfo(m_path).absolutePath()))
        return false;
    QJsonArray list;
    for (const Entry &e : m_entries)
        list.append(QJsonObject{{QStringLiteral("expression"), e.expression}, {QStringLiteral("result"), e.result},
                                {QStringLiteral("exact"), e.exact}});
    QSaveFile f(m_path);    // grava ao lado e troca: nunca deixa o arquivo pela metade
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    f.write(QJsonDocument(QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("entries"), list}}).toJson(QJsonDocument::Compact));
    return f.commit();
}

int History::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant History::data(const QModelIndex &index, int role) const
{
    const Entry *e = at(index.row());
    if (!e)
        return {};
    if (role == ExpressionRole)
        return e->expression;
    if (role == ResultRole)
        return QString::fromStdString(pcalc::formatNumber(e->result.toStdString(), numberFormat()));
    return {};
}

QHash<int, QByteArray> History::roleNames() const
{
    return {{ExpressionRole, "expression"}, {ResultRole, "result"}};
}

const History::Entry *History::at(int row) const
{
    load();
    return row >= 0 && row < m_entries.size() ? &m_entries.at(row) : nullptr;
}

void History::add(const Entry &e)
{
    if (!Settings::instance()->keepHistory())
        return;
    beginResetModel();
    read();
    if (m_entries.isEmpty() || m_entries.constFirst().expression != e.expression || m_entries.constFirst().exact != e.exact)
        m_entries.prepend(e);
    while (m_entries.size() > kLimit)
        m_entries.removeLast();
    save();
    endResetModel();
    emit countChanged();
}

void History::clear()
{
    beginResetModel();
    m_entries.clear();
    m_loaded = true;
    QFile::remove(m_path);
    endResetModel();
    emit countChanged();
}

void History::refresh()
{
    beginResetModel();
    read();
    endResetModel();
    emit countChanged();
}

void History::copy(int row) const
{
    if (const Entry *e = at(row))
        QGuiApplication::clipboard()->setText(QString::fromStdString(pcalc::formatPlain(e->result.toStdString(), numberFormat())));
}
