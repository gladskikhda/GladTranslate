#pragma once

#include <QObject>

class QTranslator;

namespace gladtranslate {

class SettingsStore;

class I18n : public QObject
{
    Q_OBJECT

public:
    explicit I18n(const SettingsStore &settings, QObject *parent = nullptr);

    Q_INVOKABLE void setLanguage(const QString &language);

    void applyInitial();

    static QString resolve(const QString &requested);

signals:
    void languageApplied();
    void catalogMissing();

private:
    void install(const QString &language);

    const SettingsStore &m_settings;
    QTranslator *m_appTranslator = nullptr;
    QTranslator *m_moduleTranslator = nullptr;
    QTranslator *m_uiTranslator = nullptr;
    QTranslator *m_qtTranslator = nullptr;
};

}  // namespace gladtranslate
