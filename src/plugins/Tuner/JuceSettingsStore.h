#pragma once

#include "settings/ISettingsStore.h"

#include <juce_data_structures/juce_data_structures.h>

namespace stools::plugins
{

/// settings::ISettingsStore in the user's settings file of the suite (e.g. ~/.config/ScratchTools on Linux,
/// %APPDATA%\ScratchTools on Windows), shared by all instances (F-TU-10).
class JuceSettingsStore final : public settings::ISettingsStore
{
public:
    JuceSettingsStore();

    [[nodiscard]] std::optional<std::string> value(std::string_view key) const override;
    void setValue(std::string_view key, std::string_view value) override;

private:
    juce::PropertiesFile file_;
};

} // namespace stools::plugins
