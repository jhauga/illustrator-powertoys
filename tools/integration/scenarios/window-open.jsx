// The settings window opens from its menu item (Edit > Preferences >
// PowerToys Settings…), and core.openWindow opens only windows it names.
(function () {
    var t = ipt.test("window-open");
    var info = ipt.request("core.getInfo").result || {};

    if (info.testHooks) {
        var ran = ipt.request("test.runMenu", { id: "core.settings" });
        t.check("the Preferences menu item runs", ran.ok === true && ran.result.ran === true, ran);
    } else {
        var opened = ipt.request("core.openWindow", { window: "settings" });
        t.check("core.openWindow opens the settings window", opened.ok === true && opened.result.opened === true, opened);
    }

    var unknown = ipt.request("core.openWindow", { window: "C:\\Windows\\notepad.exe" });
    t.check("anything but a named window is refused",
        unknown.ok === false && unknown.error && unknown.error.code === "unavailable", unknown);
    return t.finish();
})();
