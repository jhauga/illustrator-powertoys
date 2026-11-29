// The SDK suites the core itself uses, acquired at startup and released at
// shutdown, and a cache for the suites modules ask for through ctx.Host().
#pragma once

#include "AITypes.h"
#include "AIContext.h"
#include "SPAccess.h"
#include "SPBasic.h"
#include "SPBlocks.h"
#include "AIArt.h"
#include "AIDictionary.h"
#include "AIDocument.h"
#include "AIFilePath.h"
#include "AIDocumentList.h"
#include "AILayer.h"
#include "AIMenu.h"
#include "AINotifier.h"
#include "AIRuntime.h"
#include "AITimer.h"
#include "AIUndo.h"
#include "AIUnicodeString.h"

#include <map>
#include <string>
#include <utility>

namespace ipt::host {

struct CoreSuites {
    SPAccessSuite* access = nullptr;
    AIAppContextSuite* appContext = nullptr;
    AIRuntimeSuite* runtime = nullptr;
    AIMenuSuite* menu = nullptr;
    AINotifierSuite* notifier = nullptr;
    AITimerSuite* timer = nullptr;
    AIUndoSuite* undo = nullptr;
    AIDocumentSuite* document = nullptr;
    AIDocumentListSuite* documentList = nullptr;
    AILayerSuite* layer = nullptr;
    AIArtSuite* art = nullptr;
    AIDictionarySuite* dictionary = nullptr;
};

class Suites {
public:
    // Acquires every core suite; on failure releases what it got and returns
    // the error, with the suite's name in failedSuite.
    SPErr AcquireCore(SPBasicSuite* basic, std::string& failedSuite);
    void ReleaseAll();

    const CoreSuites& Core() const { return core_; }
    SPBasicSuite* Basic() const { return basic_; }

    // For ctx.Host(): acquired once, kept until shutdown, null when refused.
    const void* Get(const char* name, ai::int32 version);

private:
    template <typename T>
    SPErr Acquire(const char* name, ai::int32 version, T*& out);

    SPBasicSuite* basic_ = nullptr;
    CoreSuites core_;
    std::map<std::pair<std::string, ai::int32>, const void*> acquired_;
};

} // namespace ipt::host

// ai::UnicodeString (IAIUnicodeString.cpp), and the SPBlocks-backed buffers it
// allocates, call through these pointers; Suites sets them.
extern "C" {
extern AIUnicodeStringSuite* sAIUnicodeString;
extern SPBlocksSuite* sSPBlocks;
extern AIFilePathSuite* sAIFilePath; // ai::FilePath (IAIFilePath.cpp)
}
