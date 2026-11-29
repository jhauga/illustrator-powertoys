// launch: restart
// After a restart, what template-persist.jsx left is still there: the
// template module is off and keeps its changed settings.
(function () {
    var t = ipt.test("template-restart");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("this build has no template module");

    var template = ipt.find((ipt.request("core.listModules").result || {}).modules, "template");
    t.check("the template module is still off", template && template.enabled === false && template.state === "off", template);
    var values = (ipt.request("core.getSettings", { module: "template" }).result || {}).values || {};
    t.check("its settings kept their values", values.greeting === "See you" && values.speed === 4.25, values);

    var reset = ipt.request("core.resetSettings", { module: "template" });
    t.check("and Reset puts the defaults back", reset.ok === true && reset.result.values.greeting === "Hello", reset);
    return t.finish();
})();
