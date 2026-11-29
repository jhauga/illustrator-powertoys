// The performance budgets that no module's own scenario measures: the plug-in's
// time at Illustrator's start (under 300 ms), Layers Bottom Cue's check
// after a layer change with 1,000 layers (under 20 ms), Swatch Guard's diff
// with 2,000 swatches (under 20 ms), and the input hook's time for each
// wheel event (under 50 microseconds). Each module is switched on for its
// part and off again. In steps, so Illustrator idles between them.
(function () {
    var t = ipt.test("budgets");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("the budgets read test hooks");
    var step = typeof IPT_STEP === "number" ? IPT_STEP : 0;
    var carry = typeof IPT_CARRY === "object" && IPT_CARRY ? IPT_CARRY : {};

    function enable(id, on) {
        return ipt.request("core.setEnabled", { module: id, enabled: on });
    }
    function state(method) {
        return ipt.request(method).result || {};
    }
    function find(name) {
        for (var i = 0; i < app.documents.length; i++) if (app.documents[i].name === name) return app.documents[i];
        return null;
    }

    if (step === 0) {
        var startup = (state("test.state")).startup || {};
        t.attach("startup", startup);
        t.check("the plug-in's own time at startup is under 300 ms", startup.pluginMs + startup.startedMs < 300, startup);
        var doc = app.documents.add(DocumentColorSpace.RGB);
        for (var i = 1; i < 1000; i++) doc.layers.add().name = "Layer " + (i + 1);
        enable("layers-bottom-cue", true);
        return t.next(2000, { doc: doc.name, startup: startup });
    }

    var d = find(carry.doc);
    if (!d) {
        t.check("the scenario's document is still open", false, carry);
        return t.finish();
    }
    app.activeDocument = d;

    if (step === 1) {
        var bc = state("layers-bottom-cue.state");
        if (!(bc.stats && bc.stats.checked > 0)) {
            var again = t.again(500, carry, 20);
            if (again) return again;
        }
        d.layers.add().name = "Budget"; // a layer change
        return t.next(1500, { doc: carry.doc, startup: carry.startup, checked: bc.stats ? bc.stats.checked : 0 });
    }

    if (step === 2) {
        var cue = state("layers-bottom-cue.state").stats || {};
        if (!(cue.checked > carry.checked)) {
            var wait = t.again(500, carry, 20);
            if (wait) return wait;
        }
        t.attach("bottomCue", cue);
        t.check("Bottom Cue's check with 1,000 layers is under 20 ms", cue.lastLayers >= 1000 && cue.lastCheckMs < 20, cue);
        enable("layers-bottom-cue", false);
        enable("swatch-guard", true);
        for (var s = 0; s < 2000; s++) {
            var c = new RGBColor();
            c.red = s % 256;
            c.green = (s * 7) % 256;
            c.blue = (s * 13) % 256;
            var sw = d.swatches.add();
            sw.name = "Budget " + s;
            sw.color = c;
        }
        return t.next(2000, { doc: carry.doc, startup: carry.startup, bottomCue: cue });
    }

    if (step === 3) {
        var before = state("swatch-guard.state");
        if (!before.baselined) {
            var later = t.again(500, carry, 20);
            if (later) return later;
        }
        var one = d.swatches.add();
        one.name = "Budget last";
        return t.next(1500, { doc: carry.doc, startup: carry.startup, bottomCue: carry.bottomCue, diffs: (before.stats || {}).diffs || 0 });
    }

    if (step === 4) {
        var sg = state("swatch-guard.state").stats || {};
        if (!(sg.diffs > carry.diffs)) {
            var more = t.again(500, carry, 20);
            if (more) return more;
        }
        t.attach("swatchGuard", sg);
        t.check("Swatch Guard's diff with 2,000 swatches is under 20 ms", sg.lastSwatches >= 2000 && sg.lastDiffMs < 20, sg);
        enable("swatch-guard", false);
        enable("scroll-boost", true);
        for (var w = 0; w < 40; w++) ipt.request("test.wheel", { window: "document", delta: w % 2 ? 120 : -120 });
        return t.next(1000, { doc: carry.doc, startup: carry.startup, bottomCue: carry.bottomCue, swatchGuard: sg });
    }

    var input = state("test.input");
    var cost = input.wheelCost || {};
    // Each step's data starts afresh: the earlier numbers come in the carry.
    t.attach("startup", carry.startup);
    t.attach("bottomCue", carry.bottomCue);
    t.attach("swatchGuard", carry.swatchGuard);
    t.attach("wheelCost", cost);
    t.check("the hook's time for each wheel event is under 50 microseconds", cost.events >= 20 && cost.meanUs < 50, cost);
    enable("scroll-boost", false);
    d.close(SaveOptions.DONOTSAVECHANGES);
    return t.finish();
})();
