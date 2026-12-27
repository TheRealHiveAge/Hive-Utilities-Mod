#pragma once

#include <cstdint>
#include <optional>
#include <utility>

namespace hive::icons {

struct RGBColor {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;

    bool operator==(RGBColor const&) const = default;
};

struct IconColorPair {
    RGBColor primary;
    RGBColor secondary;

    bool operator==(IconColorPair const&) const = default;
};

class IconGlowSession {
public:
    void begin(std::optional<RGBColor> original, RGBColor fallback) {
        m_original = std::move(original);
        m_staged = m_original.value_or(fallback);
        m_modified = false;
        m_reset = false;
    }

    RGBColor const& staged() const {
        return m_staged;
    }

    void set(RGBColor color) {
        m_staged = color;
        m_modified = true;
        m_reset = false;
    }

    void reset() {
        m_modified = true;
        m_reset = true;
    }

    bool isModified() const {
        return m_modified;
    }

    std::optional<RGBColor> confirm() const {
        if (!m_modified) {
            return m_original;
        }
        if (m_reset) {
            return std::nullopt;
        }
        return m_staged;
    }

    std::optional<RGBColor> cancel() const {
        return m_original;
    }

private:
    std::optional<RGBColor> m_original;
    RGBColor m_staged;
    bool m_modified = false;
    bool m_reset = false;
};

class IconColorSession {
public:
    void begin(std::optional<IconColorPair> original, IconColorPair fallback) {
        m_original = std::move(original);
        m_staged = m_original.value_or(fallback);
        m_modified = false;
        m_reset = false;
    }

    IconColorPair const& staged() const {
        return m_staged;
    }

    void setPrimary(RGBColor color) {
        m_staged.primary = color;
        m_modified = true;
        m_reset = false;
    }

    void setSecondary(RGBColor color) {
        m_staged.secondary = color;
        m_modified = true;
        m_reset = false;
    }

    void reset(IconColorPair fallback) {
        m_staged = fallback;
        m_modified = true;
        m_reset = true;
    }

    bool isModified() const {
        return m_modified;
    }

    std::optional<IconColorPair> confirm() const {
        if (!m_modified) {
            return m_original;
        }
        if (m_reset) {
            return std::nullopt;
        }
        return m_staged;
    }

    std::optional<IconColorPair> cancel() const {
        return m_original;
    }

private:
    std::optional<IconColorPair> m_original;
    IconColorPair m_staged;
    bool m_modified = false;
    bool m_reset = false;
};

}