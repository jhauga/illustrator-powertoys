# S0: SDK Inventory and Build Skeleton

Status, 11-28-26: answered for Windows and Illustrator 30.8.2. The load
check in 31.0.0 moved to P17, and the macOS half waits on a Mac (D11).
`<SDK>` below is the folder `AI_SDK_ROOT` names.

## Question

Do the SDK headers hold every suite, function, notifier and selector the
plan names, under those names? Does a CMake-built empty plugin load in
Illustrator 30.8.2 on Windows (and 30.x on macOS), and in 31.0.0?

## Method

1. A script searched `<SDK>/illustratorapi/` and `<SDK>/samplecode/common/`
   for each identifier the design names, matching suite functions by their
   function-pointer declaration (`(*Name)`) and constants by name. Every miss
   and every uncertain hit was then read in its header.
2. The SDK `ReadMe.txt`, `AITypes.h`, the sample projects
   (`EmptyPanel.vcxproj`, `common/win/AIPluginCommon.props`,
   `common/mac/AIPluginCommon.xcconfig`, `common/mac/Info.plist`) and the
   PiPL tool (`<SDK>/tools/pipl/`) were read for build settings.
3. The Illustrator installs, the registry and the Illustrator 30
   preferences file were read for the host-side questions.
4. The plug-in was built with CMake (`win-x64` preset, Visual Studio 2026,
   MSVC 19.51, Windows SDK 10.0.26100) and inspected with `dumpbin`; its
   PiPL was compared byte for byte with the SDK tool's own output.
5. `tools/dev-install.ps1` installed it into Illustrator 30.8.2, and
   `tools/integration/run.ps1` started Illustrator through
   `Illustrator.Application.30`, ran the `hello` and `suite-check`
   scenarios, and quit it, three times.
6. Not run: the load in 31.0.0. The 2027 `Plug-ins` folder has no
   `illustrator-powertoys` subfolder the owner's account can write to, and
   creating one needs an administrator.

## Data

### Which SDK this is

`<SDK>/Version.txt` reads "Adobe Illustrator SDK Build 84", files dated
10-26-26. `AITypes.h` defines `kPluginInterfaceVersion` as
`kPluginInterfaceVersion31001` ("AI 31.0"), and `kAIVersionLatest` is
`kAIVersion31`. **This is the Illustrator 2027 (31.0) SDK**, although its
folder is named for 2026. The PiPL does not record the host version (its
`ivrs` is the PICA interface, 2), and the samples never compare the host
version with `kPluginInterfaceVersion`. The risk for a 30.x host is a suite
whose version number moved in 31.0: acquiring it would fail in 30.8.2. The
suite versions the plan uses, as this SDK declares them:

| Suite | Version macro | Value |
| --- | --- | --- |
| Menu | `kAIMenuSuiteVersion` | `kAIMenuVersion11` |
| Notifier | `kAINotifierSuiteVersion` | 5 |
| Timer | `kAITimerSuiteVersion` | 6 |
| AppContext | `kAIAppContextSuiteVersion` | 10 |
| Layer | `kAILayerSuiteVersion10` | 13 (marked "Illustrator 12.0") |
| Art | `kAIArtSuiteVersion21` | 21 |
| Dictionary | `kAIDictionarySuiteVersion10` | 10 |
| MatchingArt | `kAIMatchingArtSuiteVersion` | 7 |
| PathStyle | `kAIPathStyleSuiteVersion14` | 14 |
| CustomColor | `kAICustomColorSuiteVersion` | 8 |
| SwatchList | `kAISwatchListSuiteVersion7` | 7 |
| SwatchGroup | `kAISwatchGroupSuiteVersion4` | 4 |
| Pattern | `kAIPatternSuiteVersion10` | 10 |
| Gradient | `kAIGradientSuiteVersion11` | 11 |
| ColorConversion | `kAIColorConversionSuiteVersion` | `kAIColorConversionVersion10` |
| Document | `kAIDocumentSuiteVersion21` | 21 |
| DocumentList | `kAIDocumentListSuiteVersion12` | 12 |
| Undo | `kAIUndoSuiteVersion` | 12 |
| ActionManager | `kAIActionManagerSuiteVersion5` | 5 |
| DocumentView | `kAIDocumentViewSuiteVersion16` | 16 |
| CSXSExtension | `kAICSXSExtensionSuiteVersion` | 4 |

### Identifiers found under the planned names

| Area | Identifiers (header) |
| --- | --- |
| Menus | `AIMenuSuite`, `AddMenuItem`, `AddMenuItemZString`, `AddMenuGroup`, `AddMenuGroupAsSubMenu`, `SetItemCmd`, `GetItemCmd`, `CountMenuItems`, `GetNthMenuItem`, `GetItemText`, `SetItemText`, `EnableItem`, `DisableItem`, `CheckItem` (`AIMenu.h`); `kEditMenuGroup`, `kWindowUtilsMenuGroup` (`AIMenuGroups.h`); `kCallerAIMenu`, `kSelectorAIGoMenuItem`, `kSelectorAIUpdateMenuItem` (`AIMenu.h`) |
| Notifiers | `AINotifierSuite`, `AddNotifier`, `SetNotifierActive`, `kCallerAINotify`, `kSelectorAINotify` (`AINotifier.h`) |
| Timers | `AITimerSuite`, `AddTimer`, `SetTimerActive`, `SetTimerPeriod`, `kCallerAITimer` (`AITimer.h`) |
| App context | `AIAppContextSuite`, `PushAppContext`, `PopAppContext`, `GetPlatformAppWindow` (`AIContext.h`); RAII wrapper `AppContext` (`samplecode/common/includes/AppContext.hpp`) |
| Layers | `AILayerSuite`: `CountLayers`, `GetNthLayer`, `GetFirstLayer`, `GetNextLayer`, `GetPrevLayer`, `InsertLayer`, `InsertLayerAtArt`, `DeleteLayer`, `GetLayerTitle`, `SetLayerTitle`, `SetLayerVisible`, `SetLayerEditable`, `GetLayerColor`, `SetLayerColor`, `GetCurrentLayer`, `SetCurrentLayer`, `GetLayerFirstChild`, `GetLayerIsTemplate` (`AILayer.h`) |
| Art | `AIArtSuite`: `GetFirstArtOfLayer`, `GetDictionary`, `HasDictionary`, `GetArtFirstChild`, `GetArtSibling`, `GetArtPriorSibling`, `GetArtParent`, `GetArtType`, `GetArtName`, `SetArtName`, `GetArtUserAttr`, `SetArtUserAttr`, `ReorderArt`, `ValidArt`, `GetLayerOfArt`, `IsArtLayerGroup`; `kArtHidden`, `kArtLocked`, `kArtSelected` (`AIArt.h`) |
| Other suites | `AIDictionarySuite` (`AIDictionary.h`), `AIMatchingArtSuite` with `GetSelectedArt` (`AIMatchingArt.h`), `AIPathStyleSuite` with `GetPathStyle` and `GetCurrentPathStyle` (`AIPathStyle.h`), `AICustomColorSuite`, `AISwatchListSuite`, `AISwatchGroupSuite` (`AISwatchList.h`), `AIPatternSuite`, `AIGradientSuite`, `AIColorConversionSuite`, `AIDocumentListSuite`, `AIActionManagerSuite` with `PlayActionEvent`, `AIDocumentViewSuite` with `GetDocumentViewBounds`, `AICSXSExtensionSuite`, ATE (`ate/ATESuites.h`, `kTextFrameSuite`) |
| Document | `AIDocumentSuite`: `WriteDocument`, `WriteDocumentWithOptions`, `GetDocumentModified`, `SetDocumentModified`, `GetDocumentFileSpecification`, `GetDocumentFileSpecificationFromHandle`, `RedrawDocument` (`AIDocument.h`) |
| Undo | `AIUndoSuite`: `SetUndoTextUS`, `SetSilent`, `SetKind`, `IsSilent`, `CountTransactions` (`AIUndo.h`) |
| Notifiers by name | `kAIArtSelectionChangedNotifier`, `kAIArtPropertiesChangedNotifier` (`AIArt.h`); `kAIDocumentChangedNotifier`, `...OpenedNotifier`, `...ClosedNotifier`, `...AboutToCloseNotifier`, `...NewNotifier`, `...SavedNotifier`, `...WritePreprocessNotifier`, `...WritePostprocessNotifier` (`AIDocument.h`); `kAILayerSetNotifier`, `kAILayerDeletionNotifier`, `kAILayerOptionsNotifier` (`AILayer.h`); `kAILayerListChangedNotifier` (`AILayerList.h`); `kAISwatchListChangedNotifier` (`AISwatchList.h`); `kAIApplicationShutdownNotifier` (`AIRuntime.h`) |
| Script messages | `kCallerAIScriptMessage` and `struct AIScriptMessage` with `inParam`, `outParam` and `art` (`AIScriptMessage.h`) |
| PlugPlug | `PlugPlugAddEventListener`, `PlugPlugRemoveEventListener`, `PlugPlugDispatchEvent`, `PlugPlugLoadExtension`, `PlugPlugUnloadExtension`, through the wrapper in `samplecode/common/includes/SDKPlugPlug.h` and `source/SDKPlugPlug.cpp`; listener type `csxs::event::EventListenerFn(const Event* const, void* const)`; panel base class `HtmlUIController` |
| Plugin | `SetPluginOptions` and the `kPluginWants...Option` flags (`AIPlugin.h`); residency through `Plugin::LockPlugin` and `fLockCount` (`samplecode/common/includes/Plugin.hpp`) |

### Renamed

| Planned name | Real name | Where |
| --- | --- | --- |
| `kPreferencesMenuGroup` | `kPrefsMenuGroup` ("Preferences") | `AIMenuGroups.h` |
| `SetLayerPrintable` | `SetLayerPrinted`, with `GetLayerPrinted` | `AILayer.h` |
| `kSelectorAIStartupPlugin` | `kSPInterfaceCaller` with `kSPInterfaceStartupSelector` ("Startup") | `pica_sp/SPInterf.h` |
| `kSelectorAIPostStartupPlugin` | `kSPInterfacePostStartupSelector` ("Post Startup"); the samples instead run post-startup work on `kAIApplicationStartedNotifier` (`AIRuntime.h`) | `pica_sp/SPInterf.h`, `samplecode/common/source/Plugin.cpp` |
| `kSelectorAIShutdownPlugin` | `kSPInterfaceShutdownSelector` ("Shutdown"); the samples also use `kAIApplicationShutdownNotifier` for work before shutdown | `pica_sp/SPInterf.h` |
| Undo modes (verify) | `AIUndoContextKind`: `kAIStandardUndoContext`, `kAISilentUndoContext`, `kAIAppendUndoContext`, set with `SetKind` or `SetSilent` | `AIUndo.h` |
| Undo and redo signals | `kAIUndoCommandPreNotifierStr` and `kAIUndoCommandPostNotifierStr` ("AI Command Notifier: Before Undo" and "After Undo"), the same for Redo; also `kAIUndoNewTransaction` and three other undo-stack notifiers | `AIMenuCommandNotifiers.h`, `AIUndo.h` |
| Application activated | `kAIApplicationActivatedNotifier` and `kAIApplicationDeactivatedNotifier` (declared as `const char* const`, not `#define`) | `AIRuntime.h` |
| `GetLastLayer` | Not in `AILayerSuite`; it is `AILayerListSuite::GetLastLayer`. The bottom top-level layer is `GetNthLayer(count - 1)` | `AILayerList.h` |

### Missing

| Planned | Finding | Consequence |
| --- | --- | --- |
| A layer move call | `AILayerSuite` has no reorder or move; `InsertLayer` only creates. `AIArtSuite::ReorderArt` moves art, and a layer's art is its layer group (`GetFirstArtOfLayer`, `IsArtLayerGroup`), but whether reordering that group moves the layer is untested | Bottom Cue: delete and re-insert the empty marker, as the design already allowed; P9 (or S6) tests `ReorderArt` on the layer group |
| A setter for the document's file | No `SetDocumentFileSpecification`; only the two getters | S5 fallback A ("restore the file specification explicitly") is not available. `WriteDocument` is documented as writing "the current document to a file without modifying the document or changing its modification status", so fallback A should not be needed |
| A script message selector constant | None: the selector is the string the script passes to `app.sendScriptMessage(pluginName, selector, input)`, compared by the plugin (the `ScriptMessage` sample) | `ipt.request` is our own selector string; the plugin name is the PiPL name |

### Found on the way

- **Swatch notifiers**: besides `kAISwatchListChangedNotifier`, there are
  `kAISwatchListChangedInternallyNotifier`, `kAICreateNewSwatchNotifier`,
  `kAIDeleteSwatchNotifier`, `kAIDocSwatchesSelectionChangedNotifier`,
  `kAISwatchReplaceColorNotifier` and `kAISwatchLibraryDialogChangedNotifier`
  (`AISwatchList.h`), and `kAISwatchLibraryChangedNotifier`
  (`AISwatchLibraries.h`). Input for S4.
- **Copy writes**: `kAIDocumentWriteCopyOnDiskCompleteNotifier` and
  `...FailedNotifier`, beside `kAIDocumentWriteOnDiskCompleteNotifier` and
  `...FailedNotifier` (`AIDocument.h`). Input for S5 and Snapshot Saver.
- **`WriteDocument` writes the current document only**, so Snapshot Saver
  cannot target a background document without making it current (S5).
  `WriteDocumentWithOptions` takes format options and an options dictionary,
  where PDF compatibility may be set (S5).
- **Windows on ARM64**: every sample project has `ARM64` configurations next
  to `x64`, so the SDK supports building for ARM64.

### Build settings from the samples

**Windows** (`EmptyPanel.vcxproj` Release x64 with
`common/win/AIPluginCommon.props`):

| Setting | Value |
| --- | --- |
| Toolset | `v143`; the README asks for Visual Studio 2022 version 17 or later |
| Output | DLL with the `.aip` extension; exports from `common/win/PluginMain.def` (`EXPORTS PluginMain`) |
| C++ | `/std:c++17`, RTTI on, `/Zc:sizedDealloc-`, `/Zc:wchar_t-` (wchar_t not a built-in type) |
| Runtime | `MultiThreadedDLL` (`/MD`) |
| Other compiler | Unicode character set, warning level 4, 8-byte struct packing (`/Zp8`), string pooling, function-level linking, PREfast on, `pragma.h` force-included |
| Defines | `WIN_ENV`, `_WINDOWS`, `NDEBUG` |
| Linker | subsystem Windows, `RandomizedBaseAddress` false, no debug information in Release |
| Includes | `illustratorapi/{adm,ate,illustrator,illustrator/actions,illustrator/legacy,pica_sp}`, `samplecode/common/includes`, `samplecode/common/win` |
| SDK sources compiled in | `illustratorapi/illustrator/IAIUnicodeString.cpp`, `IAIStringFormatUtils.cpp`; `samplecode/common/source/{AppContext,Main,Plugin,Suites,...}.cpp` |
| Resources | an `.rc` that includes `common/win/VersionInfo.rc` and the line `plugin pipl "plugin.pipl"`; the samples' `.rc` includes the MFC header `afxres.h`, which an `.rc` of our own can replace with `winres.h` |
| PiPL | pre-build `python <SDK>/tools/pipl/create_pipl.py -input "[{\"name\":\"<PluginName>\",\"entry_point\":\"PluginMain\"}]"`, which always writes `plugin.pipl` in the current directory (`-output` is ignored) |

**macOS** (`common/mac/AIPluginCommon.xcconfig`, `Info.plist`):

| Setting | Value |
| --- | --- |
| Tools | Xcode 15.2 on macOS 12.5 or later (README) |
| Target | deployment target macOS 12.0, `ARCHS_STANDARD` (arm64 and x86_64) |
| C++ | `c++17`, `libc++`, sources compiled as Objective-C++ |
| Bundle | `WRAPPER_EXTENSION = aip`; `CFBundlePackageType` `ARPI`, `CFBundleSignature` `ART5`; bundle id prefix `com.adobe.illustrator.plugins` in the samples |
| PiPL | `python3 create_pipl.py ...` before the build, then `plugin.pipl` copied to `<Name>.aip/Contents/Resources/pipl/plugin.pipl` |
| Linker | `-ld_classic`, `ONLY_LINK_ESSENTIAL_SYMBOLS = YES` |
| Prefix header | `samplecode/common/includes/IllustratorSDK<Configuration>.pch` |

### The build

| Check | Result |
| --- | --- |
| Configure, `win-x64` | Clean with CMake 4.3.1 (Visual Studio's bundled copy) and the "Visual Studio 18 2026" generator; the SDK reported as API 31.0 |
| Compile | No errors and no warnings at `/W4`, as C++20, with the SDK headers included under `/permissive-` (implied by C++20) |
| Link | Needs `IAIUnicodeString.cpp` and two globals: `sAIUnicodeString` and `sSPBlocks` (`SPBlocksSuite`, for `ai::AutoBuffer`). `IAIUnicodeString.cpp` already defines `ai::SPAlloc`, so `IAIAutoBuffer.cpp` must not be added (duplicate symbols) |
| Output | `build/win-x64/Release/IllustratorPowerToys.aip`, 140 KB; one export, `PluginMain`; imports only system DLLs and the VC++ runtime (`MSVCP140`, `VCRUNTIME140`, `VCRUNTIME140_1`, present in System32) |
| PiPL | `cmake/pipl.py` writes the same 120 bytes as `<SDK>/tools/pipl/create_pipl.py`; it writes in binary mode, where the SDK tool writes through a text-mode file |
| `logic-only` preset | Configures, builds and passes `ctest` with no SDK; Catch2 v3.8.1 comes in through `FetchContent` |

### The load in Illustrator 30.8.2

| Check | Result |
| --- | --- |
| Start | Illustrator 30.8.2 answered COM after 15 to 18 s; the plug-in's startup line followed within the same second: `startup 1.0.0-alpha.0.0.0 host 30.8.2 windows sdk-api 31.0` |
| `core.hello` | 11 of 11 checks: protocol 1, `coreVersion` equal to `VERSION`, `hostVersion` 30.8.2 matching `app.version`, platform `windows`, safe mode off, id and client echoed; an unknown method, a malformed request and protocol version 2 each refused with their codes |
| `core.suiteCheck` | All 23 suites acquired at this SDK's versions: Menu 11, Notifier 5, Timer 6, AppContext 10, Layer 13, Art 21, Dictionary 10, MatchingArt 7, PathStyle 14, CustomColor 8, SwatchList 7, SwatchGroup 4, Pattern 10, Gradient 11, ColorConversion 10, Document 21, DocumentList 12, Undo 12, ActionManager 5, DocumentView 16, CSXSExtension 4, Runtime 14, UnicodeString 10 |
| Quit | `Quit()` through COM; the plug-in logged `shutdown` and the process exited |
| Residency | The plug-in holds an `SPAccess` reference to itself from startup, so it stays loaded for script messages with no panel open |

### Host checks on Windows

| Question | Answer |
| --- | --- |
| Illustrator 2026 | 30.8.2 at `C:\Program Files\Adobe\Adobe Illustrator 2026`; 2027 is 31.0.0 beside it |
| CEP | `PlugPlugOwl.dll` 12.1.1.3 and `CEPHtmlEngine.exe` 12.1.1, so CSXS 12; the debug key is `HKCU\Software\Adobe\CSXS.12` (present, `PlayerDebugMode` unset) |
| Registry key for the installer | `HKLM\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\ILST_30_8_2` and `ILST_31_0`, with `DisplayName`, `DisplayVersion` and `InstallLocation`. `App Paths\Illustrator.exe` points at the newest install (2027), so it is no help in choosing a version |
| Additional Plug-ins Folder | The Illustrator 30 preferences file still carries `/loadAdditionalPlugins 0`, so the preference appears to exist; not checked in the UI. Not needed for development here: the `Plug-ins\illustrator-powertoys` folder is writable by the owner's account |

## Answer

**Pass, on Windows.** Every identifier the plan names exists, under its
planned name or a recorded replacement, except a layer move call and a
setter for the document's file, and both have workarounds. A CMake-built
plug-in loads in Illustrator 30.8.2 and answers `core.hello` through COM.
Built against the 31.0 SDK, it is handed every suite the plan uses at 31.0
versions by 30.8.2, so the build stays on this SDK (decision D15's default).
The fallback (copying a sample's project, D2 B) is not needed.

Still open: the load in 31.0.0, moved to P17 with the full build, once the
2027 plug-in folder is writable; and every macOS row, when a Mac is
available (D11).

## Design Notes for Later Phases

- **C++ standard.** The samples build as C++17, but the SDK headers compile
  cleanly as C++20, so the build uses C++20 and the module interface's designated
  initializers (`{ .id = ... }`) stay.
- **`/Zc:wchar_t-` in the plug-in target** means plug-in code avoids
  `std::filesystem` and `std::wstring`, whose compiled parts in the C++
  runtime expect a built-in `wchar_t`. Paths are UTF-8 `std::string`; Windows
  code converts at the Win32 call (`core/platform/Paths.h`). The logic
  library and the tests build with the default `wchar_t`, so `core/lib`
  interfaces never take `wchar_t`.
- **Match the samples' ABI settings**: `/Zc:wchar_t-`, `/Zp8` and `/MD`
  affect what crosses into SDK code (`ai::UnicodeString`), so they are kept.
  `RandomizedBaseAddress` false is not an ABI setting; P1 leaves ASLR on
  unless the plugin fails to load with it.
- **Undo modes** map to `AIUndoContextKind`: `Normal` to
  `kAIStandardUndoContext`, `Silent` to `kAISilentUndoContext`,
  `MergeWithUser` to `kAIAppendUndoContext`. S6 confirms how each behaves.
- **Settings reload on activation** uses `kAIApplicationActivatedNotifier`.
