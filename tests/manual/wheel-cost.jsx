// For a test sitting, with a test build and Scroll Boost on: after turning
// the wheel over Illustrator's canvas and panels with Illustrator in front,
// shows the input hook's time for each wheel event (budget: under 50
// microseconds). Run from File > Scripts > Other Script...
(function () {
    var answer = app.sendScriptMessage("IllustratorPowerToys", "ipt.request",
        '{"v":1,"kind":"request","id":"wheel-cost","client":"sitting","method":"test.input","params":{}}');
    var reply = null;
    try {
        reply = eval("(" + answer + ")");
    } catch (e) {
        reply = null;
    }
    if (!reply || !reply.ok || !reply.result || !reply.result.wheelCost) {
        alert("PowerToys did not answer with the hook's times. Is this a test build, with Scroll Boost on?\n\n" + answer);
        return;
    }
    var c = reply.result.wheelCost;
    var round = function (n) { return Math.round(n * 10) / 10; };
    alert("Wheel events the hook handled: " + c.events +
        "\nAverage: " + round(c.meanUs) + " microseconds" +
        "\nLongest: " + round(c.maxUs) + " microseconds" +
        "\nLast: " + round(c.lastUs) + " microseconds" +
        "\n\nBudget: under 50 microseconds an event.");
})();
