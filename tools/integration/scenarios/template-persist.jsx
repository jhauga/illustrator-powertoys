// The first half of a restart check (template-restart.jsx has the second):
// switch the template module on, change a setting, switch it off. It runs
// after template-module.jsx, which puts the defaults back.
(function () {
    var t = ipt.test("template-persist");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("this build has no template module");

    var on = ipt.request("core.setEnabled", { module: "template", enabled: true });
    t.check("the template module switches on", on.ok === true && on.result.state === "on", on);
    var set = ipt.request("core.setSettings", { module: "template", patch: { greeting: "See you", speed: 4.25 } });
    t.check("two settings change", set.ok === true, set);
    var off = ipt.request("core.setEnabled", { module: "template", enabled: false });
    t.check("then it switches off", off.ok === true && off.result.state === "off", off);

    var menu = (ipt.request("test.menu", { id: "core.settings" }).result || {}).item;
    t.check("PowerToys Settings… sits in Illustrator's Preferences menu group",
        menu && menu.preferencesGroup === true && menu.text === "PowerToys Settings…", menu);
    return t.finish();
})();
