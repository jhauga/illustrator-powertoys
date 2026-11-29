// Color Copy: Edit > Copy Color copies the selection's fill or stroke color
// to the clipboard as HEX, RGB, CMYK, HSL or a CSS custom property. Colors
// are converted with Illustrator's own color conversion and the document's
// profiles, so a CMYK document gives what the Color panel shows.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/ColorFormat.h"

#include "AIColorConversion.h"
#include "AICustomColor.h"
#include "AIDocument.h"
#include "AIGradient.h"
#include "AIMatchingArt.h"
#include "AIMdMemory.h"
#include "AIPathStyle.h"
#include "AIPattern.h"
#include "IAIUnicodeString.h"

#include <string>
#include <vector>

namespace {

using ipt::color_copy::Format;
using ipt::color_copy::Swatch;

enum class Target { Fill, Stroke };

constexpr int kClipboardTries = 3;
constexpr int kClipboardRetryMs = 33; // three tries over about 100 ms

struct Suites {
    AIPathStyleSuite* style = nullptr;
    AIMatchingArtSuite* matching = nullptr;
    AICustomColorSuite* custom = nullptr;
    AIGradientSuite* gradient = nullptr;
    AIPatternSuite* pattern = nullptr;
    AIColorConversionSuite* convert = nullptr;
    AIDocumentSuite* document = nullptr;
    AIMdMemorySuite* memory = nullptr;
    bool Complete() const { return style && matching && custom && gradient && pattern && convert && document && memory; }
};

template <typename T>
T* Acquire(ipt::ModuleContext& ctx, const char* name, int version) {
    return static_cast<T*>(const_cast<void*>(ctx.Host().Suite(name, version)));
}

// What was found to copy, and why nothing was when nothing was.
struct Collected {
    std::vector<Swatch> swatches;
    std::string empty; // the reason, when swatches is empty
    int skipped = 0;   // none, mixed or unsupported paints left out
};

class ColorCopyModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        s_.style = Acquire<AIPathStyleSuite>(ctx, kAIPathStyleSuite, kAIPathStyleSuiteVersion);
        s_.matching = Acquire<AIMatchingArtSuite>(ctx, kAIMatchingArtSuite, kAIMatchingArtSuiteVersion);
        s_.custom = Acquire<AICustomColorSuite>(ctx, kAICustomColorSuite, kAICustomColorSuiteVersion);
        s_.gradient = Acquire<AIGradientSuite>(ctx, kAIGradientSuite, kAIGradientSuiteVersion);
        s_.pattern = Acquire<AIPatternSuite>(ctx, kAIPatternSuite, kAIPatternSuiteVersion);
        s_.convert = Acquire<AIColorConversionSuite>(ctx, kAIColorConversionSuite, kAIColorConversionSuiteVersion);
        s_.document = Acquire<AIDocumentSuite>(ctx, kAIDocumentSuite, kAIDocumentSuiteVersion);
        s_.memory = Acquire<AIMdMemorySuite>(ctx, kAIMdMemorySuite, kAIMdMemorySuiteVersion);

        const auto hasDocument = [&ctx](ipt::MenuState& state) { state.enabled = ctx.Docs().HasActive(); };
        const auto shortcut = [&ctx](const char* key) { return ctx.Settings().Get<std::vector<std::string>>(key); };

        ctx.Menus().Add({ .id = "color-copy.fill", .anchor = ipt::MenuAnchor::EditCopyColorSubmenu, .label = "Copy Fill",
                          .run = [this, &ctx] { Copy(ctx, Target::Fill, DefaultFormat(ctx)); },
                          .update = hasDocument, .defaultShortcut = shortcut("fillShortcut") });
        ctx.Menus().Add({ .id = "color-copy.stroke", .anchor = ipt::MenuAnchor::EditCopyColorSubmenu, .label = "Copy Stroke",
                          .run = [this, &ctx] { Copy(ctx, Target::Stroke, DefaultFormat(ctx)); },
                          .update = hasDocument, .defaultShortcut = shortcut("strokeShortcut") });
        for (const Target target : { Target::Fill, Target::Stroke }) {
            const bool fill = target == Target::Fill;
            for (const char* name : { "hex", "rgb", "cmyk", "hsl", "css" }) {
                const Format format = *ipt::color_copy::ParseFormat(name);
                ctx.Menus().Add({ .id = std::string("color-copy.") + (fill ? "fill-" : "stroke-") + name,
                                  .anchor = ipt::MenuAnchor::EditCopyColorSubmenu,
                                  .label = ipt::color_copy::FormatLabel(format),
                                  .submenu = fill ? "Copy Fill As" : "Copy Stroke As",
                                  .run = [this, &ctx, target, format] { Copy(ctx, target, format); },
                                  .update = hasDocument });
            }
        }

        // Copies as the menu items do, and returns the text; clipboard false
        // only reports what would be copied.
        ctx.Bridge().Handle("color-copy.copy", [this, &ctx](const nlohmann::json& p) {
            const std::string target = p.at("target").get<std::string>();
            if (target != "fill" && target != "stroke") throw ipt::MethodError("invalid", "target must be fill or stroke", "target");
            Format format = DefaultFormat(ctx);
            if (p.contains("format")) {
                const auto parsed = ipt::color_copy::ParseFormat(p.at("format").get<std::string>());
                if (!parsed) throw ipt::MethodError("invalid", "format must be hex, rgb, cmyk, hsl or css", "format");
                format = *parsed;
            }
            return Copy(ctx, target == "fill" ? Target::Fill : Target::Stroke, format, p.value("clipboard", true));
        }, { { "target", "string" }, { "format?", "string" }, { "clipboard?", "boolean" } });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        if (!s_.Complete()) {
            ctx.Status().Error("Illustrator did not hand over the color suites this module needs; see the log.");
            ctx.Log().Error("a color suite was refused: path style, matching art, custom color, gradient, pattern, "
                            "color conversion, document or memory");
            return;
        }
        ctx.Status().Ok();
    }

    void Disable(ipt::ModuleContext&) override {
        // Nothing stays behind: retries waiting for the clipboard are tasks,
        // which the core cancels.
    }

private:
    static Format DefaultFormat(ipt::ModuleContext& ctx) {
        return ipt::color_copy::ParseFormat(ctx.Settings().Get<std::string>("defaultFormat", "hex")).value_or(Format::Hex);
    }

    nlohmann::json Copy(ipt::ModuleContext& ctx, Target target, Format format, bool toClipboard = true) {
        const char* what = target == Target::Fill ? "fill" : "stroke";
        nlohmann::json result{ { "target", what }, { "format", ipt::color_copy::FormatLabel(format) } };
        Collected found;
        if (!s_.Complete()) found.empty = "the module is missing color suites";
        else if (!ctx.Docs().HasActive()) found.empty = "no document is open";
        else found = Collect(target);

        const auto options = ipt::color_copy::OptionsFrom(ctx.Settings().Values());
        const std::string text = found.swatches.empty() ? std::string() : ipt::color_copy::FormatList(found.swatches, format, options);
        result["colors"] = found.swatches.size();
        result["skipped"] = found.skipped;
        result["text"] = text;
        if (text.empty()) {
            const std::string why = found.empty.empty() ? "nothing left to copy (only patterns, None or mixed paints)" : found.empty;
            ctx.Log().Info(std::string("nothing copied from the ") + what + ": " + why);
            if (toClipboard) ctx.Platform().Beep();
            result["copied"] = false;
            result["reason"] = why;
            return result;
        }
        ctx.Log().Debug(std::string("copying the ") + what + " as " + ipt::color_copy::FormatLabel(format) + ": " +
                        std::to_string(found.swatches.size()) + " color(s)");
        result["copied"] = toClipboard ? PutOnClipboard(ctx, text, 1) : false;
        return result;
    }

    // Another program may hold the clipboard for a moment: try again on idle
    // ticks rather than wait here.
    bool PutOnClipboard(ipt::ModuleContext& ctx, const std::string& text, int attempt) {
        if (ctx.Platform().SetClipboardText(text)) return true;
        if (attempt >= kClipboardTries) {
            ctx.Log().Error("the clipboard is held by another program; nothing was copied");
            ctx.Platform().Beep();
            return false;
        }
        ctx.Tasks().After(kClipboardRetryMs, [this, &ctx, text, attempt] { PutOnClipboard(ctx, text, attempt + 1); });
        return false;
    }

    // --- Collecting -----------------------------------------------------

    Collected Collect(Target target) {
        Collected out;
        // A selection made a moment ago (by a script, say) can still be
        // cached as it was; bring it up to date first.
        s_.document->SyncDocument();
        AIBoolean textFocus = false;
        s_.document->HasTextFocus(&textFocus);
        if (!s_.matching->IsSomeArtSelected() && !textFocus) {
            out.empty = "nothing is selected";
            return out;
        }
        const bool fill = target == Target::Fill;

        // One shared paint, as the Color panel shows it (covers text being
        // edited with the Type tool).
        AIPathStyle style;
        AIPathStyleMap map;
        style.Init();
        map.Init();
        if (s_.style->GetCurrentPathStyle(&style, &map, nullptr, nullptr) == kNoErr) {
            const AIBoolean paintKnown = fill ? map.fillPaint : map.strokePaint;
            const AIColorMap& colorMap = fill ? map.fill.color : map.stroke.color;
            const AIColor& color = fill ? style.fill.color : style.stroke.color;
            if (paintKnown && Uniform(color, colorMap)) {
                if (!(fill ? style.fillPaint : style.strokePaint) || color.kind == kNoneColor) {
                    out.empty = std::string("the ") + (fill ? "fill" : "stroke") + " is None";
                    return out;
                }
                Resolve(color, out);
                return out;
            }
        }

        // Several paints: each object the Color panel draws on, in the order
        // Illustrator lists them.
        AIArtHandle** store = nullptr;
        ai::int32 count = 0;
        if (s_.matching->GetArtForCurrentPathStyle(&store, &count) != kNoErr || !store || count == 0) {
            out.empty = "nothing is selected";
            return out;
        }
        for (ai::int32 i = 0; i < count; ++i) {
            AIPathStyle each;
            each.Init();
            if (s_.style->GetPathStyle((*store)[i], &each, nullptr) != kNoErr) {
                ++out.skipped; // text and other kinds without a path style of their own
                continue;
            }
            if (!(fill ? each.fillPaint : each.strokePaint)) continue;
            Resolve(fill ? each.fill.color : each.stroke.color, out);
        }
        s_.memory->MdMemoryDisposeHandle(reinterpret_cast<AIMdMemoryHandle>(store));
        if (out.swatches.empty() && out.empty.empty()) out.empty = std::string("no object has a ") + (fill ? "fill" : "stroke");
        return out;
    }

    // Whether a partial color from GetCurrentPathStyle is one whole color.
    static bool Uniform(const AIColor& color, const AIColorMap& map) {
        if (!map.kind) return false;
        switch (color.kind) {
        case kGrayColor: return map.c.g.gray;
        case kFourColor: return map.c.f.cyan && map.c.f.magenta && map.c.f.yellow && map.c.f.black;
        case kThreeColor: return map.c.rgb.red && map.c.rgb.green && map.c.rgb.blue;
        case kCustomColor: return map.c.c.color && map.c.c.tint;
        case kGradient: return map.c.b.gradient;
        case kPattern: return map.c.p.pattern;
        case kNoneColor: return true;
        default: return false;
        }
    }

    // --- Resolving --------------------------------------------------------

    bool Convert(ai::int32 from, const float* in, int inCount, ai::int32 to, float* out, int outCount) {
        AIFloatSampleComponent src[4] = { 0, 0, 0, 0 };
        AIFloatSampleComponent dst[4] = { 0, 0, 0, 0 };
        for (int i = 0; i < inCount; ++i) src[i] = in[i];
        AIBoolean inGamut = true;
        if (s_.convert->ConvertSampleColor(from, src, to, dst, AIColorConvertOptions(), &inGamut) != kNoErr) return false;
        for (int i = 0; i < outCount; ++i) out[i] = dst[i]; // out of gamut: clamped when rounded
        return true;
    }

    // Fills in the RGB and CMYK of a swatch from one known space.
    void FromSpace(Swatch& s, ai::int32 space, const float* values, int count) {
        float rgb[3] = { 0, 0, 0 };
        float cmyk[4] = { 0, 0, 0, 0 };
        if (space == kAIRGBColorSpace) {
            for (int i = 0; i < 3; ++i) rgb[i] = values[i];
        } else {
            Convert(space, values, count, kAIRGBColorSpace, rgb, 3);
        }
        if (space == kAICMYKColorSpace) {
            for (int i = 0; i < 4; ++i) cmyk[i] = values[i];
        } else {
            Convert(space, values, count, kAICMYKColorSpace, cmyk, 4);
        }
        s.r = rgb[0];
        s.g = rgb[1];
        s.b = rgb[2];
        s.c = cmyk[0];
        s.m = cmyk[1];
        s.y = cmyk[2];
        s.k = cmyk[3];
    }

    void Resolve(const AIColor& color, Collected& out, int depth = 0) {
        Swatch s;
        switch (color.kind) {
        case kThreeColor: {
            const float v[3] = { static_cast<float>(color.c.rgb.red), static_cast<float>(color.c.rgb.green),
                                 static_cast<float>(color.c.rgb.blue) };
            FromSpace(s, kAIRGBColorSpace, v, 3);
            break;
        }
        case kFourColor: {
            const float v[4] = { static_cast<float>(color.c.f.cyan), static_cast<float>(color.c.f.magenta),
                                 static_cast<float>(color.c.f.yellow), static_cast<float>(color.c.f.black) };
            FromSpace(s, kAICMYKColorSpace, v, 4);
            break;
        }
        case kGrayColor: {
            // A gray paint is ink (0 is white); the conversion's gray is light.
            const float v[1] = { 1.0f - static_cast<float>(color.c.g.gray) };
            FromSpace(s, kAIGrayColorSpace, v, 1);
            break;
        }
        case kCustomColor:
            if (!ResolveCustom(color.c.c, s)) {
                ++out.skipped;
                return;
            }
            break;
        case kGradient: {
            if (depth > 0 || !color.c.b.gradient) {
                ++out.skipped;
                return;
            }
            ai::int16 stops = 0;
            s_.gradient->GetGradientStopCount(color.c.b.gradient, &stops);
            for (ai::int16 i = 0; i < stops; ++i) {
                AIGradientStop stop;
                stop.Init();
                if (s_.gradient->GetNthGradientStop(color.c.b.gradient, i, &stop) == kNoErr) Resolve(stop.color, out, depth + 1);
            }
            return;
        }
        case kPattern: {
            ai::UnicodeString name;
            if (color.c.p.pattern) s_.pattern->GetPatternName(color.c.p.pattern, name);
            s.pattern = name.empty() ? std::string("unnamed") : name.as_UTF8();
            break;
        }
        default:
            ++out.skipped; // None, or an appearance no single color describes
            return;
        }
        out.swatches.push_back(std::move(s));
    }

    // A global or spot color, its tint applied: ink fades toward white.
    bool ResolveCustom(const AICustomColorStyle& style, Swatch& s) {
        if (!style.color) return false;
        AICustomColor custom;
        custom.Init();
        if (s_.custom->GetCustomColor(style.color, &custom) != kNoErr) return false;
        ai::UnicodeString name;
        if (s_.custom->GetCustomColorName(style.color, name) == kNoErr) s.name = name.as_UTF8();
        s.spot = (custom.flag & kCustomSpotColor) != 0;
        const float ink = 1.0f - static_cast<float>(style.tint);
        switch (custom.kind) {
        case kCustomFourColor: {
            const float v[4] = { static_cast<float>(custom.c.f.cyan) * ink, static_cast<float>(custom.c.f.magenta) * ink,
                                 static_cast<float>(custom.c.f.yellow) * ink, static_cast<float>(custom.c.f.black) * ink };
            FromSpace(s, kAICMYKColorSpace, v, 4);
            return true;
        }
        case kCustomThreeColor: {
            const auto fade = [ink](AIReal v) { return 1.0f - (1.0f - static_cast<float>(v)) * ink; };
            const float v[3] = { fade(custom.c.rgb.red), fade(custom.c.rgb.green), fade(custom.c.rgb.blue) };
            FromSpace(s, kAIRGBColorSpace, v, 3);
            return true;
        }
        case kCustomLabColor: {
            const float v[3] = { 100.0f - (100.0f - static_cast<float>(custom.c.lab.l)) * ink,
                                 static_cast<float>(custom.c.lab.a) * ink, static_cast<float>(custom.c.lab.b) * ink };
            FromSpace(s, kAILabColorSpace, v, 3);
            return true;
        }
        }
        return false;
    }

    Suites s_;
};

} // namespace

IPT_REGISTER_MODULE(ColorCopyModule, "color-copy")
