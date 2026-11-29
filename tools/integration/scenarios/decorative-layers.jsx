// A file saved with a decorative layer (a background Save can keep one) is
// cleaned when it opens while the layer's module is off: an empty layer is
// removed, one holding art is kept as an ordinary layer, and the document
// is not left modified. While the module is on, its layer stays.
(function () {
    var t = ipt.test("decorative-layers");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("test.decorate is a test hook");
    var step = typeof IPT_STEP === "number" ? IPT_STEP : 0;
    var file = new File(Folder.temp.fsName + "/ipt-decorative-layers.ai");

    function layers() {
        return (ipt.request("test.layers").result || {});
    }
    function find(list, title) {
        for (var i = 0; i < list.length; i++) {
            if (list[i].title === title) return list[i];
        }
        return null;
    }
    function decorate(title) {
        var r = ipt.request("test.decorate", { title: title, owner: "template" });
        t.check("a decorative layer is tagged: " + title, r.ok === true && r.result.tagged === true, r);
    }
    // One document stays open meanwhile: Illustrator's scripting can fault
    // when the last document closes and another opens in the same call.
    // Saved while in front (closing one behind with SAVECHANGES asks), and
    // taken by name: app.activeDocument follows the front document.
    function reopen() {
        var name = app.activeDocument.name;
        app.activeDocument.save();
        var hold = app.documents.add();
        app.documents.getByName(name).close(SaveOptions.DONOTSAVECHANGES);
        app.open(file);
        hold.close(SaveOptions.DONOTSAVECHANGES);
    }

    if (step === 0) {
        ipt.request("core.setEnabled", { module: "template", enabled: false });
        var doc = app.documents.add();
        decorate("ipt-empty");
        decorate("ipt-holds-art");
        doc.layers.getByName("ipt-holds-art").pathItems.rectangle(200, 100, 50, 50);
        var before = layers().layers || [];
        t.check("both are tagged as the template module's",
            find(before, "ipt-empty") && find(before, "ipt-empty").owner === "template" &&
            find(before, "ipt-holds-art") && find(before, "ipt-holds-art").decorative === true, before);
        doc.saveAs(file);
        reopen();
        return t.next(1500, null);
    }

    if (step === 1) {
        var opened = layers();
        if (find(opened.layers, "ipt-empty") !== null) {
            var again = t.again(500, IPT_CARRY || {});
            if (again) return again;
        }
        t.attach("afterOpen", opened);
        t.check("the empty decorative layer is removed", find(opened.layers, "ipt-empty") === null, opened.layers);
        var kept = find(opened.layers, "ipt-holds-art");
        t.check("the one holding art stays, untagged", kept !== null && kept.decorative === false, opened.layers);
        t.check("the document is not left modified", opened.modified === false && app.activeDocument.saved === true,
            { modified: opened.modified, saved: app.activeDocument.saved });
        ipt.request("core.setEnabled", { module: "template", enabled: true });
        decorate("ipt-module-on");
        reopen();
        return t.next(1500, { afterOpen: opened, edits: (ipt.request("test.state").result || {}).edits });
    }

    // Wait for the cleanup on this open to have run before judging it.
    var edits = (ipt.request("test.state").result || {}).edits || {};
    if (IPT_CARRY.edits && edits.viaLoop <= IPT_CARRY.edits.viaLoop) {
        var later = t.again(500, IPT_CARRY);
        if (later) return later;
    }

    t.attach("firstOpen", IPT_CARRY);
    var on = layers();
    t.check("while its module is on, a decorative layer stays", find(on.layers, "ipt-module-on") !== null &&
        find(on.layers, "ipt-module-on").decorative === true, on.layers);
    ipt.request("core.setEnabled", { module: "template", enabled: false });
    app.activeDocument.close(SaveOptions.DONOTSAVECHANGES);
    file.remove();
    return t.finish();
})();
