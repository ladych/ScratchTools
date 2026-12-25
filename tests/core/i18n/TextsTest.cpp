#include "i18n/Texts.h"

#include <gtest/gtest.h>

namespace stools::i18n
{
namespace
{

TEST(Texts, FTU10_EnglishTexts)
{
    const Texts texts{Language::English};

    EXPECT_EQ(texts.language(), Language::English);
    EXPECT_EQ(texts.get(TextId::ReferencePitch), "Reference");
    EXPECT_EQ(texts.get(TextId::Mute), "Mute");
    EXPECT_EQ(texts.decimalSeparator(), '.');
}

TEST(Texts, FTU10_GermanTexts)
{
    const Texts texts{Language::German};

    EXPECT_EQ(texts.language(), Language::German);
    EXPECT_EQ(texts.get(TextId::ReferencePitch), "Kammerton");
    EXPECT_EQ(texts.get(TextId::Mute), "Stumm");
    EXPECT_EQ(texts.decimalSeparator(), ',');
}

TEST(Texts, FTU10_EveryTextExistsInBothLanguages)
{
    const Texts english{Language::English};
    const Texts german{Language::German};
    for (int id = 0; id < static_cast<int>(TextId::Count); ++id)
    {
        EXPECT_FALSE(english.get(static_cast<TextId>(id)).empty()) << id;
        EXPECT_FALSE(german.get(static_cast<TextId>(id)).empty()) << id;
    }
}

TEST(Texts, FTU10_LanguageNamesAreShownInTheirOwnLanguage)
{
    EXPECT_EQ(Texts{Language::English}.get(TextId::German), "Deutsch");
    EXPECT_EQ(Texts{Language::German}.get(TextId::English), "English");
}

TEST(Texts, FormatsDecimalsWithTheSeparatorOfTheLanguage)
{
    EXPECT_EQ(Texts{Language::English}.formatDecimal(82.4069, 2), "82.41");
    EXPECT_EQ(Texts{Language::German}.formatDecimal(82.4069, 2), "82,41");
    EXPECT_EQ(Texts{Language::German}.formatDecimal(-3.44, 1), "-3,4");
    EXPECT_EQ(Texts{Language::English}.formatDecimal(440.0, 0), "440");
}

TEST(Texts, FTU10_SystemLanguageGermanForGermanLocales)
{
    EXPECT_EQ(languageFromLocale("de"), Language::German);
    EXPECT_EQ(languageFromLocale("de_DE"), Language::German);
    EXPECT_EQ(languageFromLocale("de-AT"), Language::German);
    EXPECT_EQ(languageFromLocale("DE"), Language::German);
}

TEST(Texts, FTU10_SystemLanguageEnglishOtherwise)
{
    EXPECT_EQ(languageFromLocale("en_US"), Language::English);
    EXPECT_EQ(languageFromLocale("fr"), Language::English);
    EXPECT_EQ(languageFromLocale("d"), Language::English);
    EXPECT_EQ(languageFromLocale("da_DK"), Language::English);
    EXPECT_EQ(languageFromLocale(""), Language::English);
}

} // namespace
} // namespace stools::i18n
