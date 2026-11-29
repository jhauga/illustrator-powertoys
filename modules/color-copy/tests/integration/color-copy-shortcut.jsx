// launch: restart
// After a restart, the Copy Fill shortcut color-copy.jsx saved is the menu
// item's key. Resets the module's settings afterwards.
(function () {
    var t = ipt.test("color-copy-shortcut");
    var info = ipt.request("core.getInfo").result || {};
    if (!info.testHooks) return t.skip("menu items are read through a test hook");

    var menu = (ipt.request("test.menu", { id: "color-copy.fill" }).result || {}).item || {};
    t.check("Copy Fill sits in Edit > Copy Color", menu.group === "IllustratorPowerToys Copy Color Group", menu);
    // Windows shows the key after the label and a backspace character.
    t.check("Copy Fill has the saved shortcut, Ctrl+Alt+9", menu.cmdChar === "9" && /Alt\+Ctrl\+9$/.test(menu.text), menu);
    var stroke = (ipt.request("test.menu", { id: "color-copy.stroke-hex" }).result || {}).item || {};
    t.check("the HEX item sits in its own submenu", stroke.text === "HEX" &&
        stroke.group === "IllustratorPowerToys Copy Color Copy Stroke As Group", stroke);

    var reset = ipt.request("core.resetSettings", { module: "color-copy" });
    t.check("the settings go back to their defaults", reset.ok === true, reset);
    return t.finish();
})();
