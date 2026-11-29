// Swatch Guard, end to end. Swatches a script adds on purpose are kept. A
// swatch added right after a click in an HTML panel and painted onto the
// selection, which is what applying a CC Library gradient does (S4), moves
// into the Swatch Guard group; one Undo takes back the move, and Undo Last
// Cleanup brings it back. The remove action removes
// one, and Undo Last Cleanup makes it again. The allowlist, spot colors and
// the time window keep theirs, and Clean Now's list can be cleaned. The
// panel click is test.pointer: a real one needs the person's own library.
// A script's swatch changes are only noticed once Illustrator has taken in
// the whole call, which can be over a second later, so the window after a
// click is 3 s here (people's clicks came 0.4 s before theirs, S4). In
// phases, since every cleanup happens at idle time. Switched off, a library
// apply is left as it is, and the module keeps no timer.
(function () {
    var t = ipt.test("swatch-guard");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("test.pointer is a test hook");
    var carry = IPT_CARRY || { phase: "start" };
    var GROUP = "Swatch Guard";

    function state() {
        var r = ipt.request("swatch-guard.state");
        if (!r.ok || !r.result || !r.result.stats) {
            t.check("swatch-guard.state answers", false, r);
            return { stats: {}, decisions: [] };
        }
        return r.result;
    }
    function settings(patch) {
        return ipt.request("core.setSettings", { module: "swatch-guard", patch: patch });
    }
    function findDoc(name) {
        for (var i = 0; i < app.documents.length; i++) {
            if (app.documents[i].name === name) return app.documents[i];
        }
        return null;
    }
    function swatch(doc, name) {
        for (var i = 0; i < doc.swatches.length; i++) {
            if (doc.swatches[i].name === name) return doc.swatches[i];
        }
        return null;
    }
    function inGroup(doc, name) {
        for (var g = 0; g < doc.swatchGroups.length; g++) {
            if (doc.swatchGroups[g].name !== GROUP) continue;
            var all = doc.swatchGroups[g].getAllSwatches();
            for (var i = 0; i < all.length; i++) if (all[i].name === name) return true;
        }
        return false;
    }
    function hasGroup(doc) {
        for (var g = 0; g < doc.swatchGroups.length; g++) if (doc.swatchGroups[g].name === GROUP) return true;
        return false;
    }
    function shape(doc) {
        return doc.pathItems[0];
    }
    function gradientPaint(doc, name) {
        var g = doc.gradients.add();
        g.name = name;
        var paint = new GradientColor();
        paint.gradient = g;
        return paint;
    }
    function fillName(doc) {
        var f = shape(doc).fillColor;
        return f.typename === "GradientColor" ? f.gradient.name : f.typename;
    }
    // What applying a library gradient does: a click in an HTML panel, then
    // a new gradient swatch on the selection's fill.
    function libraryApply(doc, name) {
        doc.selection = [shape(doc)];
        var paint = gradientPaint(doc, name);
        var click = ipt.request("test.pointer", { window: "cepPanel" });
        shape(doc).fillColor = paint;
        return click;
    }
    function decision(s, name) {
        var list = s.decisions || [];
        for (var i = 0; i < list.length; i++) if (list[i].name === name) return list[i];
        return null;
    }
    function latest() {
        return ((ipt.request("swatch-guard.history").result || {}).entries || [])[0] || {};
    }
    function again(ms) {
        return t.again(ms || 400, carry, 20);
    }
    function go(phase, more, ms) {
        var next = { phase: phase, doc: carry.doc, diffs: state().stats.diffs };
        if (more) for (var k in more) if (more.hasOwnProperty(k)) next[k] = more[k]; // ExtendScript: no for-in over undefined
        return t.next(ms || 600, next);
    }
    // The list has been looked at since the step before.
    function looked() {
        var s = state();
        return s.stats && s.stats.diffs > carry.diffs && !s.pending;
    }

    if (carry.phase === "start") {
        ipt.request("core.resetSettings", { module: "swatch-guard" });
        settings({ originWindowMs: 3000 });
        var on = ipt.request("core.setEnabled", { module: "swatch-guard", enabled: true });
        t.check("Swatch Guard is on", on.ok === true && on.result.state === "on", on);
        var d = app.documents.add(DocumentColorSpace.RGB);
        d.pathItems.rectangle(500, 100, 200, 200);
        carry.doc = d.name;
        return go("baseline", { doc: d.name, diffs: 0 });
    }

    var doc = findDoc(carry.doc);

    if (carry.phase === "baseline") {
        var s0 = state();
        if (!s0.baselined) {
            var wait0 = again();
            if (wait0) return wait0;
        }
        t.check("the new document's swatches are its baseline", s0.baselined === true && s0.known > 0, s0);
        t.check("the input hook is on for it", s0.hook === true, s0);
        var orange = doc.swatches.add();
        orange.name = "Deliberate Orange";
        var rgb = new RGBColor();
        rgb.red = 240;
        rgb.green = 120;
        rgb.blue = 20;
        orange.color = rgb;
        var spot = doc.spots.add();
        spot.name = "Deliberate Spot";
        var cmyk = new CMYKColor();
        cmyk.cyan = 0;
        cmyk.magenta = 80;
        cmyk.yellow = 100;
        cmyk.black = 0;
        spot.color = cmyk;
        spot.colorType = ColorModel.SPOT;
        doc.selection = [shape(doc)];
        shape(doc).fillColor = gradientPaint(doc, "Deliberate Gradient"); // painted with, but no panel click
        return go("deliberate");
    }

    if (carry.phase === "deliberate") {
        if (!looked()) {
            var wait1 = again();
            if (wait1) return wait1;
        }
        var s1 = state();
        var names = ["Deliberate Orange", "Deliberate Spot", "Deliberate Gradient"];
        for (var n = 0; n < names.length; n++) {
            t.check("a swatch added on purpose stays: " + names[n], swatch(doc, names[n]) !== null && !inGroup(doc, names[n]),
                { decision: decision(s1, names[n]) });
        }
        t.check("none of them counts as a library's", s1.stats.library === 0, s1);
        var click = libraryApply(doc, "Gradients 1");
        t.check("test.pointer reaches the module", click.ok === true && click.result.delivered === true, click);
        return go("quarantined");
    }

    if (carry.phase === "quarantined") {
        if (!inGroup(doc, "Gradients 1")) {
            var wait2 = again();
            if (wait2) return wait2;
        }
        var s2 = state();
        t.check("a library gradient moves into the Swatch Guard group", inGroup(doc, "Gradients 1"),
            { decision: decision(s2, "Gradients 1") });
        t.check("and the art keeps its paint", fillName(doc) === "Gradients 1", fillName(doc));
        var entry = latest();
        t.check("the cleanup is in the history", entry.automatic === true && entry.action === "quarantine" &&
            entry.swatches && entry.swatches[0].name === "Gradients 1", entry);
        // A script's changes do not make the single undo step a library
        // apply makes, so whether this Undo also takes back the paint is
        // recorded, not checked: the manual checklist checks Ctrl+Z after a
        // real library apply (row 2), and edit-context.jsx checks the merge.
        app.undo();
        var undone = { inGroup: inGroup(doc, "Gradients 1"), fill: fillName(doc) };
        t.check("one Undo takes back the move", !undone.inGroup, undone);
        t.attach("undoTookThePaintToo", undone.fill !== "Gradients 1");
        app.redo();
        t.check("and one Redo brings it back", inGroup(doc, "Gradients 1"), { inGroup: inGroup(doc, "Gradients 1"), fill: fillName(doc) });
        var undo = ipt.request("swatch-guard.undoLastCleanup");
        t.check("Undo Last Cleanup brings it back out of the group", undo.ok === true && undo.result.restored === 1 &&
            swatch(doc, "Gradients 1") !== null && !inGroup(doc, "Gradients 1"), undo);
        t.check("and the emptied group goes", !hasGroup(doc), "the group is still there");
        settings({ action: "remove" });
        libraryApply(doc, "Gradients 2");
        return go("removed");
    }

    if (carry.phase === "removed") {
        if (swatch(doc, "Gradients 2") !== null) {
            var wait3 = again();
            if (wait3) return wait3;
        }
        t.check("the remove action removes a library gradient", swatch(doc, "Gradients 2") === null,
            { decision: decision(state(), "Gradients 2") });
        t.check("and the art keeps its gradient", shape(doc).fillColor.typename === "GradientColor", shape(doc).fillColor.typename);
        t.check("the removal is in the history", latest().action === "remove", latest());
        var back = ipt.request("swatch-guard.undoLastCleanup");
        t.check("Undo Last Cleanup makes the swatch again", back.ok === true && back.result.restored === 1 &&
            swatch(doc, "Gradients 2") !== null, back);

        settings({ action: "quarantine", allowlist: ["Brand *"] });
        doc.selection = [shape(doc)];
        var brandPaint = gradientPaint(doc, "Brand Sky");
        ipt.request("test.pointer", { window: "cepPanel" });
        shape(doc).fillColor = brandPaint;
        var libSpot = doc.spots.add();
        libSpot.name = "Library Spot";
        var sc = new CMYKColor();
        sc.cyan = 100;
        sc.magenta = 0;
        sc.yellow = 0;
        sc.black = 0;
        libSpot.color = sc;
        libSpot.colorType = ColorModel.SPOT;
        var spotPaint = new SpotColor();
        spotPaint.spot = libSpot;
        spotPaint.tint = 100;
        shape(doc).stroked = true;
        shape(doc).strokeColor = spotPaint;
        return go("kept");
    }

    if (carry.phase === "kept") {
        if (!looked()) {
            var wait4 = again();
            if (wait4) return wait4;
        }
        var s4 = state();
        var brand = decision(s4, "Brand Sky");
        t.check("an allowlisted name stays", swatch(doc, "Brand Sky") !== null && !inGroup(doc, "Brand Sky") &&
            brand && brand.reason === "allowlisted", brand);
        var ls = decision(s4, "Library Spot");
        t.check("a library spot color stays while spot colors are not guarded", swatch(doc, "Library Spot") !== null &&
            !inGroup(doc, "Library Spot") && ls && ls.reason === "library" && ls.step === "keep", ls);
        ipt.request("test.pointer", { window: "cepPanel" });
        return go("late", {}, 4500); // the click is older than originWindowMs when the swatch comes
    }

    if (carry.phase === "late") {
        doc.selection = [shape(doc)];
        shape(doc).fillColor = gradientPaint(doc, "Gradients 3");
        return go("lateCheck");
    }

    if (carry.phase === "lateCheck") {
        if (!looked()) {
            var wait5 = again();
            if (wait5) return wait5;
        }
        var late = decision(state(), "Gradients 3");
        t.check("a swatch long after the click stays", swatch(doc, "Gradients 3") !== null && !inGroup(doc, "Gradients 3") &&
            late && late.reason === "tooLate", late);

        var list = ipt.request("swatch-guard.candidates").result || {};
        var proposed = [];
        for (var c = 0; c < (list.swatches || []).length; c++) proposed.push(list.swatches[c].name);
        var joined = "," + proposed.join(",") + ",";
        t.check("Clean Now proposes the names a library gives", joined.indexOf(",Gradients 3,") >= 0 &&
            joined.indexOf(",Gradients 1,") >= 0, proposed);
        t.check("and none the person gave", joined.indexOf("Deliberate") < 0 && joined.indexOf("Brand Sky") < 0, proposed);
        var cleaned = ipt.request("swatch-guard.clean", { names: ["Gradients 3"] });
        t.check("the confirmed ones are cleaned up", cleaned.ok === true && cleaned.result.cleaned === 1 && inGroup(doc, "Gradients 3"),
            cleaned);
        t.check("and only those", !inGroup(doc, "Gradients 1"), "Gradients 1 moved too");

        var trust = ipt.request("swatch-guard.trust");
        t.check("Trust Current Swatches takes in the list as it is", trust.ok === true && trust.result.known > 0, trust);

        // A click in PowerToys' own HTML panel (the Custom Layers Panel says
        // so through core.panelPointer) is not the Libraries panel's.
        doc.selection = [shape(doc)];
        var oursPaint = gradientPaint(doc, "Gradients 4");
        ipt.request("test.pointer", { window: "cepPanel" });
        var told = ipt.request("core.panelPointer");
        t.check("the panel's own click reaches the module", told.ok === true && told.result.delivered === true, told);
        shape(doc).fillColor = oursPaint;
        return go("oursCheck");
    }

    if (carry.phase === "oursCheck") {
        if (!looked()) {
            var wait6 = again();
            if (wait6) return wait6;
        }
        var ours = decision(state(), "Gradients 4");
        t.check("a swatch after a click in PowerToys' own panel stays", swatch(doc, "Gradients 4") !== null &&
            !inGroup(doc, "Gradients 4") && ours && ours.reason === "noPanelClick", ours);
        ipt.request("core.resetSettings", { module: "swatch-guard" });
        var off = ipt.request("core.setEnabled", { module: "swatch-guard", enabled: false });
        t.check("switching off works", off.ok === true && off.result.state === "off", off);
        libraryApply(doc, "Gradients 5");
        return t.next(1500, { phase: "offCheck", doc: carry.doc });
    }

    if (carry.phase === "offCheck") {
        var mine = (((ipt.request("test.state").result || {}).modules || {})["swatch-guard"]) || {};
        t.check("switched off, a library apply is left as it is", swatch(doc, "Gradients 5") !== null && !inGroup(doc, "Gradients 5"),
            { inGroup: inGroup(doc, "Gradients 5") });
        t.check("and it keeps no timer of its own", mine.pendingTasks === 0, mine);
        doc.close(SaveOptions.DONOTSAVECHANGES);
        return t.finish();
    }

    t.check("a phase this scenario knows", false, carry);
    return t.finish();
})();
