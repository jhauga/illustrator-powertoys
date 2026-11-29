#include "ColorFormat.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace ipt::color_copy {
namespace {

double Clamp(double v) { return std::isnan(v) ? 0.0 : std::clamp(v, 0.0, 1.0); }

std::string Hex(const Swatch& s, bool uppercase, bool hash) {
    char text[8];
    std::snprintf(text, sizeof(text), uppercase ? "%02X%02X%02X" : "%02x%02x%02x", Byte(s.r), Byte(s.g), Byte(s.b));
    return (hash ? "#" : "") + std::string(text);
}

std::string RgbCss(const Swatch& s) {
    return "rgb(" + std::to_string(Byte(s.r)) + ", " + std::to_string(Byte(s.g)) + ", " + std::to_string(Byte(s.b)) + ")";
}

std::string HslCss(const Swatch& s) {
    const Hsl hsl = ToHsl(s.r, s.g, s.b);
    return "hsl(" + std::to_string(hsl.h) + ", " + std::to_string(hsl.s) + "%, " + std::to_string(hsl.l) + "%)";
}

std::string Value(const Swatch& s, Format format, const Options& o) {
    switch (format) {
    case Format::Hex: return Hex(s, o.hexUppercase, o.hexHash);
    case Format::Rgb:
        if (o.rgbCss) return RgbCss(s);
        return std::to_string(Byte(s.r)) + ", " + std::to_string(Byte(s.g)) + ", " + std::to_string(Byte(s.b));
    case Format::Cmyk:
        if (o.cmykCss) {
            return "cmyk(" + std::to_string(Percent(s.c)) + "%, " + std::to_string(Percent(s.m)) + "%, " +
                   std::to_string(Percent(s.y)) + "%, " + std::to_string(Percent(s.k)) + "%)";
        }
        return "C" + std::to_string(Percent(s.c)) + " M" + std::to_string(Percent(s.m)) + " Y" + std::to_string(Percent(s.y)) +
               " K" + std::to_string(Percent(s.k));
    case Format::Hsl: return HslCss(s);
    case Format::Css: break;
    }
    return {};
}

std::string Quote(const std::string& text) { return Json(text).dump(); }

} // namespace

std::optional<Format> ParseFormat(const std::string& name) {
    if (name == "hex") return Format::Hex;
    if (name == "rgb") return Format::Rgb;
    if (name == "cmyk") return Format::Cmyk;
    if (name == "hsl") return Format::Hsl;
    if (name == "css") return Format::Css;
    return std::nullopt;
}

const char* FormatLabel(Format format) {
    switch (format) {
    case Format::Hex: return "HEX";
    case Format::Rgb: return "RGB";
    case Format::Cmyk: return "CMYK";
    case Format::Hsl: return "HSL";
    case Format::Css: return "CSS";
    }
    return "";
}

Options OptionsFrom(const Json& settings) {
    Options o;
    const auto text = [&](const char* key, const char* fallback) {
        const auto it = settings.find(key);
        return it != settings.end() && it->is_string() ? it->get<std::string>() : std::string(fallback);
    };
    const auto flag = [&](const char* key, bool fallback) {
        const auto it = settings.find(key);
        return it != settings.end() && it->is_boolean() ? it->get<bool>() : fallback;
    };
    o.hexUppercase = flag("hexUppercase", true);
    o.hexHash = flag("hexHash", true);
    o.rgbCss = text("rgbStyle", "css") != "plain";
    o.cmykCss = text("cmykStyle", "css") != "plain";
    const std::string css = text("cssValue", "hex");
    o.cssValue = css == "rgb" ? Format::Rgb : css == "hsl" ? Format::Hsl : Format::Hex;
    o.includeSwatchName = flag("includeSwatchName", false);
    const std::string sep = text("listSeparator", "newline");
    o.separator = sep == "comma" ? Separator::Comma : sep == "json" ? Separator::Json : Separator::Newline;
    o.dedupe = flag("dedupe", true);
    o.includePatterns = flag("includePatterns", false);
    return o;
}

int Byte(double value) { return static_cast<int>(std::floor(Clamp(value) * 255.0 + 0.5)); }

int Percent(double value) { return static_cast<int>(std::floor(Clamp(value) * 100.0 + 0.5)); }

Hsl ToHsl(double r, double g, double b) {
    r = Clamp(r);
    g = Clamp(g);
    b = Clamp(b);
    const double max = std::max({ r, g, b });
    const double min = std::min({ r, g, b });
    const double l = (max + min) / 2.0;
    double h = 0.0;
    double s = 0.0;
    const double d = max - min;
    if (d > 1e-12) {
        s = l > 0.5 ? d / (2.0 - max - min) : d / (max + min);
        if (max == r) h = (g - b) / d + (g < b ? 6.0 : 0.0);
        else if (max == g) h = (b - r) / d + 2.0;
        else h = (r - g) / d + 4.0;
        h *= 60.0;
    }
    Hsl out;
    out.h = static_cast<int>(std::floor(h + 0.5)) % 360;
    out.s = Percent(s);
    out.l = Percent(l);
    return out;
}

std::string CssName(const std::string& name) {
    std::string out;
    bool hyphen = false;
    for (const unsigned char ch : name) {
        const bool keep = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch >= 0x80;
        if (keep) {
            if (hyphen && !out.empty()) out += '-';
            hyphen = false;
            out += (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : static_cast<char>(ch);
        } else {
            hyphen = true;
        }
    }
    if (!out.empty() && out[0] >= '0' && out[0] <= '9') out = "color-" + out; // a custom property may not start --1
    return out;
}

std::string FormatOne(const Swatch& swatch, Format format, const Options& options, int index) {
    if (!swatch.pattern.empty()) {
        return format == Format::Css ? "/* pattern: " + swatch.pattern + " */" : "pattern: " + swatch.pattern;
    }
    if (format == Format::Css) {
        std::string name = CssName(swatch.name);
        if (name.empty()) name = "color-" + std::to_string(index);
        const std::string value = options.cssValue == Format::Rgb   ? RgbCss(swatch)
                                  : options.cssValue == Format::Hsl ? HslCss(swatch)
                                                                    : Hex(swatch, options.hexUppercase, true);
        return "--" + name + ": " + value + ";";
    }
    std::string text = Value(swatch, format, options);
    if (options.includeSwatchName && !swatch.name.empty()) text += " " + swatch.name;
    return text;
}

std::string FormatList(const std::vector<Swatch>& swatches, Format format, const Options& options) {
    std::vector<const Swatch*> kept;
    std::set<std::string> seen;
    for (const Swatch& s : swatches) {
        if (!s.pattern.empty() && !options.includePatterns) continue;
        if (options.dedupe) {
            // Judged before unnamed colors are numbered, so two equal ones match.
            const std::string key = FormatOne(s, format, options, 0) + "\n" + s.name;
            if (!seen.insert(key).second) continue;
        }
        kept.push_back(&s);
    }
    std::vector<std::string> items;
    int unnamed = 0;
    for (const Swatch* s : kept) {
        const bool numbered = format == Format::Css && s->pattern.empty() && CssName(s->name).empty();
        items.push_back(FormatOne(*s, format, options, numbered ? ++unnamed : 0));
    }
    if (items.empty()) return {};

    std::string out;
    if (options.separator == Separator::Json) {
        out = "[";
        for (size_t i = 0; i < items.size(); ++i) out += (i ? ", " : "") + Quote(items[i]);
        return out + "]";
    }
    const std::string join = options.separator == Separator::Newline ? "\n" : format == Format::Css ? " " : ", ";
    for (size_t i = 0; i < items.size(); ++i) out += (i ? join : "") + items[i];
    return out;
}

} // namespace ipt::color_copy
