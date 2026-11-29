// Layers Bottom Cue, end to end: the marker made and kept last through 50
// scripted reorders, left out of a saved file, the document saved right
// after a save, every marker gone when the module is switched off (the
// front document at once, a background one when it comes forward), a lone
// marker never left alone, and the highlight mode moving with the bottom
// layer. In phases, since every repair happens at idle time. A document
// stays open whenever another is added or opened: Illustrator's scripting
// can fault when the last document closes and another comes in the same
// call.
(function () {
    var t = ipt.test("layers-bottom-cue");
    var carry = IPT_CARRY || { phase: "start" };
    var file = new File(Folder.temp.fsName + "/ipt-bottom-cue.ai");

    function settings() {
        return (ipt.request("core.getSettings", { module: "layers-bottom-cue" }).result || {}).values || {};
    }
    function enable(on) {
        return ipt.request("core.setEnabled", { module: "layers-bottom-cue", enabled: on });
    }
    function findDoc(name) {
        for (var i = 0; i < app.documents.length; i++) {
            if (app.documents[i].name === name) return app.documents[i];
        }
        return null;
    }
    function markers(doc, name) {
        var n = 0;
        for (var i = 0; i < doc.layers.length; i++) {
            if (doc.layers[i].name === name) n++;
        }
        return n;
    }
    function markerLast(doc, name) {
        return doc.layers.length > 1 && doc.layers[doc.layers.length - 1].name === name && markers(doc, name) === 1;
    }
    function names(doc) {
        var out = [];
        for (var i = 0; i < doc.layers.length; i++) out.push(doc.layers[i].name);
        return out;
    }
    // Moves one of the person's layers: to the end, under the marker, or to
    // the top. Never the marker itself. Errors are noted, not thrown.
    function shuffle(doc, toEnd) {
        var pick = null;
        for (var i = 0; i < doc.layers.length; i++) {
            var l = doc.layers[toEnd ? i : doc.layers.length - 1 - i];
            if (l.name !== name && !l.locked) { pick = l; break; }
        }
        try {
            pick.move(doc, toEnd ? ElementPlacement.PLACEATEND : ElementPlacement.PLACEATBEGINNING);
            return null;
        } catch (e) {
            return { error: String(e), layers: names(doc) };
        }
    }
    function rgbOf(layer) {
        var c = layer.color;
        return Math.round(c.red) + "," + Math.round(c.green) + "," + Math.round(c.blue);
    }
    function wait(condition, ms, tries) {
        if (condition) return null;
        return t.again(ms || 400, carry, tries || 15);
    }
    function go(phase, more, ms) {
        var next = { phase: phase };
        for (var k in more) if (more.hasOwnProperty(k)) next[k] = more[k];
        return t.next(ms || 400, next);
    }

    var name = carry.name;
    var doc = carry.doc ? findDoc(carry.doc) : null;

    if (carry.phase === "start") {
        ipt.request("core.resetSettings", { module: "layers-bottom-cue" });
        var on = enable(true);
        t.check("Layers Bottom Cue is on", on.ok === true && on.result.state === "on", on);
        var d = app.documents.add(DocumentColorSpace.RGB);
        for (var i = 2; i <= 5; i++) d.layers.add().name = "L" + i;
        return go("made", { doc: d.name, name: settings().markerName });
    }

    if (carry.phase === "made") {
        var later = wait(markerLast(doc, name));
        if (later) return later;
        var marker = doc.layers[doc.layers.length - 1];
        t.check("an end marker is made at the bottom", markerLast(doc, name), names(doc));
        t.check("hidden, locked and not printing", marker.visible === false && marker.locked === true && marker.printable === false,
            { visible: marker.visible, locked: marker.locked, printable: marker.printable });
        t.check("and never the current layer", doc.activeLayer.name !== name, doc.activeLayer.name);
        var tags = (ipt.request("test.layers").result || {}).layers || [];
        var tagged = tags.length ? tags[tags.length - 1] : {};
        t.check("tagged as the module's decorative layer", tagged.decorative === true && tagged.owner === "layers-bottom-cue", tagged);
        var first = shuffle(doc, true); // under the marker
        return go("reorder", { doc: doc.name, name: name, moves: 1, kept: 0, errors: first ? [first] : [] }, 300);
    }

    if (carry.phase === "reorder") {
        var still = wait(markerLast(doc, name), 300, 20);
        if (still) return still;
        if (markerLast(doc, name)) carry.kept++;
        if (carry.moves < 50) {
            // Alternate: one under the marker, then the one above it to the top.
            var failed = shuffle(doc, carry.moves % 2 === 0);
            if (failed) carry.errors.push(failed);
            return go("reorder", { doc: doc.name, name: name, moves: carry.moves + 1, kept: carry.kept, errors: carry.errors }, 300);
        }
        t.check("every reorder went through", carry.errors.length === 0, carry.errors);
        t.check("the marker is last again after each of 50 reorders", carry.kept === 50, carry);

        doc.saveAs(file);
        t.check("saved right after the save", doc.saved === true, doc.saved);
        t.check("and the marker is back in the document", markerLast(doc, name), names(doc));
        var off = enable(false);
        t.check("switching off works", off.ok === true && off.result.state === "off", off);
        t.check("switching off takes the marker out of the front document at once", markers(doc, name) === 0, names(doc));
        var hold = app.documents.add(DocumentColorSpace.RGB);
        doc.close(SaveOptions.DONOTSAVECHANGES);
        var reopened = app.open(file);
        t.check("the saved file has no marker", markers(reopened, name) === 0, names(reopened));
        reopened.close(SaveOptions.DONOTSAVECHANGES);

        // Opened with the module on: the marker comes back, and the file
        // still shows as saved.
        enable(true);
        var again = app.open(file);
        hold.close(SaveOptions.DONOTSAVECHANGES);
        return go("reopened", { doc: again.name, name: name });
    }

    if (carry.phase === "reopened") {
        var back = wait(markerLast(doc, name));
        if (back) return back;
        t.check("a file opened with the module on gets its marker", markerLast(doc, name), names(doc));
        return go("clean", { doc: doc.name, name: name });
    }

    if (carry.phase === "clean") {
        t.check("and still shows as saved", doc.saved === true, doc.saved);
        var a = app.documents.add(DocumentColorSpace.RGB);
        doc.close(SaveOptions.DONOTSAVECHANGES);
        file.remove();
        return go("two", { a: a.name, name: name });
    }

    if (carry.phase === "two") {
        var docA = findDoc(carry.a);
        if (!carry.b) {
            var madeA = wait(markerLast(docA, name));
            if (madeA) return madeA;
            var b = app.documents.add(DocumentColorSpace.RGB);
            carry.b = b.name;
            return go("two", carry);
        }
        var docB = findDoc(carry.b);
        var madeB = wait(markerLast(docB, name));
        if (madeB) return madeB;
        t.check("each document gets its marker", markerLast(docA, name) && markerLast(docB, name), [names(docA), names(docB)]);
        enable(false);
        t.check("the front document is cleaned at once", markers(docB, name) === 0, names(docB));
        app.activeDocument = docA;
        return go("background", { a: carry.a, b: carry.b, name: name });
    }

    if (carry.phase === "background") {
        var back = findDoc(carry.a);
        var gone = wait(markers(back, name) === 0);
        if (gone) return gone;
        t.check("a background document is cleaned when it comes forward", markers(back, name) === 0, names(back));

        // Never a marker alone.
        var lone = app.documents.add(DocumentColorSpace.RGB);
        back.close(SaveOptions.DONOTSAVECHANGES);
        findDoc(carry.b).close(SaveOptions.DONOTSAVECHANGES);
        enable(true);
        return go("lone", { doc: lone.name, name: name });
    }

    if (carry.phase === "lone") {
        if (!carry.removed) {
            var ready = wait(markerLast(doc, name));
            if (ready) return ready;
            doc.layers[0].remove(); // the only layer of the person's
            carry.removed = true;
            return go("lone", carry);
        }
        var fixed = wait(markers(doc, name) === 1 && doc.layers.length === 2);
        if (fixed) return fixed;
        t.check("a document left with only the marker gets a Layer 1 above it", doc.layers.length === 2 &&
            doc.layers[0].name !== name && markerLast(doc, name),
            { layers: names(doc), state: ipt.request("layers-bottom-cue.state").result,
              edits: (ipt.request("test.state").result || {}).edits });
        t.check("and that layer is current", doc.activeLayer.name !== name, doc.activeLayer.name);

        // The highlight mode.
        var h = app.documents.add(DocumentColorSpace.RGB);
        doc.close(SaveOptions.DONOTSAVECHANGES);
        ipt.request("core.setSettings", { module: "layers-bottom-cue", patch: { mode: "bottomHighlight" } });
        h.layers.add().name = "Top";
        var own = rgbOf(h.layers[1]);
        return go("highlight", { doc: h.name, name: name, own: own });
    }

    if (carry.phase === "highlight") {
        var bottom = doc.layers[doc.layers.length - 1];
        var lit = wait(rgbOf(bottom) === "255,0,255" && markers(doc, name) === 0);
        if (lit) return lit;
        t.check("the bottom layer takes the highlight color", rgbOf(bottom) === "255,0,255", rgbOf(bottom));
        t.check("no marker in this mode", markers(doc, name) === 0, names(doc));
        var newer = doc.layers.add();
        newer.name = "New bottom";
        var newOwn = rgbOf(newer);
        newer.zOrder(ZOrderMethod.SENDTOBACK);
        return go("moved", { doc: doc.name, name: name, own: carry.own, newOwn: newOwn, oldBottom: bottom.name });
    }

    if (carry.phase === "moved") {
        var nb = doc.layers[doc.layers.length - 1];
        var old = doc.layers.getByName(carry.oldBottom);
        var movedOn = wait(rgbOf(nb) === "255,0,255" && rgbOf(old) === carry.own);
        if (movedOn) return movedOn;
        t.check("the highlight moves to the new bottom layer", nb.name === "New bottom" && rgbOf(nb) === "255,0,255", rgbOf(nb));
        t.check("and the old one gets its own color back", rgbOf(old) === carry.own, { now: rgbOf(old), own: carry.own });
        enable(false);
        t.check("switching off gives the bottom layer its own color back", rgbOf(nb) === carry.newOwn, { now: rgbOf(nb), own: carry.newOwn });
        doc.close(SaveOptions.DONOTSAVECHANGES);
        ipt.request("core.resetSettings", { module: "layers-bottom-cue" });
        return t.finish();
    }

    t.check("a phase this scenario knows", false, carry);
    return t.finish();
})();
