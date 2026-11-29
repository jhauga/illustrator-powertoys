// Snapshot Saver on a saved fixture: a change, one 1-minute interval, and a
// snapshot in the document's folder, while the document keeps its path and
// unsaved state; the copy holds the change; pruning keeps exactly
// maxPerDocument; an untitled document is filed under this session.
// Switched off, it keeps no timer. Runs in steps, since snapshots are
// written at idle time.
(function () {
    var t = ipt.test("snapshot-saver");
    var step = typeof IPT_STEP === "number" ? IPT_STEP : 0;
    var root = Folder.temp.fsName + "/ipt-snapshots-test";
    var fixture = new File(Folder.temp.fsName + "/ipt-snapshot-fixture.ai");

    function removeTree(folder) {
        if (!folder.exists) return;
        var items = folder.getFiles();
        for (var i = 0; i < items.length; i++) {
            if (items[i] instanceof Folder) removeTree(items[i]);
            else items[i].remove();
        }
        folder.remove();
    }
    function state() {
        return ipt.request("snapshot-saver.state").result || {};
    }
    function findDoc(name) {
        for (var i = 0; i < app.documents.length; i++) {
            if (app.documents[i].name === name) return app.documents[i];
        }
        return null;
    }

    if (step === 0) {
        removeTree(new Folder(root));
        var set = ipt.request("core.setSettings", { module: "snapshot-saver",
            patch: { intervalMinutes: 1, idleSeconds: 0, maxPerDocument: 2, folder: root } });
        t.check("the settings for the test are taken", set.ok === true, set);
        var on = ipt.request("core.setEnabled", { module: "snapshot-saver", enabled: true });
        t.check("Snapshot Saver is on", on.ok === true && on.result.state === "on", on);

        var doc = app.documents.add(DocumentColorSpace.RGB);
        doc.pathItems.rectangle(700, 100, 50, 50);
        doc.saveAs(fixture);
        var first = state();
        t.check("a saved document is filed by its path", first.modified === false && first.untitled === false, first);
        doc.pathItems.ellipse(600, 100, 40, 40); // the change
        var changed = state();
        t.check("a change is noticed", changed.changed === true && changed.snapshots.length === 0, changed);
        return t.next(5000, { doc: doc.name, fullName: doc.fullName.fsName, paths: doc.pathItems.length,
            changedAt: new Date().getTime() });
    }

    var doc = findDoc(IPT_CARRY.doc);
    if (!doc) {
        t.check("the fixture is still open", false, IPT_CARRY);
        return t.finish();
    }
    app.activeDocument = doc;

    if (step === 1) {
        var waiting = state();
        if (waiting.snapshots.length === 0) {
            var again = t.again(5000, IPT_CARRY, 24); // up to two minutes
            if (again) return again;
        }
        var elapsed = (new Date().getTime() - IPT_CARRY.changedAt) / 1000;
        t.attach("secondsToFirstSnapshot", elapsed);
        t.check("a snapshot comes after one interval", waiting.snapshots.length === 1 && elapsed >= 50, { state: waiting, seconds: elapsed });
        t.check("in the document's own folder, named by path hash",
            /ipt-snapshot-fixture--[0-9a-f]{8}$/.test(waiting.documentFolder), waiting.documentFolder);
        t.check("named by the time it was taken",
            /^ipt-snapshot-fixture--\d{4}-\d\d-\d\d_\d\d-\d\d-\d\d\.ai$/.test(waiting.snapshots[0] || ""), waiting.snapshots);
        t.check("the document keeps its path", doc.fullName.fsName === IPT_CARRY.fullName, doc.fullName.fsName);
        t.check("and its unsaved state", doc.saved === false, doc.saved);
        t.check("and nothing waits for the next interval", waiting.changed === false, waiting);

        var copy = app.open(new File(waiting.documentFolder + "/" + waiting.snapshots[0]));
        t.check("the copy holds the change", copy.pathItems.length === IPT_CARRY.paths, copy.pathItems.length);
        app.activeDocument = doc; // the copy closes when this step ends: a close is the last thing a step does

        // Three more by hand, with maxPerDocument 2.
        var last = null;
        for (var i = 0; i < 3; i++) {
            $.sleep(1100);
            last = ipt.request("snapshot-saver.writeNow").result || {};
        }
        var pruned = state();
        t.check("Snapshot Now writes", last.written === true, last);
        t.check("pruning keeps exactly maxPerDocument", pruned.snapshots.length === 2, pruned.snapshots);
        var newest = String(last.path || "").replace(/^.*[\\\/]/, "");
        var hasNewest = false;
        for (var k = 0; k < pruned.snapshots.length; k++) {
            if (pruned.snapshots[k] === newest) hasNewest = true;
        }
        t.check("the newest is kept", hasNewest, { newest: newest, kept: pruned.snapshots });
        t.check("the document is still unsaved, at its own path",
            doc.saved === false && doc.fullName.fsName === IPT_CARRY.fullName, doc.fullName.fsName);

        // An untitled document goes under this session's key.
        var untitled = app.documents.add(DocumentColorSpace.RGB);
        untitled.pathItems.rectangle(700, 100, 10, 10);
        var info = state();
        var untitledName = untitled.name;
        t.attach("untitledSavedBefore", untitled.saved);
        var written = ipt.request("snapshot-saver.writeNow").result || {};
        t.attach("untitledWrite", written);
        t.check("the untitled document keeps its name", untitled.name === untitledName, untitled.name);
        t.check("an untitled document can be snapshot", written.written === true && info.untitled === true, written);
        t.check("under its name and this session",
            new RegExp("Untitled-\\d+--" + info.session + "[\\\\/]Untitled-\\d+--").test(String(written.path)), written.path);
        copy.close(SaveOptions.DONOTSAVECHANGES);
        return t.next(2500, { doc: IPT_CARRY.doc, untitled: untitled.name });
    }

    // After some idle time: the untitled document is still unsaved, so
    // closing it would still ask.
    var blank = findDoc(IPT_CARRY.untitled);
    t.check("the untitled document is still unsaved after idle time", blank !== null && blank.saved === false,
        blank ? blank.saved : "closed");
    if (blank) blank.close(SaveOptions.DONOTSAVECHANGES);
    app.activeDocument = doc;
    doc.close(SaveOptions.DONOTSAVECHANGES);
    fixture.remove();
    removeTree(new Folder(root));
    ipt.request("core.resetSettings", { module: "snapshot-saver" });
    var off = ipt.request("core.setEnabled", { module: "snapshot-saver", enabled: false });
    var mine = (((ipt.request("test.state").result || {}).modules || {})["snapshot-saver"]) || {};
    t.check("switched off, it keeps no timer of its own", off.ok === true && off.result.state === "off" && mine.pendingTasks === 0,
        { off: off, module: mine });
    return t.finish();
})();
