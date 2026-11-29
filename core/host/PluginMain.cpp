// The plug-in's entry point. Illustrator sends every message to PluginMain;
// each is handed to the Plugin, and no exception gets back to Illustrator.

#include "host/Plugin.h"

#include "AIMenu.h"
#include "AINotifier.h"
#include "AIScriptMessage.h"
#include "AITimer.h"
#include "SPInterf.h"

#include <cstring>

extern "C" ASAPI ASErr PluginMain(char* caller, char* selector, void* message) {
    using ipt::host::Plugin;
    Plugin& plugin = Plugin::Get();
    try {
        if (std::strcmp(caller, kSPInterfaceCaller) == 0) {
            if (std::strcmp(selector, kSPInterfaceStartupSelector) == 0) {
                return plugin.Startup(static_cast<SPInterfaceMessage*>(message));
            }
            if (std::strcmp(selector, kSPInterfaceShutdownSelector) == 0) return plugin.Shutdown();
            return kNoErr;
        }
        if (!plugin.Started()) return kNoErr;
        if (std::strcmp(caller, kCallerAIMenu) == 0) return plugin.OnMenu(selector, static_cast<AIMenuMessage*>(message));
        if (std::strcmp(caller, kCallerAINotify) == 0) return plugin.OnNotifier(static_cast<AINotifierMessage*>(message));
        if (std::strcmp(caller, kCallerAITimer) == 0) return plugin.OnTimer(static_cast<AITimerMessage*>(message));
        if (std::strcmp(caller, kCallerAIScriptMessage) == 0) {
            return plugin.OnScriptMessage(selector, static_cast<AIScriptMessage*>(message));
        }
    } catch (const std::exception& e) {
        plugin.Log(ipt::LogLevel::Error, "core", std::string("unexpected exception handling ") + caller + ": " + e.what());
    } catch (...) {
        plugin.Log(ipt::LogLevel::Error, "core", std::string("unexpected exception handling ") + caller);
    }
    return kNoErr;
}
