// The core answers core.hello over the script transport, and refuses what it
// does not understand.
(function () {
    var t = ipt.test("hello");

    var hello = ipt.request("core.hello");
    t.check("core.hello succeeds", hello.ok === true, hello);
    var r = hello.result || {};
    t.check("protocol is 1", r.protocol === 1, r);
    t.check("core version is the VERSION file's", r.coreVersion === IPT_EXPECTED.version, r.coreVersion);
    t.check("host version is reported", /^\d+\.\d+\.\d+$/.test(r.hostVersion), r.hostVersion);
    t.check("host version matches the running Illustrator",
        String(r.hostVersion).split(".")[0] === String(app.version).split(".")[0],
        { core: r.hostVersion, app: app.version });
    t.check("platform is reported", r.platform === "windows" || r.platform === "macos", r.platform);
    t.check("safe mode is off", r.safeMode === false, r.safeMode);
    t.check("the response echoes the id and client", hello.id === "it-1" && hello.client === "integration", hello);
    t.attach("hello", r);
    t.attach("appVersion", app.version);

    var unknown = ipt.request("core.noSuchMethod");
    t.check("an unknown method is refused",
        unknown.ok === false && unknown.error && unknown.error.code === "unknownMethod", unknown);

    var malformed = ipt.requestRaw("not json");
    t.check("a malformed request is refused",
        malformed.ok === false && malformed.error && malformed.error.code === "malformed", malformed);

    var otherVersion = ipt.requestRaw('{"v":2,"kind":"request","id":"x","method":"core.hello"}');
    t.check("another protocol version is refused",
        otherVersion.ok === false && otherVersion.error && otherVersion.error.code === "unsupportedVersion",
        otherVersion);

    return t.finish();
})();
