#pragma once

#include "i18n/Texts.h"
#include "settings/ISettingsStore.h"

namespace stools::i18n
{

/// The UI language the user chose, kept in the settings for all instances; the system language until they
/// choose one (F-TU-10).
class LanguageSetting
{
public:
    LanguageSetting(settings::ISettingsStore& store, Language systemLanguage) noexcept
        : store_(store), systemLanguage_(systemLanguage)
    {
    }

    [[nodiscard]] Language current() const;
    void set(Language language);

private:
    settings::ISettingsStore& store_;
    Language systemLanguage_;
};

} // namespace stools::i18n
