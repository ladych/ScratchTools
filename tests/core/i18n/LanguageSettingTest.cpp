#include "i18n/LanguageSetting.h"

#include <gtest/gtest.h>

#include <map>

namespace stools::i18n
{
namespace
{

class FakeSettingsStore final : public settings::ISettingsStore
{
public:
    [[nodiscard]] std::optional<std::string> value(std::string_view key) const override
    {
        const auto found = values.find(std::string{key});
        if (found == values.end())
            return std::nullopt;
        return found->second;
    }
    void setValue(std::string_view key, std::string_view newValue) override
    {
        values[std::string{key}] = std::string{newValue};
    }

    std::map<std::string, std::string> values;
};

TEST(LanguageSetting, FTU10_WithoutAStoredChoiceTheSystemLanguageApplies)
{
    FakeSettingsStore store;

    EXPECT_EQ(LanguageSetting(store, Language::German).current(), Language::German);
    EXPECT_EQ(LanguageSetting(store, Language::English).current(), Language::English);
}

TEST(LanguageSetting, FTU10_AStoredChoiceWinsOverTheSystemLanguage)
{
    FakeSettingsStore store;
    store.values["language"] = "de";

    EXPECT_EQ(LanguageSetting(store, Language::English).current(), Language::German);

    store.values["language"] = "en";
    EXPECT_EQ(LanguageSetting(store, Language::German).current(), Language::English);
}

TEST(LanguageSetting, FTU10_AnUnknownStoredValueFallsBackToTheSystemLanguage)
{
    FakeSettingsStore store;
    store.values["language"] = "tlh";

    EXPECT_EQ(LanguageSetting(store, Language::German).current(), Language::German);
}

TEST(LanguageSetting, FTU10_ChoosingALanguageStoresIt)
{
    FakeSettingsStore store;
    LanguageSetting setting(store, Language::English);

    setting.set(Language::German);

    EXPECT_EQ(setting.current(), Language::German);
    EXPECT_EQ(store.values["language"], "de");

    setting.set(Language::English);
    EXPECT_EQ(store.values["language"], "en");
}

} // namespace
} // namespace stools::i18n
