// Large documents for the performance budgets, made fast: a
// group of 100 rectangles duplicated whole, then ungrouped, rather than
// thousands of single additions. Load with $.evalFile, then call
// iptFixtures.layers(1000), iptFixtures.objects(10000) or
// iptFixtures.nested(50000); each makes a new document and returns its name.
// The clipboard is never used.

var iptFixtures = (function () {
    function newDocument() {
        return app.documents.add(DocumentColorSpace.RGB, 2000, 2000);
    }

    // count rectangles straight under the layer.
    function fill(doc, layer, count) {
        if (count <= 0) return;
        var block = Math.min(100, count);
        var group = layer.groupItems.add();
        for (var i = 0; i < block; i++) {
            group.pathItems.rectangle(1900 - (i % 10) * 18, 20 + Math.floor(i / 10) * 18, 12, 12);
        }
        var copies = Math.ceil(count / block) - 1;
        for (var c = 0; c < copies; c++) group.duplicate(layer, ElementPlacement.PLACEATEND);
        return group;
    }

    function ungroupAll(doc) {
        doc.selection = null;
        app.executeMenuCommand("selectall");
        app.executeMenuCommand("ungroup");
        doc.selection = null;
    }

    return {
        // count top-level layers, each empty.
        layers: function (count) {
            var doc = newDocument();
            for (var i = 1; i < count; i++) doc.layers.add().name = "Layer " + (i + 1);
            return doc.name;
        },
        // count objects straight under one layer.
        objects: function (count) {
            var doc = newDocument();
            doc.layers[0].name = "Objects";
            fill(doc, doc.layers[0], count);
            ungroupAll(doc);
            return doc.name;
        },
        // count objects in sublayers of 1,000 each, under one layer.
        nested: function (count) {
            var doc = newDocument();
            var top = doc.layers[0];
            top.name = "Nested";
            var subs = Math.ceil(count / 1000);
            for (var s = 0; s < subs; s++) {
                var sub = top.layers.add();
                sub.name = "Part " + (s + 1);
                fill(doc, sub, Math.min(1000, count - s * 1000));
            }
            ungroupAll(doc);
            return doc.name;
        }
    };
})();
