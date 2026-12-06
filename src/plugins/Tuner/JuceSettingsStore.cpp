#include "JuceSettingsStore.h"

namespace stools::plugins
{
namespace
{
juce::PropertiesFile::Options options()
{
    juce::PropertiesFile::Options options;
    options.applicationName = "ScratchTools";
    options.folderName = "ScratchTools";
    options.filenameSuffix = ".settings";
    options.osxLibrarySubFolder = "Application Support";
    return options;
}

juce::String toJuce(std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}
} // namespace

JuceSettingsStore::JuceSettingsStore() : file_(options()) {}

std::optional<std::string> JuceSettingsStore::value(std::string_view key) const
{
    const auto name = toJuce(key);
    if (!file_.containsKey(name))
        return std::nullopt;
    return file_.getValue(name).toStdString();
}

void JuceSettingsStore::setValue(std::string_view key, std::string_view value)
{
    file_.setValue(toJuce(key), toJuce(value));
    file_.saveIfNeeded();
}

} // namespace stools::plugins
