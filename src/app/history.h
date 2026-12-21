// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Perspicio OS
#pragma once

#include <QAbstractListModel>
#include <QQmlEngine>

// Histórico local em ~/.local/state/pcalc/history.json ($XDG_STATE_HOME respeitado).
// Do mais novo para o mais antigo, no máximo 200 contas. Só o dono do arquivo consegue ler.
class History : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role { ExpressionRole = Qt::UserRole + 1, ResultRole };
    static constexpr int kLimit = 200;

    // Guardado em forma neutra; o texto é montado na hora, no formato regional de agora
    struct Entry {
        QString expression;
        QString result;     // cru, arredondado para a tela
        QString exact;      // cru, com todos os dígitos
    };

    // Sem construtor padrão: com ele, o QML criaria outra instância em vez de usar create()
    explicit History(const QString &file, QObject *parent = nullptr);
    static History *instance();
    static History *create(QQmlEngine *, QJSEngine *);

    int count() const { load(); return int(m_entries.size()); }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void add(const Entry &e);
    const Entry *at(int row) const;
    Q_INVOKABLE void clear();
    Q_INVOKABLE void refresh();     // outra janela da PCalc pode ter gravado contas novas
    Q_INVOKABLE void copy(int row) const;

signals:
    void countChanged();

private:
    void load() const;
    void read() const;
    bool save() const;

    QString m_path;
    mutable QList<Entry> m_entries;
    mutable bool m_loaded = false;
};
