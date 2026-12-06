#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace stools::settings
{

/// The user's settings that apply to all plugin instances and projects, e.g. the language (F-TU-10).
/// Behind an interface so the logic is tested without a settings file (E-06).
class ISettingsStore
{
public:
    virtual ~ISettingsStore() = default;

    [[nodiscard]] virtual std::optional<std::string> value(std::string_view key) const = 0;
    virtual void setValue(std::string_view key, std::string_view value) = 0;

protected:
    ISettingsStore() = default;
    ISettingsStore(const ISettingsStore&) = default;
    ISettingsStore(ISettingsStore&&) = default;
    ISettingsStore& operator=(const ISettingsStore&) = default;
    ISettingsStore& operator=(ISettingsStore&&) = default;
};

} // namespace stools::settings
