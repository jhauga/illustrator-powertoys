// Once open, the settings window talks to the core over CSXS: core.hello,
// then the module list, the core's info and its settings, all answered.
// The scenario opens the window itself and counts only what came after.
(function () {
    var t = ipt.test("window-roundtrip");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("the bridge counters are a test hook");

    function bridge() {
        return (ipt.request("test.state").result || {}).bridge || {};
    }

    if (!IPT_CARRY) {
        var before = bridge();
        var opened = ipt.request("core.openWindow", { window: "settings" });
        t.check("the settings window opens", opened.ok === true && opened.result.opened === true, opened);
        return t.next(1000, { by: before.byMethod || {}, fromWindow: (before.byClient || {}).settings || 0 });
    }

    var now = bridge();
    var by = now.byMethod || {};
    function since(method) {
        return (by[method] || 0) - (IPT_CARRY.by[method] || 0);
    }
    var fromWindow = ((now.byClient || {}).settings || 0) - IPT_CARRY.fromWindow;
    var all = since("core.hello") >= 1 && since("core.listModules") >= 1 && since("core.getInfo") >= 1 &&
        since("core.getSettings") >= 1 && fromWindow >= 4;
    if (!all) {
        var later = t.again(1000, IPT_CARRY, 90);
        if (later) return later;
    }

    t.check("the core listens over CSXS", now.listening === true, now);
    t.check("core.hello arrived over CSXS", since("core.hello") >= 1, by);
    t.check("then the module list, the info and the settings",
        since("core.listModules") >= 1 && since("core.getInfo") >= 1 && since("core.getSettings") >= 1, by);
    t.check("all from the settings window", fromWindow >= 4, now.byClient);
    t.check("every request was answered", now.responses >= now.requests && now.requests > 0, now);
    t.attach("bridge", now);
    return t.finish();
})();
