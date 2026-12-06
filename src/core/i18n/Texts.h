#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace stools::i18n
{

enum class Language : std::uint8_t
{
    English,
    German,
};

/// Every UI text of the plugins.
enum class TextId : std::uint8_t
{
    ReferencePitch,
    LowestNote,
    Channel,
    Sum,
    Left,
    Right,
    Threshold,
    Mute,
    Language,
    English,
    German,
    Count,
};

/// The UI texts in one language (F-TU-10). An object handed to whoever shows texts, instead of a global
/// current language, so several plugin instances in one process cannot get in each other's way (E-04).
class Texts
{
public:
    explicit Texts(Language language) noexcept : language_(language) {}

    [[nodiscard]] Language language() const noexcept { return language_; }
    [[nodiscard]] std::string_view get(TextId id) const noexcept;
    /// "." in English, "," in German.
    [[nodiscard]] char decimalSeparator() const noexcept;
    /// The value rounded to the given number of decimals, with the decimal separator of the language.
    [[nodiscard]] std::string formatDecimal(double value, int decimals) const;

private:
    Language language_;
};

/// German for a German locale name ("de", "de_DE", "de-AT"), otherwise English (F-TU-10).
[[nodiscard]] Language languageFromLocale(std::string_view localeName) noexcept;

} // namespace stools::i18n
