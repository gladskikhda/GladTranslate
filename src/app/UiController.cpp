#include "app/UiController.h"

#include "app/I18n.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace gladtranslate {

UiController::Mode UiController::modeFromInt(int value)
{
    switch (value) {
    case Light:
        return Light;
    case Dark:
        return Dark;
    case System:
    default:
        return System;
    }
}

UiController::UiController(SettingsStore &settings, QObject *parent) : QObject(parent), m_settings(settings)
{
    m_mode = modeFromInt(m_settings.themeMode());

    if (QStyleHints *hints = QGuiApplication::styleHints())
        connect(hints, &QStyleHints::colorSchemeChanged, this, &UiController::darkChanged);
    connect(&m_settings, &SettingsStore::languageChanged, this, &UiController::languageChanged);
    connect(&m_settings, &SettingsStore::themeModeChanged, this, [this]() {
        const Mode next = modeFromInt(m_settings.themeMode());
        if (m_mode == next)
            return;
        m_mode = next;
        apply();
        emit modeChanged();
        emit darkChanged();
    });

    apply();
}

void UiController::setMode(Mode mode)
{
    if (m_mode == mode)
        return;

    m_mode = mode;
    apply();

    m_settings.setThemeMode(m_mode);

    emit modeChanged();
    emit darkChanged();
}

bool UiController::dark() const
{
    switch (m_mode) {
    case Light:
        return false;
    case Dark:
        return true;
    case System:
        break;
    }
    const QStyleHints *hints = QGuiApplication::styleHints();
    return hints && hints->colorScheme() == Qt::ColorScheme::Dark;
}

void UiController::apply() const
{
    if (QStyleHints *hints = QGuiApplication::styleHints()) {
        const auto scheme = m_mode == Light ? Qt::ColorScheme::Light : m_mode == Dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Unknown;
        hints->setColorScheme(scheme);
    }
}

QString UiController::language() const
{
    return I18n::resolve(m_settings.language());
}

}  // namespace gladtranslate
