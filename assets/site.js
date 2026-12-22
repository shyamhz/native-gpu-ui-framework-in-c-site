// Static docs behaviour: sidebar (mobile/desktop), collapsible TOC groups,
// theme toggle, client search over search-index.json. No frameworks.
(function () {
  "use strict";

  var COLLAPSED_KEY = "field-ledger-collapsed-parts";
  var THEME_KEY = "field-ledger-theme";
  var PLACE_KEY = "field-ledger-reading-place";

  function storageGet(key, fallback) {
    try {
      var v = localStorage.getItem(key);
      return v === null ? fallback : v;
    } catch (e) { return fallback; }
  }
  function storageSet(key, value) {
    try { localStorage.setItem(key, value); } catch (e) {}
  }

  /* ---------- Theme toggle ---------- */
  var themeBtn = document.getElementById("theme-toggle");
  function setThemeLabel() {
    if (!themeBtn) return;
    var dark = document.documentElement.dataset.theme === "dark";
    themeBtn.title = dark ? "Switch to light theme" : "Switch to dark theme";
    themeBtn.setAttribute("aria-label", dark ? "Switch to light theme" : "Switch to dark theme");
  }
  if (themeBtn) {
    setThemeLabel();
    themeBtn.addEventListener("click", function () {
      var next = document.documentElement.dataset.theme === "dark" ? "light" : "dark";
      document.documentElement.dataset.theme = next;
      storageSet(THEME_KEY, next);
      setThemeLabel();
    });
  }

  /* ---------- Sidebar toggle ---------- */
  var sidebarToggle = document.getElementById("sidebar-toggle");
  function isMobile() { return window.matchMedia("(max-width: 900px)").matches; }
  function syncSidebarButton() {
    if (!sidebarToggle) return;
    var open = isMobile()
      ? document.body.classList.contains("sidebar-open")
      : !document.body.classList.contains("sidebar-collapsed");
    sidebarToggle.setAttribute("aria-expanded", open ? "true" : "false");
    document.querySelector("main").inert = open && isMobile();
  }
  if (sidebarToggle) {
    syncSidebarButton();
    sidebarToggle.addEventListener("click", function () {
      if (isMobile()) {
        document.body.classList.toggle("sidebar-open");
      } else {
        document.body.classList.toggle("sidebar-collapsed");
      }
      syncSidebarButton();
      if (isMobile() && document.body.classList.contains("sidebar-open")) {
        sidebarEl.focus({preventScroll:true});
        revealCurrent();
      }
    });
    function dismissDrawer() {
      document.body.classList.remove("sidebar-open");
      syncSidebarButton();
    }
    window.matchMedia("(max-width: 900px)").addEventListener("change", function () {
      dismissDrawer();
      if (!isMobile()) revealCurrent();
    });
    document.querySelector(".shade").addEventListener("click", dismissDrawer);
    document.addEventListener("keydown", function (e) {
      if (e.key === "Escape" && document.body.classList.contains("sidebar-open")) {
        dismissDrawer();
        sidebarToggle.focus();
      }
    });
    // Close the mobile drawer after choosing a chapter.
    document.querySelectorAll(".toc a").forEach(function (a) {
      a.addEventListener("click", function () {
        if (isMobile()) {
          document.body.classList.remove("sidebar-open");
          syncSidebarButton();
        }
      });
    });
  }

  /* ---------- Collapsible TOC part groups ---------- */
  var groups = Array.prototype.slice.call(document.querySelectorAll(".toc-group"));
  function storedCollapsed() {
    try {
      var raw = storageGet(COLLAPSED_KEY, "");
      if (!raw) {
        var overview = document.querySelector(".toc-preface .active");
        return groups.slice(overview ? 1 : 0).map(function (g) { return g.dataset.part; });
      }
      var arr = JSON.parse(raw);
      return Array.isArray(arr) ? arr : [];
    } catch (e) { return []; }
  }
  function applyGroup(group, collapsed) {
    group.classList.toggle("collapsed", collapsed);
    var btn = group.querySelector(".toc-toggle");
    if (btn) btn.setAttribute("aria-expanded", collapsed ? "false" : "true");
  }
  function persistGroups() {
    var labels = groups
      .filter(function (g) { return g.classList.contains("collapsed"); })
      .map(function (g) { return g.getAttribute("data-part") || ""; })
      .filter(Boolean);
    storageSet(COLLAPSED_KEY, JSON.stringify(labels));
  }
  if (groups.length) {
    var collapsedSet = storedCollapsed();
    groups.forEach(function (group) {
      var label = group.getAttribute("data-part") || "";
      var isCurrent = group.classList.contains("has-active");
      // The part containing the current chapter always starts open.
      applyGroup(group, !isCurrent && collapsedSet.indexOf(label) !== -1);
      var btn = group.querySelector(".toc-toggle");
      if (btn) {
        btn.addEventListener("click", function () {
          applyGroup(group, !group.classList.contains("collapsed"));
          persistGroups();
        });
      }
    });
    var expandBtn = document.getElementById("toc-expand-all");
    var collapseBtn = document.getElementById("toc-collapse-all");
    if (expandBtn) {
      expandBtn.addEventListener("click", function () {
        groups.forEach(function (g) { applyGroup(g, false); });
        document.querySelectorAll(".toc-prerequisites").forEach(function (branch) {
          branch.open = true;
        });
        persistGroups();
      });
    }
    if (collapseBtn) {
      collapseBtn.addEventListener("click", function () {
        groups.forEach(function (g) {
          // Keep the current chapter's part open.
          applyGroup(g, !g.classList.contains("has-active"));
        });
        document.querySelectorAll(".toc-prerequisites").forEach(function (branch) {
          branch.open = !!branch.querySelector("a.active");
        });
        persistGroups();
      });
    }
    var active = document.querySelector(".toc a.active");
    if (!isMobile()) revealCurrent();
  }

  function readerScale() {
    return Number.parseFloat(getComputedStyle(document.body).zoom) || 1;
  }

  function revealCurrent() {
    if (!active) return;
    var toc = active.closest(".toc");
    var offset = (active.getBoundingClientRect().top - toc.getBoundingClientRect().top) / readerScale();
    if (offset < 0 || offset + active.offsetHeight > toc.clientHeight)
      toc.scrollTop += offset - toc.clientHeight / 3;
  }

  /* ---------- TOC: jump to current + chapter filter ---------- */
  var currentBtn = document.getElementById("toc-current");
  if (currentBtn) {
    currentBtn.addEventListener("click", function () {
      var a = document.querySelector(".toc a.active");
      if (!a) return;
      filterInput.value = "";
      applyTocFilter();
      var g = a.closest(".toc-group");
      if (g) { applyGroup(g, false); persistGroups(); }
      var branch = a.closest(".toc-prerequisites");
      if (branch) branch.open = true;
      revealCurrent();
      a.focus({preventScroll:true});
    });
  }
  var filterInput = document.getElementById("toc-filter");
  var noResults = document.getElementById("toc-noresults");
  var sidebarEl = document.getElementById("sidebar");
  function applyTocFilter() {
    if (!filterInput) return;
    var q = filterInput.value.trim().toLowerCase();
    var anyVisible = false;
    groups.forEach(function (g) {
      var toggle = g.querySelector(".toc-toggle");
      var label = toggle.querySelector(".part-name").textContent.toLowerCase();
      toggle.disabled = !!q;
      toggle.setAttribute("aria-expanded", String(!!q || !g.classList.contains("collapsed")));
      var gHit = !!q && label.indexOf(q) !== -1;
      var visibleChapters = 0;
      g.querySelectorAll(".toc-items > li").forEach(function (li) {
        var chapterHit = !q || gHit || li.firstElementChild.textContent.toLowerCase().includes(q);
        var branch = li.querySelector(".toc-prerequisites");
        var childHit = false;
        if (branch) {
          var showAll = chapterHit || branch.querySelector("summary").textContent.toLowerCase().includes(q);
          branch.querySelectorAll("li").forEach(function (child) {
            child.hidden = !showAll && !child.textContent.toLowerCase().includes(q);
            if (!child.hidden) childHit = true;
          });
          branch.hidden = !childHit;
          if (q) {
            if (!("beforeFilter" in branch.dataset)) branch.dataset.beforeFilter = String(branch.open);
            branch.open = childHit;
          } else if ("beforeFilter" in branch.dataset) {
            branch.open = branch.dataset.beforeFilter === "true";
            delete branch.dataset.beforeFilter;
          }
        }
        li.hidden = !chapterHit && !childHit;
        if (!li.hidden) visibleChapters += 1;
      });
      g.hidden = visibleChapters === 0;
      toggle.querySelector(".toc-count").textContent = visibleChapters;
      if (!g.hidden) anyVisible = true;
    });
    var preface = document.querySelector(".toc-preface");
    if (preface) {
      preface.querySelectorAll("a").forEach(function (a) {
        var hit = !q || a.textContent.toLowerCase().indexOf(q) !== -1;
        a.hidden = !hit;
        if (hit) anyVisible = true;
      });
    }
    if (sidebarEl) sidebarEl.classList.toggle("toc-filtering", !!q);
    expandBtn.disabled = collapseBtn.disabled = !!q;
    document.querySelector(".toc").scrollTop = 0;
    if (noResults) noResults.hidden = !q || anyVisible;
  }
  if (filterInput) {
    filterInput.addEventListener("input", applyTocFilter);
    filterInput.addEventListener("keydown", function (e) {
      if (e.key === "Escape" && filterInput.value) {
        e.stopPropagation();
        filterInput.value = "";
        applyTocFilter();
        revealCurrent();
      }
    });
  }

  /* ---------- Client search ---------- */
  var searchInput = document.getElementById("site-search");
  var resultsBox = document.getElementById("search-results");
  var searchIndex = null;
  var searchLoading = null;

  function loadIndex() {
    if (searchIndex) return Promise.resolve(searchIndex);
    if (!searchLoading) {
      searchLoading = fetch("search-index.json")
        .then(function (r) { if (!r.ok) throw Error(); return r.json(); })
        .then(function (data) { searchIndex = data; return data; })
        .catch(function () { searchLoading = null; });
    }
    return searchLoading;
  }

  function snippetFor(text, terms) {
    var lower = text.toLowerCase();
    var best = -1;
    terms.forEach(function (t) {
      var i = lower.indexOf(t);
      if (i !== -1 && (best === -1 || i < best)) best = i;
    });
    if (best === -1) return text.slice(0, 160);
    var start = Math.max(0, best - 60);
    var end = Math.min(text.length, best + 120);
    return (start > 0 ? "…" : "") + text.slice(start, end) + (end < text.length ? "…" : "");
  }

  function runSearch(query) {
    if (!resultsBox || !searchIndex) return;
    var terms = query.toLowerCase().split(/\s+/).filter(Boolean);
    if (!terms.length) { resultsBox.hidden = true; resultsBox.innerHTML = ""; return; }
    var scored = [];
    searchIndex.forEach(function (entry) {
      var title = (entry.t || "").toLowerCase();
      var heads = (entry.h || []).join(" ").toLowerCase();
      var body = (entry.x || "").toLowerCase();
      var score = 0;
      terms.forEach(function (term) {
        if (title.indexOf(term) !== -1) score += 12;
        if (heads.indexOf(term) !== -1) score += 5;
        var idx = 0, count = 0;
        while (count < 8) {
          var found = body.indexOf(term, idx);
          if (found === -1) break;
          count++; idx = found + term.length;
        }
        score += count;
      });
      if (score > 0) scored.push({ entry: entry, score: score });
    });
    scored.sort(function (a, b) { return b.score - a.score; });
    resultsBox.innerHTML = "";
    if (!scored.length) {
      var empty = document.createElement("span");
      empty.className = "sr-empty";
      empty.textContent = "No results for “" + query + "”.";
      resultsBox.appendChild(empty);
    } else {
      scored.slice(0, 14).forEach(function (r) {
        var a = document.createElement("a");
        a.href = r.entry.u;
        var t = document.createElement("span");
        t.className = "sr-title";
        t.textContent = r.entry.t;
        var s = document.createElement("span");
        s.className = "sr-snippet";
        s.textContent = snippetFor(r.entry.x || "", terms);
        a.appendChild(t); a.appendChild(s);
        resultsBox.appendChild(a);
      });
    }
    resultsBox.hidden = false;
  }

  if (searchInput && resultsBox) {
    searchInput.addEventListener("input", function () {
      var q = searchInput.value.trim();
      if (!q) { resultsBox.hidden = true; resultsBox.innerHTML = ""; return; }
      if (!searchIndex) {
        resultsBox.hidden = false;
        resultsBox.textContent = "Loading book index…";
      }
      loadIndex().then(function () {
        if (document.activeElement !== searchInput || searchInput.value.trim() !== q) return;
        if (searchIndex) runSearch(q);
        else resultsBox.textContent = "Search unavailable. Check your connection and type again.";
      });
    });
    searchInput.addEventListener("focus", function () {
      dismissDrawer();
      loadIndex();
      if (searchInput.value) searchInput.dispatchEvent(new Event("input"));
    });
    document.querySelector(".searchbox").addEventListener("focusout", function (e) {
      if (!this.contains(e.relatedTarget)) resultsBox.hidden = true;
    });
    searchInput.addEventListener("keydown", function (e) {
      if (e.key === "Enter") {
        var first = resultsBox.querySelector("a");
        if (first && !resultsBox.hidden) window.location.href = first.href;
      } else if (e.key === "Escape") {
        resultsBox.hidden = true;
        searchInput.blur();
      }
    });
    document.addEventListener("click", function (e) {
      if (!e.target.closest(".searchbox")) resultsBox.hidden = true;
    });
    // "/" or Ctrl/Cmd-K focuses search (when not already typing somewhere).
    document.addEventListener("keydown", function (e) {
      var t = e.target;
      var typing = t && (t.tagName === "INPUT" || t.tagName === "TEXTAREA" || t.tagName === "SELECT" || t.isContentEditable);
      if (!typing && e.key === "/") {
        e.preventDefault();
        searchInput.focus();
        searchInput.select();
      } else if ((e.ctrlKey || e.metaKey) && (e.key === "k" || e.key === "K")) {
        e.preventDefault();
        searchInput.focus();
        searchInput.select();
      }
    });
  }
  /* In-page navigation stays local to the chapter. */
  var sections = document.querySelector(".sections");
  var wide = matchMedia("(min-width: 1240px)");
  function adaptOutline() { if (sections) sections.open = wide.matches; }
  adaptOutline();
  wide.addEventListener("change", adaptOutline);
  var links = sections ? Array.from(sections.querySelectorAll("a")) : [];
  var position = sections?.querySelector(".section-position");
  var headings = links.map(function (a) { return document.getElementById(a.hash.slice(1)); });
  sections?.addEventListener("click", function (e) {
    var link = e.target.closest("a");
    if (wide.matches || !link || e.ctrlKey || e.metaKey || e.shiftKey || e.altKey) return;
    var heading = document.getElementById(link.hash.slice(1));
    if (!heading) return;
    sections.open = false;
    heading.tabIndex = -1;
    heading.focus({preventScroll:true});
  });
  var progress = document.querySelector(".progress");
  // Save a section, not pixels: line wrapping changes with window and font size.
  var resume = document.querySelector(".resume");
  if (resume) {
    function showPlace() {
      var place = storageGet(PLACE_KEY, "").split("#");
      var chapter = Array.from(document.querySelectorAll(".toc-items a")).find(function (a) {
        return a.getAttribute("href") === place[0];
      });
      resume.hidden = !chapter;
      if (!chapter) return;
      resume.href = chapter.href;
      if (place[1]) resume.hash = place[1];
      resume.textContent = "Continue reading: " + chapter.textContent.trim();
    }
    showPlace();
    window.addEventListener("pageshow", showPlace);
  } else {
    window.addEventListener("pagehide", function () {
      var chapter = document.querySelector(".toc-items a.active");
      if (chapter) storageSet(PLACE_KEY, chapter.getAttribute("href") +
        (document.body.dataset.page === document.body.dataset.chapter && selected && scrollY > 100 ? selected.hash : ""));
    });
  }
  var selected;
  function revealSection() {
    if (!selected || !sections.open) return;
    var panel = selected.parentNode;
    var y = (selected.getBoundingClientRect().top - panel.getBoundingClientRect().top) / readerScale();
    if (y < 0 || y + selected.offsetHeight > panel.clientHeight)
      panel.scrollTop += y - panel.clientHeight / 2;
  }
  sections?.addEventListener("toggle", revealSection);
  function updateReading() {
    var range = document.documentElement.scrollHeight - innerHeight;
    progress.style.transform = "scaleX(" + (range > 0 ? Math.min(1, Math.max(0, scrollY / range)) : 0) + ")";
    var index = 0;
    var sectionThreshold = 105 * readerScale();
    while (index + 1 < headings.length && headings[index + 1].getBoundingClientRect().top <= sectionThreshold) index++;
    if (range > 0 && scrollY >= range - 1) index = links.length - 1;
    var link = links[index];
    if (!link || selected === link) return;
    if (selected) selected.removeAttribute("aria-current");
    selected = link;
    link.setAttribute("aria-current", "location");
    position.textContent = (index + 1) + " / " + links.length;
    if (wide.matches) revealSection();
  }
  window.addEventListener("scroll", updateReading, {passive:true});
  window.addEventListener("resize", updateReading);
  document.fonts.ready.then(updateReading);
  updateReading();

  document.querySelectorAll(".highlight:not(.output) pre").forEach(function (pre) {
    if (!navigator.clipboard) return;
    var copy = document.createElement("button");
    copy.className = "copy";
    copy.textContent = "Copy";
    copy.setAttribute("aria-label", "Copy code");
    copy.addEventListener("click", async function () {
      try {
        await navigator.clipboard.writeText(pre.textContent);
        copy.textContent = "Copied";
      } catch (err) { copy.textContent = "Select text to copy"; }
      setTimeout(function () { copy.textContent = "Copy"; }, 2000);
    });
    pre.before(copy);
  });
})();
