/* settings.js - NAV47 on the web: the Settings tab, the page's own settings in one place (as the calculator's settings
 * row, SET GPSSET USB): the times shown, where the position comes from, the display, the GPS, and the data this
 * browser keeps (a backup to a file, read back, or forgotten). A route's own planning settings (sailing, ellipsoid,
 * split, the zones' clearance) stay on the Route card, next to the chart they change. */
const SETTINGS = (() => {
  const $ = id => document.getElementById(id);
  const KEYS = () => Object.keys(localStorage).filter(k => /^nav47(web|fs):/.test(k));
  const count = (pre) => KEYS().filter(k => k.startsWith(pre)).length;
  const get = k => { try { return JSON.parse(localStorage.getItem("nav47web:" + k)); } catch (e) { return null; } };
  const size = () => KEYS().reduce((n, k) => n + k.length + (localStorage.getItem(k) || "").length, 0);

  function dataCard() {
    const lib = get("routes") || {}, objs = get("objects") || [], wpdb = get("wpdb") || [], R = get("route") || {};
    $("setdata").innerHTML = `<table>
      <tr><td>The route on the Route tab</td><td class="num">${(R.wps || []).length} waypoints</td></tr>
      <tr><td>Your routes (Route → Routes)</td><td class="num">${Object.keys(lib).length}</td></tr>
      <tr><td>Your objects</td><td class="num">${objs.length}</td></tr>
      <tr><td>Your waypoints' list</td><td class="num">${wpdb.length}</td></tr>
      <tr><td>Your tide files (Tide, Flow)</td><td class="num">${count("nav47web:tidefile:")}</td></tr>
      <tr><td>The calculator's disk</td><td class="num">${count("nav47fs:")} files</td></tr>
      <tr><td>All together</td><td class="num">${(size() / 1024).toFixed(0)} KB</td></tr></table>`;
  }

  function gpsLine() {
    const g = typeof GPS !== "undefined" ? GPS : null;
    $("setgps").textContent = !g ? "" : g.running() ? (g.following() ? "A GPS is running and the DR follows it." : "A GPS is running; the DR is yours (Manual).")
      : "No GPS running: connect one, replay a log or run the Demo on the GPS tab.";
  }

  function backup() {
    const o = { nav47: "web backup 1", date: new Date().toISOString(), keys: {} };
    KEYS().forEach(k => { o.keys[k] = localStorage.getItem(k); });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(new Blob([JSON.stringify(o)], { type: "application/json" }));
    a.download = "nav47-backup-" + o.date.slice(0, 10) + ".json"; a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
  }
  function restore(f) {
    f.text().then(t => {
      let o; try { o = JSON.parse(t); } catch (e) { o = null; }
      if (!o || !o.keys || !/^web backup/.test(o.nav47 || "")) { alert("Not a NAV47 backup."); return; }
      const ks = Object.keys(o.keys).filter(k => /^nav47(web|fs):/.test(k));
      if (!confirm(`Replace this browser's NAV47 data with the backup of ${(o.date || "").slice(0, 16).replace("T", " ")} (${ks.length} items)?`)) return;
      KEYS().forEach(k => localStorage.removeItem(k));
      try { ks.forEach(k => localStorage.setItem(k, o.keys[k])); } catch (e) { alert("This browser's storage is full: only part of the backup was read."); }
      location.hash = ""; location.reload();
    });
  }

  let wired = false;
  function show() {
    if (!wired) {
      wired = true;
      $("setnight").onclick = () => $("night").click();
      $("setbackup").onclick = backup;
      $("setrestore").onchange = e => { const f = e.target.files[0]; if (f) restore(f); e.target.value = ""; };
      $("setforget").onclick = () => {
        if (!confirm("Forget everything NAV47 keeps in this browser: your routes, objects, waypoints, tide files and the calculator's disk? (Save a backup first.)")) return;
        KEYS().forEach(k => localStorage.removeItem(k)); location.hash = ""; location.reload();
      };
      document.querySelectorAll("[data-goto]").forEach(b => b.onclick = () => APP.showTab(b.dataset.goto));
    }
    $("setnight").classList.toggle("on", document.documentElement.classList.contains("night"));
    gpsLine(); dataCard();
  }
  return { show };
})();
