// launch: crash-sentinel
// A start that finds the previous start's sentinel still in place (as after
// a crash) enables no module, and says why, until asked to leave safe mode.
(function () {
    var t = ipt.test("safe-mode");

    var hello = ipt.request("core.hello").result || {};
    t.check("the start is in safe mode, because of the sentinel",
        hello.safeMode === true && hello.safeModeReason === "crash", hello);

    var modules = (ipt.request("core.listModules").result || {}).modules || [];
    var on = [];
    for (var i = 0; i < modules.length; i++) {
        if (modules[i].state === "on") on.push(modules[i].id);
    }
    t.check("no module is on", on.length === 0, on);

    var info = ipt.request("core.getInfo").result || {};
    if (info.testHooks) {
        var state = ipt.request("test.state").result || {};
        // Written, not still there: it comes away ten seconds after the first
        // idle tick, which can be before this runs.
        t.check("this start wrote its own sentinel", state.sentinelWritten === true, state);
    }

    var left = ipt.request("core.leaveSafeMode");
    t.check("leaving safe mode is allowed", left.ok === true && left.result.wasInSafeMode === true, left);
    t.check("afterwards the core is out of safe mode", (ipt.request("core.hello").result || {}).safeMode === false, null);
    return t.finish();
})();
