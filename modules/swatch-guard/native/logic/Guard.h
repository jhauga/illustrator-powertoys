// Swatch Guard's rules without the SDK: which new swatches a library added
// as a side effect, and what to do with them. The module reads the swatch
// list and the signals around a change; this decides.
//
// The rule is spike S4's (.claude/spikes/S4-swatch-origin.md): no swatch
// carries a mark of its origin, so a new swatch counts as a library side
// effect only when the last pointer-down before it was in a library's
// panel, within originWindowMs, with no menu command in between, and the
// selection is painted with it afterwards. Two panels count: an HTML (CEP)
// panel, which is what the CC Libraries panel is, and a native panel while
// a swatch library open in a panel holds a swatch of the new one's name and
// kind, with art selected. Everything else is kept.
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

// What a swatch library's swatch and the one it adds to a document share:
// the name and the kind. Not the definition: a library's CMYK color becomes
// RGB in an RGB document (S4, step 16).
std::string LibraryKey(const Swatch& s);

// What came before a swatch list change, on one clock (seconds).
struct Signals {
    bool hasPointer = false;
    double pointerAt = 0;
    WindowKind pointerWindow = WindowKind::Other;
    double lastCommandAt = -1; // < 0: none seen
    // The LibraryKey of every swatch in the swatch libraries open in panels;
    // read only after a click in a native panel.
    std::set<std::string> openLibrarySwatches;
};

// The selection's paint afterwards, described as Swatch::definition is;
// "none" when there is none. With nothing selected it is the paint new art
// would take.
struct Paint {
    std::string fill = "none";
    std::string stroke = "none";
    bool selected = false; // some art is selected
};

enum class Reason {
    Allowlisted,
    ProtectedGroup,
    InQuarantine,   // already in the quarantine group
    NotPaint,        // a kind no art is painted with (none, registration)
    NoPanelClick,    // the last pointer-down was in neither an HTML nor a native panel
    TooLate,         // longer ago than originWindowMs, or after the change
    CommandBetween,  // a menu command ran after the click
    NotInLibrary,    // in a native panel, and no open swatch library holds it
    NothingSelected, // from a swatch library with no art selected: dragged in on purpose
    NotPainted,      // the selection is not painted with it
    Library,         // from the CC Libraries panel (or another HTML panel)
    SwatchLibrary,   // from a swatch library's panel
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
