// Swatch Guard's rules without the SDK: which new swatches a CC Library
// item added as a side effect, and what to do with them. The module reads
// the swatch list and the signals around a change; this decides.
//
// The rule is spike S4's (.claude/spikes/S4-swatch-origin.md): no swatch
// carries a mark of its origin, so a new swatch counts as a library side
// effect only when the last pointer-down before it was in an HTML (CEP)
// panel, within originWindowMs, with no menu command in between, and the
// selection is painted with it afterwards. Everything else is kept.
#pragma once

#include <ipt/Input.h>
#include <ipt/Json.h>

#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace ipt::swatch_guard {

enum class Kind { Process, Global, Spot, Gradient, Pattern, Other };

// From the reader's words: "rgb", "cmyk", "gray", "custom" (with the global
// and spot flags), "gradient", "pattern"; anything else is Other.
Kind KindFrom(std::string_view kind, bool spot);
const char* KindName(Kind kind);

struct Swatch {
    std::string name;
    std::string group;      // "" for the general group
    Kind kind = Kind::Other;
    std::string definition; // as the reader describes paint: rgb 0.1 0.2 0.3, gradient "Name", custom "Name"
};

// What a swatch is known by: name, kind and definition, not its group, so
// moving one between groups does not make it new.
std::string Identity(const Swatch& s);

enum class Action { Quarantine, Remove };

struct Options {
    bool guardColors = true;
    bool guardGradients = true;
    bool guardPatterns = true;
    bool guardSpotColors = false;
    Action action = Action::Quarantine;
    std::string quarantineGroup = "Swatch Guard";
    std::vector<std::string> allowlist;       // glob patterns of names
    std::vector<std::string> protectedGroups; // group names
    int originWindowMs = 1500;
};
Options OptionsFrom(const Json& settings);

// * matches any run, ? one character; letters match either case.
bool GlobMatch(std::string_view pattern, std::string_view text);

// What came before a swatch list change, on one clock (seconds).
struct Signals {
    bool hasPointer = false;
    double pointerAt = 0;
    WindowKind pointerWindow = WindowKind::Other;
    double lastCommandAt = -1; // < 0: none seen
};

// The selection's paint afterwards, described as Swatch::definition is;
// "none" when there is none.
struct Paint {
    std::string fill = "none";
    std::string stroke = "none";
};

enum class Reason {
    Allowlisted,
    ProtectedGroup,
    InQuarantine,   // already in the quarantine group
    NotPaint,       // a kind no art is painted with (none, registration)
    NoPanelClick,   // the last pointer-down was not in an HTML panel
    TooLate,        // longer ago than originWindowMs, or after the change
    CommandBetween, // a menu command ran after the click
    NotPainted,     // the selection is not painted with it
    Library,
};
const char* ReasonName(Reason reason);

struct Decision {
    bool library = false;
    Reason reason = Reason::NoPanelClick;
};

// changeAt: when the swatch list changed, on the Signals clock.
Decision Classify(const Swatch& s, const Signals& signals, double changeAt, const Paint& selection, const Options& o);

// Whether a kind is guarded at all. Spot colors only with guardSpotColors:
// removing one in use turns its art into process color.
bool Guarded(Kind kind, const Options& o);

enum class Step { Keep, Quarantine, Remove };
const char* StepName(Step step);

// What to do with a swatch once it is decided.
Step StepFor(const Swatch& s, const Decision& d, const Options& o);

// The swatches of now that are not known.
std::vector<Swatch> NewSwatches(const std::vector<Swatch>& now, const std::set<std::string>& known);

// Clean Now has no history to go on, so it proposes guarded swatches named
// like a library's sections ("Gradients 1", "Patterns 2", "Colors 3") and
// the person confirms each.
bool LooksLikeLibrary(const Swatch& s);
std::vector<Swatch> Candidates(const std::vector<Swatch>& all, const Options& o);

} // namespace ipt::swatch_guard
