#include "config/GlossaryListModel.h"

namespace gladtranslate {

GlossaryListModel::GlossaryListModel(QObject *parent) : QAbstractListModel(parent) {}

int GlossaryListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant GlossaryListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid) || index.column() != 0)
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
    static const QHash<int, QByteArray> roles = {
        {IdRole, "glossaryId"},
        {NameRole, "name"},
        {EntryCountRole, "entryCount"},
    };
    return roles;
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

void GlossaryListModel::appendGlossary(const Glossary &glossary)
{
    const int row = int(m_items.size());
    beginInsertRows(QModelIndex(), row, row);
    m_items.append(Item{glossary.id, glossary.name, int(glossary.entries.size())});
    endInsertRows();
    emit countChanged();
}

void GlossaryListModel::updateGlossary(int row, const Glossary &glossary)
{
    if (row < 0 || row >= m_items.size())
        return;
    Item &item = m_items[row];
    QList<int> changed;
    if (item.id != glossary.id) {
        item.id = glossary.id;
        changed.append(IdRole);
    }
    if (item.name != glossary.name) {
        item.name = glossary.name;
        changed.append(NameRole);
    }
    const int nextCount = int(glossary.entries.size());
    if (item.entryCount != nextCount) {
        item.entryCount = nextCount;
        changed.append(EntryCountRole);
    }
    if (!changed.isEmpty()) {
        const QModelIndex idx = index(row);
        emit dataChanged(idx, idx, changed);
    }
}

void GlossaryListModel::removeGlossaryAt(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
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
