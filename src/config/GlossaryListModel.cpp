#include "config/GlossaryListModel.h"

namespace gladtranslate {

GlossaryListModel::GlossaryListModel(QObject *parent) : QAbstractListModel(parent) {}

int GlossaryListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant GlossaryListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case IdRole:
        return item.id;
    case NameRole:
        return item.name;
    case EntryCountRole:
        return item.entryCount;
    }
    return {};
}

QHash<int, QByteArray> GlossaryListModel::roleNames() const
{
    return {
        {IdRole, "glossaryId"},
        {NameRole, "name"},
        {EntryCountRole, "entryCount"},
    };
}

void GlossaryListModel::resetFrom(const QList<Glossary> &glossaries)
{
    const int previousCount = int(m_items.size());
    beginResetModel();
    m_items.clear();
    m_items.reserve(glossaries.size());
    for (const Glossary &glossary : glossaries) {
        m_items.append(Item{glossary.id, glossary.name, int(glossary.entries.size())});
    }
    endResetModel();
    if (m_items.size() != previousCount)
        emit countChanged();
}

int GlossaryListModel::rowOfId(const QString &id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id)
            return i;
    }
    return -1;
}

}  // namespace gladtranslate
