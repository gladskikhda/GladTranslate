#include "config/RequestProfileListModel.h"

namespace gladtranslate {

RequestProfileListModel::RequestProfileListModel(QObject *parent) : QAbstractListModel(parent) {}

int RequestProfileListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_ids.size());
}

QVariant RequestProfileListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid) || index.column() != 0)
        return {};
    switch (role) {
    case IdRole:
        return m_ids.at(index.row());
    case DisplayRole:
        return m_names.at(index.row());
    }
    return {};
}

QHash<int, QByteArray> RequestProfileListModel::roleNames() const
{
    static const QHash<int, QByteArray> roles = {
        {IdRole, "modelId"},
        {DisplayRole, "displayName"},
    };
    return roles;
}

void RequestProfileListModel::resetFrom(const QList<ModelProfiles::Profile> &profiles)
{
    beginResetModel();
    m_ids.clear();
    m_names.clear();
    for (const ModelProfiles::Profile &profile : profiles) {
        m_ids.append(profile.id);
        m_names.append(profile.title.isEmpty() ? profile.id : profile.title);
    }
    endResetModel();
}

int RequestProfileListModel::rowOfId(const QString &id) const
{
    return static_cast<int>(m_ids.indexOf(id));
}

}  // namespace gladtranslate
