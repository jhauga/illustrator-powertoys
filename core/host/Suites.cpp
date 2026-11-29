#include "host/Suites.h"

extern "C" {
AIUnicodeStringSuite* sAIUnicodeString = nullptr;
SPBlocksSuite* sSPBlocks = nullptr;
AIFilePathSuite* sAIFilePath = nullptr;
}

namespace ipt::host {

template <typename T>
SPErr Suites::Acquire(const char* name, ai::int32 version, T*& out) {
    const void* suite = nullptr;
    const SPErr error = basic_->AcquireSuite(name, version, &suite);
    if (error) {
        out = nullptr;
        return error;
    }
    out = static_cast<T*>(const_cast<void*>(suite));
    acquired_[{ name, version }] = suite;
    return kNoErr;
}

SPErr Suites::AcquireCore(SPBasicSuite* basic, std::string& failedSuite) {
    basic_ = basic;
    struct Step {
        const char* name;
        ai::int32 version;
        SPErr (*acquire)(Suites&, const char*, ai::int32);
    };
#define IPT_STEP(field, type, name, version)                                                            \
    { name, version, [](Suites& s, const char* n, ai::int32 v) { return s.Acquire<type>(n, v, field); } }
    const Step steps[] = {
        IPT_STEP(s.core_.access, SPAccessSuite, kSPAccessSuite, kSPAccessSuiteVersion),
        IPT_STEP(sSPBlocks, SPBlocksSuite, kSPBlocksSuite, kSPBlocksSuiteVersion),
        IPT_STEP(sAIUnicodeString, AIUnicodeStringSuite, kAIUnicodeStringSuite, kAIUnicodeStringSuiteVersion),
        IPT_STEP(sAIFilePath, AIFilePathSuite, kAIFilePathSuite, kAIFilePathSuiteVersion),
        IPT_STEP(s.core_.runtime, AIRuntimeSuite, kAIRuntimeSuite, kAIRuntimeSuiteVersion),
        IPT_STEP(s.core_.appContext, AIAppContextSuite, kAIAppContextSuite, kAIAppContextSuiteVersion),
        IPT_STEP(s.core_.menu, AIMenuSuite, kAIMenuSuite, kAIMenuSuiteVersion),
        IPT_STEP(s.core_.notifier, AINotifierSuite, kAINotifierSuite, kAINotifierSuiteVersion),
        IPT_STEP(s.core_.timer, AITimerSuite, kAITimerSuite, kAITimerSuiteVersion),
        IPT_STEP(s.core_.undo, AIUndoSuite, kAIUndoSuite, kAIUndoSuiteVersion),
        IPT_STEP(s.core_.document, AIDocumentSuite, kAIDocumentSuite, kAIDocumentSuiteVersion),
        IPT_STEP(s.core_.documentList, AIDocumentListSuite, kAIDocumentListSuite, kAIDocumentListSuiteVersion),
        IPT_STEP(s.core_.layer, AILayerSuite, kAILayerSuite, kAILayerSuiteVersion),
        IPT_STEP(s.core_.art, AIArtSuite, kAIArtSuite, kAIArtSuiteVersion),
        IPT_STEP(s.core_.dictionary, AIDictionarySuite, kAIDictionarySuite, kAIDictionarySuiteVersion),
    };
#undef IPT_STEP
    for (const Step& step : steps) {
        const SPErr error = step.acquire(*this, step.name, step.version);
        if (error) {
            failedSuite = std::string(step.name) + " v" + std::to_string(step.version);
            ReleaseAll();
            return error;
        }
    }
    return kNoErr;
}

const void* Suites::Get(const char* name, ai::int32 version) {
    if (!basic_ || !name) return nullptr;
    const auto key = std::make_pair(std::string(name), version);
    if (const auto it = acquired_.find(key); it != acquired_.end()) return it->second;
    const void* suite = nullptr;
    if (basic_->AcquireSuite(name, version, &suite) != kNoErr) return nullptr;
    acquired_[key] = suite;
    return suite;
}

void Suites::ReleaseAll() {
    if (basic_) {
        for (const auto& [key, suite] : acquired_) {
            (void)suite;
            basic_->ReleaseSuite(key.first.c_str(), key.second);
        }
    }
    acquired_.clear();
    core_ = CoreSuites{};
    sAIUnicodeString = nullptr;
    sSPBlocks = nullptr;
    sAIFilePath = nullptr;
}

} // namespace ipt::host
