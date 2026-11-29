// The template module, built into test builds, goes through the whole
// module lifecycle: registered at startup, switched on, its menu item, its
// bridge method, its settings, and switched off again with nothing left.
(function () {
    var t = ipt.test("template-module");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("this build has no test hooks, so no template module");

    var modules = (ipt.request("core.listModules").result || {}).modules;
    var template = ipt.find(modules, "template");
    t.check("the template module is registered", template !== null, modules);
    if (!template) return t.finish();
    if (template.enabled) ipt.request("core.setEnabled", { module: "template", enabled: false });
    t.check("it is off by default", template.defaultEnabled === false, template);

    var off = ipt.request("template.runCount");
    t.check("its methods answer moduleOff while it is off",
        off.ok === false && off.error && off.error.code === "moduleOff", off);

    var on = ipt.request("core.setEnabled", { module: "template", enabled: true });
    t.check("it switches on", on.ok === true && on.result.state === "on", on);

    var before = (ipt.request("template.runCount").result || {}).runCount;
    t.check("its bridge method answers while it is on", typeof before === "number", before);
    var ran = ipt.request("test.runMenu", { id: "template.say-hello" });
    t.check("its menu item runs", ran.ok === true && ran.result.ran === true, ran);
    var after = (ipt.request("template.runCount").result || {}).runCount;
    t.check("the item ran once", after === before + 1, { before: before, after: after });

    var log = ipt.readText(info.paths.logFile) || "";
    t.check("its greeting went to the log under its own id",
        log.indexOf(" info template Hello, no document (run " + after + ")") >= 0, info.paths.logFile);

    var bad = ipt.request("core.setSettings", {
        module: "template", patch: { greeting: "a greeting that is far longer than forty characters" } });
    t.check("an invalid value is refused, by path",
        bad.ok === false && bad.error.code === "invalid" && bad.error.path === "greeting", bad);
    var unknown = ipt.request("core.setSettings", { module: "template", patch: { volume: 11 } });
    t.check("an unknown key is refused", unknown.ok === false && unknown.error.path === "volume", unknown);

    var good = ipt.request("core.setSettings", { module: "template", patch: { greeting: "Hi" } });
    t.check("a valid value is saved", good.ok === true && good.result.values.greeting === "Hi", good);
    ipt.request("test.runMenu", { id: "template.say-hello" });
    log = ipt.readText(info.paths.logFile) || "";
    t.check("the module sees the new value at once",
        log.indexOf(" info template Hi, no document (run " + (after + 1) + ")") >= 0, "Hi");
    var saved = ipt.parse(ipt.readText(info.paths.settingsFile) || "{}");
    t.check("settings.json has the new value",
        saved.modules && saved.modules.template && saved.modules.template.settings.greeting === "Hi", saved.modules);

    var reset = ipt.request("core.resetSettings", { module: "template" });
    t.check("reset puts the defaults back", reset.ok === true && reset.result.values.greeting === "Hello", reset);

    var offAgain = ipt.request("core.setEnabled", { module: "template", enabled: false });
    t.check("it switches off", offAgain.ok === true && offAgain.result.state === "off", offAgain);
    var state = ipt.request("test.state").result || { modules: {} };
    t.check("nothing of it is left scheduled",
        state.modules.template && state.modules.template.pendingTasks === 0, state.modules.template);

    var events = (ipt.request("core.poll", { after: 0 }).result || {}).events || [];
    var sawState = false;
    for (var i = 0; i < events.length; i++) {
        if (events[i].topic === "core.moduleStateChanged" && events[i].payload.module === "template") sawState = true;
    }
    t.check("each switch was announced as an event", sawState, events.length);
    return t.finish();
})();
