#pragma once

#include <QJsonValue>
#include <QList>
#include <QString>
#include <QVariant>

class QJsonArray;
class QJsonObject;

namespace gladtranslate {

enum class RequestValueKind {
    Number,
    Boolean,
    String,
    StringList,
};

struct RequestParameterChoice {
    QString label;
    QVariant value;

    bool operator==(const RequestParameterChoice &other) const { return label == other.label && value == other.value; }
    bool operator!=(const RequestParameterChoice &other) const { return !(*this == other); }
};

struct RequestParameter {
    QString name;
    int order = 0;
    RequestValueKind kind = RequestValueKind::Number;
    QVariant value;
    QString description;
    QList<RequestParameterChoice> choices;

    bool operator==(const RequestParameter &other) const;
    bool operator!=(const RequestParameter &other) const { return !(*this == other); }
};

struct RequestProfile {
    QString id;
    QList<RequestParameter> parameters;

    static RequestProfile fromJson(const QJsonObject &root, QString &error);
    QJsonObject toJson() const;
    static QList<RequestProfile> profilesFromJson(const QJsonObject &root, QString &error);
    static QList<RequestParameter> parseParameters(const QJsonArray &array, QString &error, const QString &what);

    static RequestProfile merge(const RequestProfile &defaults, const RequestProfile &user);

    bool operator==(const RequestProfile &other) const;
    bool operator!=(const RequestProfile &other) const { return !(*this == other); }

    void sortByOrder();
    static QJsonValue valueToJson(const QVariant &value);
    static bool valueFromJson(const QJsonValue &value, RequestValueKind &kind, QVariant &out);

    static QString valueToText(const QVariant &value);
    static bool textToValue(const QString &text, RequestValueKind kind, QVariant &out);
};

}  // namespace gladtranslate
