// settings.json is written at startup, in the per-user folder, whole: the
// core's defaults and an entry for every module.
(function () {
    var t = ipt.test("settings-file");

    var info = ipt.request("core.getInfo");
    t.check("core.getInfo succeeds", info.ok === true, info);
    var paths = (info.result || {}).paths || {};
    t.check("settings live in the per-user illustrator-powertoys folder",
        /illustrator-powertoys[\\\/]settings\.json$/.test(paths.settingsFile || ""), paths.settingsFile);

    var text = ipt.readText(paths.settingsFile);
    t.check("settings.json exists", text !== null, paths.settingsFile);
    var doc = null;
    try {
        doc = ipt.parse(text);
    } catch (e) {
        doc = null;
    }
    t.check("settings.json is a JSON object", doc !== null && typeof doc === "object", text);
    doc = doc || {};
    t.check("fileVersion is 1", doc.fileVersion === 1, doc.fileVersion);
    t.check("the core section is written whole",
        doc.core && typeof doc.core.logLevel === "string" && typeof doc.core.showWelcome === "boolean" &&
        typeof doc.core.allowUntestedHosts === "boolean", doc.core);

    var modules = ((ipt.request("core.listModules").result) || {}).modules || [];
    var missing = [];
    for (var i = 0; i < modules.length; i++) {
        var entry = (doc.modules || {})[modules[i].id];
        if (!entry || typeof entry.enabled !== "boolean" || entry.settingsVersion !== modules[i].settingsVersion ||
            typeof entry.settings !== "object") {
            missing.push(modules[i].id);
        }
    }
    t.check("every module has an entry with its settings", missing.length === 0, missing);

    var core = ipt.request("core.getSettings", { module: "core" });
    t.check("core.getSettings returns values and defaults",
        core.ok === true && core.result.defaults.logLevel === "info" && core.result.defaults.theme === "followIllustrator",
        core);
    t.attach("settingsFile", paths.settingsFile);
    return t.finish();
})();
