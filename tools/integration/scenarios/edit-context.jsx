// A deferred edit runs from the operating system's event loop in an app
// context the core pushes, so it has an undo context of its own: Normal is
// an undo step of its own, Merge joins the step before, and Silent is never
// undone on its own. In steps, so Illustrator idles (and runs the edit)
// between them.
(function () {
    var t = ipt.test("edit-context");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("test.edit is a test hook");
    var step = typeof IPT_STEP === "number" ? IPT_STEP : 0;

    function has(doc, name) {
        for (var i = 0; i < doc.layers.length; i++) {
            if (doc.layers[i].name === name) return true;
        }
        return false;
    }
    function shape(doc) {
        var names = [];
        for (var i = 0; i < doc.layers.length; i++) names.push(doc.layers[i].name);
        return { layers: names, paths: doc.pathItems.length };
    }
    function edit(mode, title) {
        var r = ipt.request("test.edit", { mode: mode, title: title });
        t.check("a deferred " + mode + " edit is accepted", r.ok === true && r.result.deferred === true, r);
    }

    if (step === 0) {
        var created = app.documents.add();
        created.pathItems.rectangle(200, 100, 50, 50); // the person's first step
        edit("normal", "ipt-edit-normal");
        return t.next(1500, { doc: created.name });
    }

    var doc = null;
    for (var d = 0; d < app.documents.length; d++) {
        if (app.documents[d].name === IPT_CARRY.doc) doc = app.documents[d];
    }
    if (!doc) {
        t.check("the scenario's document is still open", false, IPT_CARRY);
        return t.finish();
    }
    app.activeDocument = doc;

    var waiting = { 1: "ipt-edit-normal", 2: "ipt-edit-merge", 3: "ipt-edit-silent" }[step];
    if (waiting && !has(doc, waiting)) {
        var again = t.again(500, IPT_CARRY);
        if (again) return again;
    }

    if (step === 1) {
        t.check("the deferred edit ran at idle time", has(doc, "ipt-edit-normal"), shape(doc));
        var edits = (ipt.request("test.state").result || {}).edits || {};
        t.attach("edits", edits);
        t.check("from the event loop, in an app context of its own", edits.route === "loop" && edits.viaLoop >= 1, edits);
        app.undo();
        t.check("one undo takes back the edit alone: its own step",
            !has(doc, "ipt-edit-normal") && doc.pathItems.length === 1, shape(doc));
        app.redo();
        t.check("redo brings it back", has(doc, "ipt-edit-normal"), shape(doc));
        doc.pathItems.ellipse(300, 100, 40, 40); // the person's second step
        edit("merge", "ipt-edit-merge");
        return t.next(1500, { doc: IPT_CARRY.doc });
    }

    if (step === 2) {
        t.check("the merged edit ran", has(doc, "ipt-edit-merge"), shape(doc));
        app.undo();
        t.check("one undo takes back the edit and the step it joined",
            !has(doc, "ipt-edit-merge") && doc.pathItems.length === 1 && has(doc, "ipt-edit-normal"), shape(doc));
        edit("silent", "ipt-edit-silent");
        return t.next(1500, { doc: IPT_CARRY.doc });
    }

    t.check("the silent edit ran", has(doc, "ipt-edit-silent"), shape(doc));
    app.undo();
    var after = shape(doc);
    t.attach("afterUndo", after);
    t.check("undo never takes back the silent edit on its own",
        !(!has(doc, "ipt-edit-silent") && has(doc, "ipt-edit-normal")), after);
    doc.close(SaveOptions.DONOTSAVECHANGES);
    return t.finish();
})();
