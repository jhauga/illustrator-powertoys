#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/ColorFormat.h"

using namespace ipt::color_copy;

namespace {

// #1A2B3C, with the CMYK the example in the docs uses.
Swatch Navy(std::string name = {}) {
    Swatch s;
    s.r = 26 / 255.0;
    s.g = 43 / 255.0;
    s.b = 60 / 255.0;
    s.c = 0.10;
    s.m = 0.20;
    s.y = 0.30;
    s.k = 0.0;
    s.name = std::move(name);
    return s;
}

Swatch Rgb(int r, int g, int b) {
    Swatch s;
    s.r = r / 255.0;
    s.g = g / 255.0;
    s.b = b / 255.0;
    return s;
}

} // namespace

TEST_CASE("each format, as the docs show it", "[color-copy]") {
    const Options o;
    CHECK(FormatOne(Navy(), Format::Hex, o) == "#1A2B3C");
    CHECK(FormatOne(Navy(), Format::Rgb, o) == "rgb(26, 43, 60)");
    CHECK(FormatOne(Navy(), Format::Cmyk, o) == "cmyk(10%, 20%, 30%, 0%)");
    CHECK(FormatOne(Navy(), Format::Hsl, o) == "hsl(210, 40%, 17%)");
    CHECK(FormatOne(Navy(), Format::Css, o) == "--color-1: #1A2B3C;");
    CHECK(FormatOne(Navy("Brand Blue"), Format::Css, o) == "--brand-blue: #1A2B3C;");
}

TEST_CASE("style settings", "[color-copy]") {
    Options o;
    o.hexUppercase = false;
    o.hexHash = false;
    o.rgbCss = false;
    o.cmykCss = false;
    CHECK(FormatOne(Navy(), Format::Hex, o) == "1a2b3c");
    CHECK(FormatOne(Navy(), Format::Rgb, o) == "26, 43, 60");
    CHECK(FormatOne(Navy(), Format::Cmyk, o) == "C10 M20 Y30 K0");
    CHECK(FormatOne(Navy(), Format::Css, o) == "--color-1: #1a2b3c;"); // CSS always takes the #

    o.cssValue = Format::Rgb;
    CHECK(FormatOne(Navy("Brand Blue"), Format::Css, o) == "--brand-blue: rgb(26, 43, 60);");
    o.cssValue = Format::Hsl;
    CHECK(FormatOne(Navy(), Format::Css, o, 3) == "--color-3: hsl(210, 40%, 17%);");
}

TEST_CASE("swatch names are added on request, CSS always uses them", "[color-copy]") {
    Options o;
    CHECK(FormatOne(Navy("Brand Blue"), Format::Hex, o) == "#1A2B3C");
    o.includeSwatchName = true;
    CHECK(FormatOne(Navy("Brand Blue"), Format::Hex, o) == "#1A2B3C Brand Blue");
    CHECK(FormatOne(Navy("Brand Blue"), Format::Cmyk, o) == "cmyk(10%, 20%, 30%, 0%) Brand Blue");
    CHECK(FormatOne(Navy(), Format::Hex, o) == "#1A2B3C");
    CHECK(FormatOne(Navy("Brand Blue"), Format::Css, o) == "--brand-blue: #1A2B3C;");
}

TEST_CASE("rounding: half up, clamped", "[color-copy]") {
    CHECK(Byte(0.0) == 0);
    CHECK(Byte(1.0) == 255);
    CHECK(Byte(127.5 / 255.0) == 128);
    CHECK(Byte(127.49 / 255.0) == 127);
    CHECK(Byte(-0.2) == 0);  // out of gamut
    CHECK(Byte(1.3) == 255); // out of gamut
    CHECK(Percent(0.105) == 11);
    CHECK(Percent(0.1049) == 10);
    CHECK(Percent(1.0) == 100);
    CHECK(Percent(-0.01) == 0);
}

TEST_CASE("HSL from RGB", "[color-copy]") {
    const auto hsl = [](int r, int g, int b) {
        const Hsl h = ToHsl(r / 255.0, g / 255.0, b / 255.0);
        return std::to_string(h.h) + "," + std::to_string(h.s) + "," + std::to_string(h.l);
    };
    CHECK(hsl(255, 0, 0) == "0,100,50");
    CHECK(hsl(0, 255, 0) == "120,100,50");
    CHECK(hsl(0, 0, 255) == "240,100,50");
    CHECK(hsl(255, 255, 255) == "0,0,100");
    CHECK(hsl(0, 0, 0) == "0,0,0");
    CHECK(hsl(128, 128, 128) == "0,0,50");
    CHECK(hsl(255, 0, 1) == "0,100,50"); // 359.76 rounds to 360, which is 0
    CHECK(hsl(255, 128, 0) == "30,100,50");
    CHECK(hsl(26, 43, 60) == "210,40,17");
}

TEST_CASE("CSS names from swatch names", "[color-copy]") {
    CHECK(CssName("Brand Blue") == "brand-blue");
    CHECK(CssName("PANTONE 300 C") == "pantone-300-c");
    CHECK(CssName("  ##Logo__Red! ") == "logo-red");
    CHECK(CssName("123 Go") == "color-123-go");
    CHECK(CssName("Bleu fonc\xC3\xA9") == "bleu-fonc\xC3\xA9"); // letters beyond ASCII stay
    CHECK(CssName("***") == "");
    CHECK(CssName("") == "");
}

TEST_CASE("lists: order kept, repeats left out, unnamed colors numbered", "[color-copy]") {
    Options o;
    const std::vector<Swatch> three = { Navy(), Rgb(255, 255, 255), Navy() };
    CHECK(FormatList(three, Format::Hex, o) == "#1A2B3C\n#FFFFFF");
    o.dedupe = false;
    CHECK(FormatList(three, Format::Hex, o) == "#1A2B3C\n#FFFFFF\n#1A2B3C");
    o.dedupe = true;
    CHECK(FormatList(three, Format::Css, o) == "--color-1: #1A2B3C;\n--color-2: #FFFFFF;");
    const std::vector<Swatch> named = { Navy("Brand Blue"), Rgb(255, 255, 255), Rgb(0, 0, 0) };
    CHECK(FormatList(named, Format::Css, o) == "--brand-blue: #1A2B3C;\n--color-1: #FFFFFF;\n--color-2: #000000;");
}

TEST_CASE("list separators", "[color-copy]") {
    Options o;
    const std::vector<Swatch> two = { Navy(), Rgb(255, 255, 255) };
    o.separator = Separator::Comma;
    CHECK(FormatList(two, Format::Hex, o) == "#1A2B3C, #FFFFFF");
    CHECK(FormatList(two, Format::Rgb, o) == "rgb(26, 43, 60), rgb(255, 255, 255)");
    CHECK(FormatList(two, Format::Css, o) == "--color-1: #1A2B3C; --color-2: #FFFFFF;");
    o.separator = Separator::Json;
    CHECK(FormatList(two, Format::Hex, o) == R"(["#1A2B3C", "#FFFFFF"])");
    CHECK(FormatList({ Navy() }, Format::Hex, o) == R"(["#1A2B3C"])");
    o.includeSwatchName = true;
    CHECK(FormatList({ Navy("Say \"hi\"") }, Format::Hex, o) == R"(["#1A2B3C Say \"hi\""])");
}

TEST_CASE("patterns are skipped unless asked for", "[color-copy]") {
    Options o;
    Swatch pattern;
    pattern.pattern = "Dots";
    CHECK(FormatList({ pattern }, Format::Hex, o).empty());
    CHECK(FormatList({ Navy(), pattern }, Format::Hex, o) == "#1A2B3C");
    o.includePatterns = true;
    CHECK(FormatList({ Navy(), pattern }, Format::Hex, o) == "#1A2B3C\npattern: Dots");
    CHECK(FormatList({ pattern, Navy() }, Format::Css, o) == "/* pattern: Dots */\n--color-1: #1A2B3C;");
}

TEST_CASE("options from settings", "[color-copy]") {
    const Options o = OptionsFrom(nlohmann::json{ { "hexUppercase", false }, { "rgbStyle", "plain" }, { "cmykStyle", "css" },
                                                  { "cssValue", "hsl" }, { "listSeparator", "json" }, { "dedupe", false },
                                                  { "includeSwatchName", true }, { "includePatterns", true } });
    CHECK_FALSE(o.hexUppercase);
    CHECK(o.hexHash);
    CHECK_FALSE(o.rgbCss);
    CHECK(o.cmykCss);
    CHECK(o.cssValue == Format::Hsl);
    CHECK(o.separator == Separator::Json);
    CHECK_FALSE(o.dedupe);
    CHECK(o.includeSwatchName);
    CHECK(o.includePatterns);
    CHECK(ParseFormat("cmyk") == Format::Cmyk);
    CHECK_FALSE(ParseFormat("lab").has_value());
}
