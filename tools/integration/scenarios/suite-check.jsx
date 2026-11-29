// The host hands over every suite the plug-in uses, at the versions this build
// was compiled against. A failure names the suite a module would not get.
(function () {
    var t = ipt.test("suite-check");

    var response = ipt.request("core.suiteCheck");
    t.check("core.suiteCheck succeeds", response.ok === true, response);
    var r = response.result || { suites: [] };
    var refused = [];
    for (var i = 0; i < r.suites.length; i++) {
        if (!r.suites[i].ok) refused.push(r.suites[i].name + " v" + r.suites[i].version + " " + r.suites[i].error);
    }
    t.check("every suite is available", r.suites.length > 0 && refused.length === 0, refused);
    t.attach("hostVersion", r.hostVersion);
    t.attach("sdkApiVersion", r.sdkApiVersion);
    t.attach("suites", r.suites);

    return t.finish();
})();
