// For the load check in another Illustrator version (such as 2027,
// 31.0.0): with the build installed there, shows whether PowerToys loaded
// and whether Illustrator handed over every suite its core and modules use.
// Run from File > Scripts > Other Script...
(function () {
    function ask(method) {
        var answer = app.sendScriptMessage("IllustratorPowerToys", "ipt.request",
            '{"v":1,"kind":"request","id":"suite-check","client":"sitting","method":"' + method + '","params":{}}');
        try {
            return eval("(" + answer + ")");
        } catch (e) {
            return { ok: false, text: answer };
        }
    }
    var info = ask("core.getInfo");
    if (!info || !info.ok) {
        alert("PowerToys did not answer: it is not loaded in Illustrator " + app.version + ".\n\n" + (info && info.text ? info.text : ""));
        return;
    }
    var check = ask("core.suiteCheck");
    var r = check.ok ? check.result : { suites: [], failed: -1 };
    var refused = [];
    for (var i = 0; i < r.suites.length; i++) if (!r.suites[i].ok) refused.push(r.suites[i].name + " v" + r.suites[i].version);
    alert("PowerToys " + info.result.version + " is loaded in Illustrator " + r.hostVersion + ".\n" +
        (r.suites.length - refused.length) + " of " + r.suites.length + " suites handed over." +
        (refused.length ? "\n\nRefused:\n" + refused.join("\n") : ""));
})();
