#pragma once

#include <QAbstractListModel>
#include <QList>

#include "core/RequestProfile.h"

namespace gladtranslate {

class RequestParametersModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles : int {
        NameRole = Qt::UserRole + 1,
        ValueTextRole,
        KindRole,
        OrderRole,
        DescriptionRole,
        ChoicesRole,
        ChoiceIndexRole,
    };

    explicit RequestParametersModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    const QList<RequestParameter> &parameters() const { return m_parameters; }

    void resetFrom(const QList<RequestParameter> &parameters);
    bool setValue(int row, const QString &text);

signals:
    void countChanged();

private:
    QList<RequestParameter> m_parameters;
};

}  // namespace gladtranslate
