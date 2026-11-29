// Helpers for integration scenarios. The runners (run.ps1, run.sh) join a
// short prelude defining IPT_EXPECTED, IPT_STEP and IPT_CARRY, this file,
// and one scenario into a single script and run it in Illustrator. A
// scenario's last expression is the string its test's finish() (or, for a
// scenario in steps, next()) returns.
//
// ExtendScript has no JSON object, so this file carries a small one.
//
// A scenario adds or opens the next document before it closes the last
// one, and closes documents late in a step where it can: Illustrator
// 30.8's scripting can fault (an access violation, seen as
// RPC_E_SERVERFAULT, a hang or a crash) when the last document closes and
// another comes in the same call, with or without the plug-in, and now and
// then when a call goes on working after a close.

var ipt = (function () {
    var PLUGIN = "IllustratorPowerToys";
    var SELECTOR = "ipt.request";
    var nextId = 1;

    function quote(text) {
        var out = '"';
        for (var i = 0; i < text.length; i++) {
            var c = text.charAt(i);
            var code = text.charCodeAt(i);
            if (c === '"') out += '\\"';
            else if (c === "\\") out += "\\\\";
            else if (c === "\n") out += "\\n";
            else if (c === "\r") out += "\\r";
            else if (c === "\t") out += "\\t";
            else if (code < 0x20) out += "\\u" + ("000" + code.toString(16)).slice(-4);
            else out += c;
        }
        return out + '"';
    }

    function stringify(value) {
        if (value === null || value === undefined) return "null";
        var type = typeof value;
        if (type === "boolean") return value ? "true" : "false";
        if (type === "number") return isFinite(value) ? String(value) : "null";
        if (type === "string") return quote(value);
        if (value instanceof Array) {
            var items = [];
            for (var i = 0; i < value.length; i++) items.push(stringify(value[i]));
            return "[" + items.join(",") + "]";
        }
        var fields = [];
        for (var key in value) {
            if (!value.hasOwnProperty(key) || value[key] === undefined) continue;
            fields.push(quote(key) + ":" + stringify(value[key]));
        }
        return "{" + fields.join(",") + "}";
    }

    // Parses JSON written by the core, which this harness trusts.
    function parse(text) {
        return eval("(" + text + ")");
    }

    function requestRaw(text) {
        var out = app.sendScriptMessage(PLUGIN, SELECTOR, text);
        try {
            return parse(out);
        } catch (e) {
            return { ok: false, error: { code: "harness", message: "Not JSON: " + out } };
        }
    }

    function request(method, params) {
        var id = "it-" + (nextId++);
        return requestRaw(stringify({
            v: 1, kind: "request", id: id, client: "integration", method: method, params: params || {}
        }));
    }

    function test(name) {
        var checks = [];
        var data = {};
        return {
            check: function (label, condition, detail) {
                checks.push({ label: label, ok: !!condition, detail: condition ? undefined : stringify(detail) });
            },
            attach: function (key, value) { data[key] = value; },
            // For a scenario this build cannot run; counts as passed.
            skip: function (reason) {
                return stringify({ name: name, ok: true, skipped: true, reason: reason, checks: [] });
            },
            finish: function () {
                var ok = checks.length > 0;
                for (var i = 0; i < checks.length; i++) ok = ok && checks[i].ok;
                return stringify({ name: name, ok: ok, checks: checks, data: data });
            },
            // Ends this step: the runner lets Illustrator idle for afterMs,
            // then runs the scenario again with IPT_STEP one higher and
            // IPT_CARRY set to carry. Checks from every step are kept.
            next: function (afterMs, carry) {
                var ok = true;
                for (var i = 0; i < checks.length; i++) ok = ok && checks[i].ok;
                return stringify({ name: name, ok: ok, checks: checks, data: data, next: { afterMs: afterMs, carry: carry } });
            },
            // Runs this same step again after afterMs, up to tries times in
            // all, while Illustrator is still busy with deferred work (right
            // after startup its first idle ticks can be slow). Returns null
            // when out of tries, so the step goes on and its checks fail.
            again: function (afterMs, carry, tries) {
                var tried = (carry && carry.tried) || 0;
                if (tried + 1 >= (tries || 10)) return null;
                var next = {};
                for (var key in carry) if (carry.hasOwnProperty(key)) next[key] = carry[key];
                next.tried = tried + 1;
                return stringify({ name: name, ok: true, checks: [], data: data, next: { afterMs: afterMs, carry: next, again: true } });
            }
        };
    }

    // A UTF-8 text file, or null when it cannot be read.
    function readText(path) {
        var file = new File(String(path).replace(/\\/g, "/"));
        if (!file.exists) return null;
        file.encoding = "UTF-8";
        if (!file.open("r")) return null;
        var text = file.read();
        file.close();
        return text;
    }

    function find(list, id) {
        for (var i = 0; i < (list || []).length; i++) {
            if (list[i].id === id) return list[i];
        }
        return null;
    }

    return {
        request: request, requestRaw: requestRaw, stringify: stringify, parse: parse, test: test,
        readText: readText, find: find
    };
})();
