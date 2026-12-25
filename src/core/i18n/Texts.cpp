#include "i18n/Texts.h"

#include <array>
#include <cctype>
#include <charconv>
#include <utility>

namespace stools::i18n
{
namespace
{

using Translation = std::pair<std::string_view, std::string_view>; // English, German

constexpr std::array<Translation, static_cast<std::size_t>(TextId::Count)> kTexts{{
    {"Reference", "Kammerton"},
    {"Lowest note", "Tiefste Note"},
    {"Channel", "Messkanal"},
    {"Sum", "Summe"},
    {"Left", "Links"},
    {"Right", "Rechts"},
    {"Threshold", "Ansprechschwelle"},
    {"Mute", "Stumm"},
    {"Language", "Sprache"},
    // Language names stay in their own language, so everyone finds theirs.
    {"English", "English"},
    {"Deutsch", "Deutsch"},
}};

} // namespace

std::string_view Texts::get(TextId id) const noexcept
{
    const auto& translation = kTexts.at(static_cast<std::size_t>(id));
    return language_ == Language::German ? translation.second : translation.first;
}

char Texts::decimalSeparator() const noexcept
{
    return language_ == Language::German ? ',' : '.';
}

std::string Texts::formatDecimal(double value, int decimals) const
{
    std::array<char, 64> buffer{};
    const auto result = std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::fixed, decimals);
    std::string text(buffer.data(), result.ptr);
    if (const auto point = text.find('.'); point != std::string::npos)
        text[point] = decimalSeparator();
    return text;
}

Language languageFromLocale(std::string_view localeName) noexcept
{
    const bool german = localeName.size() >= 2 &&
                        std::tolower(static_cast<unsigned char>(localeName[0])) == 'd' &&
                        std::tolower(static_cast<unsigned char>(localeName[1])) == 'e';
    return german ? Language::German : Language::English;
}

} // namespace stools::i18n
