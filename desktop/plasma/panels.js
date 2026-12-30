// Apply only to the single-screen development account.
(function () {
    const all = panels();
    function widget(panel, type) {
        return panel.widgets().find(w => w.type === "org.kde.plasma." + type);
    }
    const dock = all.find(p => widget(p, "icontasks"));
    if (!dock || all.length > 2) throw Error("Expected the Debian task panel");
    let bar = all.find(p => p.id !== dock.id);
    if (bar && !widget(bar, "appmenu")) throw Error("Unexpected second panel");
    if (!bar) bar = new Panel;
    bar.location = "top";
    bar.height = 28;
    bar.lengthMode = "fill";
    bar.hiding = "none";
    function ensure(panel, type) {
        const prior = widget(panel, type);
        if (prior) return prior;
        const old = widget(panel.id === bar.id ? dock : bar, type);
        return panel.addWidget(old || "org.kde.plasma." + type);
    }
    const order = ["kickoff", "appmenu", "panelspacer", "pager", "systemtray", "digitalclock", "showdesktop"];
    order.forEach(t => ensure(bar, t));
    dock.location = "bottom";
    dock.height = 58;
    dock.alignment = "center";
    dock.lengthMode = "fit";
    dock.hiding = "none";
    const tasks = widget(dock, "icontasks");
    tasks.currentConfigGroup = ["General"];
    tasks.writeConfig("launchers", ["applications:org.kde.dolphin.desktop", "applications:org.kde.konsole.desktop", "applications:systemsettings.desktop"]);
    ensure(dock, "trash");
    print(bar.id + " " + order.map(t => widget(bar, t).id).join(";"));
})();
