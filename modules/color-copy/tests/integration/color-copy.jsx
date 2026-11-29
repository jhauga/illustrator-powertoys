// Color Copy in an RGB and a CMYK document: each menu item's clipboard text
// against the values Illustrator's own conversion gives (what the Color
// panel shows), global colors with tints, a Lab spot color, a gradient,
// several objects, and an empty selection that leaves the clipboard alone.
// Switched off, its menu items do nothing and the clipboard is left alone.
(function () {
    var t = ipt.test("color-copy");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("the clipboard is read through a test hook");

    var before = (ipt.request("test.clipboard").result || {}).text;
    // Shortcut settings take effect at startup: note what this start had.
    var startShortcut = ((ipt.request("core.getSettings", { module: "color-copy" }).result || {}).values || {}).fillShortcut;
    ipt.request("core.resetSettings", { module: "color-copy" });
    var on = ipt.request("core.setEnabled", { module: "color-copy", enabled: true });
    t.check("Color Copy is on", on.ok === true && on.result.state === "on", on);

    function clip() {
        return (ipt.request("test.clipboard").result || {}).text;
    }
    function run(id) {
        ipt.request("test.clipboard", { set: "(not copied)" });
        var ran = ipt.request("test.runMenu", { id: id });
        if (!(ran.ok && ran.result.ran)) return "(menu item " + id + " did not run)";
        return clip();
    }
    function expect(id, wanted) {
        var got = run(id);
        t.check(id + " gives " + wanted, got === wanted, got);
        return got;
    }
    function rgb(r, g, b) {
        var c = new RGBColor();
        c.red = r; c.green = g; c.blue = b;
        return c;
    }
    function cmyk(c, m, y, k) {
        var x = new CMYKColor();
        x.cyan = c; x.magenta = m; x.yellow = y; x.black = k;
        return x;
    }
    function hex(values) {
        var out = "#";
        for (var i = 0; i < 3; i++) out += ("0" + Math.round(values[i]).toString(16).toUpperCase()).slice(-2);
        return out;
    }
    function rect(doc, top, color, stroke) {
        var r = doc.pathItems.rectangle(top, 100, 60, 60);
        r.filled = true;
        r.fillColor = color;
        if (stroke) {
            r.stroked = true;
            r.strokeColor = stroke;
        } else {
            r.stroked = false;
        }
        return r;
    }
    function only(doc, item) {
        doc.selection = null;
        item.selected = true;
    }
    var purpose = ColorConvertPurpose.defaultpurpose;

    // --- An RGB document --------------------------------------------------
    var rgbDoc = app.documents.add(DocumentColorSpace.RGB);
    var navy = rect(rgbDoc, 700, rgb(26, 43, 60), rgb(255, 128, 0));
    only(rgbDoc, navy);
    expect("color-copy.fill", "#1A2B3C");
    expect("color-copy.fill-rgb", "rgb(26, 43, 60)");
    expect("color-copy.fill-hsl", "hsl(210, 40%, 17%)");
    expect("color-copy.fill-css", "--color-1: #1A2B3C;");
    var c = app.convertSampleColor(ImageColorSpace.RGB, [26, 43, 60], ImageColorSpace.CMYK, purpose);
    expect("color-copy.fill-cmyk", "cmyk(" + Math.round(c[0]) + "%, " + Math.round(c[1]) + "%, " + Math.round(c[2]) + "%, " +
        Math.round(c[3]) + "%)");
    expect("color-copy.stroke", "#FF8000");
    expect("color-copy.stroke-rgb", "rgb(255, 128, 0)");

    var styled = ipt.request("core.setSettings", { module: "color-copy",
        patch: { hexUppercase: false, hexHash: false, rgbStyle: "plain", cmykStyle: "plain" } });
    t.check("style settings change", styled.ok === true, styled);
    expect("color-copy.fill", "1a2b3c");
    expect("color-copy.fill-rgb", "26, 43, 60");
    ipt.request("core.resetSettings", { module: "color-copy" });

    var white = rect(rgbDoc, 600, new GrayColor());
    only(rgbDoc, white);
    expect("color-copy.fill", "#FFFFFF"); // gray 0 is no ink
    var black = new GrayColor();
    black.gray = 100;
    var dark = rect(rgbDoc, 500, black);
    only(rgbDoc, dark);
    var darkHex = run("color-copy.fill");
    var darkRgb = ipt.request("color-copy.copy", { target: "fill", format: "rgb", clipboard: false }).result;
    t.attach("gray100", { hex: darkHex, rgb: darkRgb && darkRgb.text });
    t.check("gray 100 is near black", /^#[0-3][0-9A-F][0-3][0-9A-F][0-3][0-9A-F]$/.test(darkHex), darkHex);

    // Several objects with different fills: a list, each once.
    rgbDoc.selection = [navy, white, dark];
    var list = run("color-copy.fill");
    var lines = String(list).split("\n");
    t.attach("listOrder", lines);
    t.check("several fills give a list of each color once", lines.length === 3 &&
        list.indexOf("#1A2B3C") >= 0 && list.indexOf("#FFFFFF") >= 0, list);
    var json = ipt.request("core.setSettings", { module: "color-copy", patch: { listSeparator: "json" } });
    t.check("the list separator changes", json.ok === true, json);
    var jsonList = run("color-copy.fill");
    t.check("a JSON list", /^\["#[0-9A-F]{6}", "#[0-9A-F]{6}", "#[0-9A-F]{6}"\]$/.test(jsonList), jsonList);
    ipt.request("core.resetSettings", { module: "color-copy" });
    var copies = rect(rgbDoc, 400, rgb(26, 43, 60));
    rgbDoc.selection = [navy, copies];
    expect("color-copy.fill", "#1A2B3C"); // the same fill twice is one color

    // A gradient gives its stops.
    var gradient = rgbDoc.gradients.add();
    gradient.gradientStops[0].color = rgb(255, 0, 0);
    gradient.gradientStops[1].color = rgb(0, 0, 255);
    var paint = new GradientColor();
    paint.gradient = gradient;
    var blend = rect(rgbDoc, 300, paint);
    only(rgbDoc, blend);
    expect("color-copy.fill", "#FF0000\n#0000FF");

    // Nothing selected: no change to the clipboard, and the reason.
    rgbDoc.selection = null;
    ipt.request("test.clipboard", { set: "kept" });
    var none = ipt.request("color-copy.copy", { target: "fill" }).result || {};
    t.check("with nothing selected nothing is copied", none.copied === false && none.reason === "nothing is selected", none);
    t.check("and the clipboard keeps its text", clip() === "kept", clip());

    // A Lab spot color, against Illustrator's own Lab conversion.
    var lab = new LabColor();
    lab.l = 50; lab.a = 20; lab.b = -30;
    var spot = rgbDoc.spots.add();
    spot.name = "Lab Test";
    spot.spotKind = SpotColorKind.SPOTLAB;
    spot.colorType = ColorModel.SPOT;
    spot.color = lab;
    var spotPaint = new SpotColor();
    spotPaint.spot = spot;
    spotPaint.tint = 100;
    var labItem = rect(rgbDoc, 200, spotPaint);
    only(rgbDoc, labItem);
    var labText = run("color-copy.fill-rgb");
    var labExpected = app.convertSampleColor(ImageColorSpace.LAB, [50, 20, -30], ImageColorSpace.RGB, purpose);
    var labGot = /rgb\((\d+), (\d+), (\d+)\)/.exec(labText);
    var close = labGot !== null;
    for (var li = 0; close && li < 3; li++) close = Math.abs(Number(labGot[li + 1]) - Math.round(labExpected[li])) <= 1;
    t.attach("lab", { copied: labText, illustrator: labExpected });
    t.check("a Lab spot color matches Illustrator's conversion within 1", close, { copied: labText, expected: labExpected });
    expect("color-copy.fill-css", "--lab-test: " + run("color-copy.fill") + ";");

    // --- A CMYK document --------------------------------------------------
    // The RGB one stays open behind it until the end: Illustrator's
    // scripting can fault now and then when a call goes on working after a
    // close.
    var cmykDoc = app.documents.add(DocumentColorSpace.CMYK);
    var box = rect(cmykDoc, 700, cmyk(10, 20, 30, 0), cmyk(0, 100, 100, 0));
    only(cmykDoc, box);
    expect("color-copy.fill-cmyk", "cmyk(10%, 20%, 30%, 0%)");
    var r = app.convertSampleColor(ImageColorSpace.CMYK, [10, 20, 30, 0], ImageColorSpace.RGB, purpose);
    expect("color-copy.fill", hex(r));
    expect("color-copy.stroke-cmyk", "cmyk(0%, 100%, 100%, 0%)");
    var r2 = app.convertSampleColor(ImageColorSpace.CMYK, [0, 100, 100, 0], ImageColorSpace.RGB, purpose);
    expect("color-copy.stroke", hex(r2));

    // A global color, by name, and with a tint.
    var brand = cmykDoc.spots.add();
    brand.name = "Brand Blue";
    brand.colorType = ColorModel.PROCESS;
    brand.color = cmyk(100, 50, 0, 0);
    var full = new SpotColor();
    full.spot = brand;
    full.tint = 100;
    var global = rect(cmykDoc, 600, full);
    only(cmykDoc, global);
    expect("color-copy.fill-cmyk", "cmyk(100%, 50%, 0%, 0%)");
    var brandHex = hex(app.convertSampleColor(ImageColorSpace.CMYK, [100, 50, 0, 0], ImageColorSpace.RGB, purpose));
    expect("color-copy.fill-css", "--brand-blue: " + brandHex + ";");
    var named = ipt.request("core.setSettings", { module: "color-copy", patch: { includeSwatchName: true } });
    t.check("swatch names can be added", named.ok === true, named);
    expect("color-copy.fill", brandHex + " Brand Blue");
    ipt.request("core.resetSettings", { module: "color-copy" });
    var half = new SpotColor();
    half.spot = brand;
    half.tint = 50;
    var tinted = rect(cmykDoc, 500, half);
    only(cmykDoc, tinted);
    expect("color-copy.fill-cmyk", "cmyk(50%, 25%, 0%, 0%)");

    // Off: nothing of it runs, and the clipboard is as it was.
    var off = ipt.request("core.setEnabled", { module: "color-copy", enabled: false });
    var whileOff = run("color-copy.fill");
    t.check("switched off, Copy Color leaves the clipboard alone", off.ok === true && off.result.state === "off" &&
        whileOff === "(not copied)", { off: off, got: whileOff });
    var back = ipt.request("core.setEnabled", { module: "color-copy", enabled: true });
    t.check("and on again, it copies", back.ok === true && run("color-copy.fill-cmyk") === "cmyk(50%, 25%, 0%, 0%)", back);
    rgbDoc.close(SaveOptions.DONOTSAVECHANGES);
    cmykDoc.close(SaveOptions.DONOTSAVECHANGES);

    ipt.request("core.resetSettings", { module: "color-copy" });
    if (before !== null && before !== undefined) ipt.request("test.clipboard", { set: before });

    // For color-copy-shortcut.jsx, which runs after a restart and resets it.
    var menu = (ipt.request("test.menu", { id: "color-copy.fill" }).result || {}).item || {};
    if (startShortcut && startShortcut.length === 0) t.check("Copy Fill has no default shortcut", menu.cmdChar === "", menu);
    else t.attach("shortcutAtStart", startShortcut);
    var key = ipt.request("core.setSettings", { module: "color-copy", patch: { fillShortcut: ["Ctrl", "Alt", "9"] } });
    t.check("a Copy Fill shortcut is saved for the next start", key.ok === true, key);
    return t.finish();
})();
