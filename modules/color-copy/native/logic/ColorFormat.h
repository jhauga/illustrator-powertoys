// Color Copy's rules without the SDK: a resolved color in, clipboard text
// out. The host side resolves each paint to RGB and CMYK through
// Illustrator's own color conversion; these functions only round and
// format, so they can be tested with known values.
#pragma once

#include <ipt/Json.h>

#include <optional>
#include <string>
#include <vector>

namespace ipt::color_copy {

enum class Format { Hex, Rgb, Cmyk, Hsl, Css };
enum class Separator { Newline, Comma, Json };

// One color, resolved: channels from 0 to 1. A pattern has only a name.
struct Swatch {
    double r = 0, g = 0, b = 0;
    double c = 0, m = 0, y = 0, k = 0;
    std::string name; // a global or spot color's swatch name, UTF-8
    bool spot = false;
    std::string pattern; // set for a pattern: its name
};

struct Options {
    bool hexUppercase = true;
    bool hexHash = true;
    bool rgbCss = true;  // rgb(26, 43, 60) rather than 26, 43, 60
    bool cmykCss = true; // cmyk(10%, 20%, 30%, 0%) rather than C10 M20 Y30 K0
    Format cssValue = Format::Hex;
    bool includeSwatchName = false;
    Separator separator = Separator::Newline;
    bool dedupe = true;
    bool includePatterns = false;
};

struct Hsl {
    int h = 0; // degrees, 0 to 359
    int s = 0; // percent
    int l = 0; // percent
};

// From the module's settings (module.json keys).
Options OptionsFrom(const Json& settings);
std::optional<Format> ParseFormat(const std::string& name);
const char* FormatLabel(Format format);

// 0 to 1 into 0 to 255 and 0 to 100, rounded half up, clamped.
int Byte(double value);
int Percent(double value);

Hsl ToHsl(double r, double g, double b);

// "Brand Blue" -> "brand-blue": lowercase ASCII letters and digits, other
// runs as one hyphen; empty for a name with neither.
std::string CssName(const std::string& name);

// One color in one format. index numbers unnamed colors in CSS (--color-1).
std::string FormatOne(const Swatch& swatch, Format format, const Options& options, int index = 1);

// Every color, in order, joined by the separator. Patterns are listed only
// with includePatterns. A JSON list is always a list, even of one. Empty
// when nothing is left to copy.
std::string FormatList(const std::vector<Swatch>& swatches, Format format, const Options& options);

} // namespace ipt::color_copy
