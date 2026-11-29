// Scroll Boost on Windows: wheel messages posted to Illustrator's own
// canvas and panel windows (no real mouse or key is used) come out of the
// core's input hook scaled as the settings say, the window under them is
// classified by window-classes.json, and switching off removes the hook.
(function () {
    var t = ipt.test("scroll-boost");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("wheel messages are posted through a test hook");
    if (info.platform !== "windows") return t.skip("posting wheel messages is Windows only");
    var carry = IPT_CARRY || { phase: "start" };

    function input() {
        return ipt.request("test.input").result || {};
    }
    function post(window, delta, modifiers) {
        var r = ipt.request("test.wheel", { window: window, delta: delta, modifiers: modifiers || [] });
        t.check("a wheel message is posted to the " + window, r.ok === true, r);
    }
    // The records since a count of wheels, in order.
    function since(count) {
        var s = input();
        var recent = s.recent || [];
        var fresh = s.wheels - count;
        return fresh > 0 ? recent.slice(Math.max(0, recent.length - fresh)) : [];
    }
    function go(phase, more) {
        var next = { phase: phase };
        for (var k in more) if (more.hasOwnProperty(k)) next[k] = more[k];
        return t.next(800, next);
    }

    if (carry.phase === "start") {
        ipt.request("core.resetSettings", { module: "scroll-boost" });
        var on = ipt.request("core.setEnabled", { module: "scroll-boost", enabled: true });
        t.check("Scroll Boost is on", on.ok === true && on.result.state === "on", on);
        var s = input();
        t.check("the core's input hook is in", s.running === true, s);
        t.check("with the window rules", s.rules === 8, s);
        var doc = app.documents.add(DocumentColorSpace.RGB);
        var start = input().wheels;
        post("panel", 120, ["Ctrl"]);
        post("panel", 120, []);
        post("canvas", 120, ["Ctrl"]);
        return go("defaults", { doc: doc.name, start: start });
    }

    if (carry.phase === "defaults") {
        var got = since(carry.start);
        t.attach("defaults", got);
        t.check("three wheel events went through the hook", got.length === 3, got);
        if (got.length === 3) {
            t.check("over a panel with Ctrl held: twice as far", got[0].window === "panel" && got[0].applied === 240, got[0]);
            t.check("and Ctrl is taken off, so the panel scrolls plainly", got[0].removed === 1, got[0]);
            t.check("over a panel without the key: unchanged", got[1].window === "panel" && got[1].applied === 120, got[1]);
            t.check("over the document: unchanged by default", got[2].window === "canvas" && got[2].applied === 120, got[2]);
        }
        ipt.request("core.setSettings", { module: "scroll-boost", patch: { scope: "everywhere", multiplier: 3 } });
        var start = input().wheels;
        post("canvas", 120, ["Ctrl"]);
        post("canvas", -120, ["Ctrl"]);
        return go("everywhere", { doc: carry.doc, start: start });
    }

    if (carry.phase === "everywhere") {
        var all = since(carry.start);
        t.attach("everywhere", all);
        t.check("with Everywhere, the document is boosted too, both ways", all.length === 2 &&
            all[0].applied === 360 && all[1].applied === -360, all);
        var off = ipt.request("core.setEnabled", { module: "scroll-boost", enabled: false });
        t.check("switching off works", off.ok === true && off.result.state === "off", off);
        t.check("and removes the hook", input().running === false, input());
        var start = input().wheels;
        ipt.request("test.wheel", { window: "panel", delta: 120, modifiers: ["Ctrl"] });
        return go("off", { doc: carry.doc, start: start });
    }

    if (carry.phase === "off") {
        t.check("with the hook out, nothing goes through it", since(carry.start).length === 0, since(carry.start));
        ipt.request("core.resetSettings", { module: "scroll-boost" });
        for (var i = 0; i < app.documents.length; i++) {
            if (app.documents[i].name === carry.doc) {
                app.documents[i].close(SaveOptions.DONOTSAVECHANGES);
                break;
            }
        }
        return t.finish();
    }
    t.check("a phase this scenario knows", false, carry);
    return t.finish();
})();
