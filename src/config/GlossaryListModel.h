#pragma once

#include <QAbstractListModel>
#include <QList>

#include "core/Glossary.h"

namespace gladtranslate {

class GlossaryListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles : int {
        IdRole = Qt::UserRole + 1,
        NameRole,
        EntryCountRole,
    };

    explicit GlossaryListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void resetFrom(const QList<Glossary> &glossaries);

    Q_INVOKABLE int rowOfId(const QString &id) const;

signals:
    void countChanged();

private:
    struct Item {
        QString id;
        QString name;
        int entryCount = 0;
    };

    QList<Item> m_items;
};

}  // namespace gladtranslate
