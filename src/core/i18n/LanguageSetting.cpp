#include "i18n/LanguageSetting.h"

namespace stools::i18n
{
namespace
{
constexpr std::string_view kKey = "language";
constexpr std::string_view kEnglish = "en";
constexpr std::string_view kGerman = "de";
} // namespace

Language LanguageSetting::current() const
{
    const auto stored = store_.value(kKey);
    if (stored == kGerman)
        return Language::German;
    if (stored == kEnglish)
        return Language::English;
    return systemLanguage_;
}

void LanguageSetting::set(Language language)
{
    store_.setValue(kKey, language == Language::German ? kGerman : kEnglish);
}

} // namespace stools::i18n
