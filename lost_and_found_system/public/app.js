//  app.js  -  front end logic
//  Talks to the C++ server through fetch() requests and redraws the page with the answers.

let token = sessionStorage.getItem("token");
let user_name = sessionStorage.getItem("name");
let user_role = sessionStorage.getItem("role");
let options = { categories: [], locations: [] };
let login_mode = "STUDENT";
let current_page = "";

// Helpers

async function api(method, path, data) {
    const settings = { method: method, headers: { "X-Token": token || "" } };

    if (data) {
        settings.body = new URLSearchParams(data);
    }

    const response = await fetch(path, settings);
    const result = await response.json();

    if (response.status === 401 && token) {
        logout_local();
    }
    if (!response.ok) {
        throw new Error(result.error || "Something went wrong.");
    }
    return result;
}

function safe(text) {
    const div = document.createElement("div");
    div.textContent = text == null ? "" : String(text);
    return div.innerHTML;
}

function pill(status) {
    return `<span class="pill ${safe(status)}">${safe(status)}</span>`;
}

let toast_timer = null;

function toast(message, is_error) {
    const box = document.getElementById("toast");
    box.textContent = message;
    box.className = is_error ? "toast error" : "toast";
    clearTimeout(toast_timer);
    toast_timer = setTimeout(() => box.classList.add("hidden"), 3200);
}

function page_head(title, subtitle, extra) {
    return `<div class="page-head">
                <div><h2>${title}</h2><p>${subtitle}</p></div>
                ${extra || ""}
            </div>`;
}

function empty_box(message) {
    return `<div class="card empty">${message}</div>`;
}

function item_side(item, label) {
    let reporter = "";
    if (item.reporter) {
        reporter = `<p>Reported by <b>${safe(item.reporter)}</b></p>`;
    }
    return `<div class="side">
                ${pill(item.type)} <span class="muted">#${item.id}</span>
                <h3>${safe(item.name)}</h3>
                <p>${safe(item.category)} &middot; ${safe(item.location)}</p>
                <p>"${safe(item.description)}"</p>
                <p>${safe(item.date)} &middot; ${label}</p>
                ${reporter}
            </div>`;
}

function items_table(items, show_reporter) {
    if (items.length === 0) {
        return empty_box("No reports yet.");
    }

    let rows = "";
    for (const item of items) {
        rows += `<tr>
                    <td>#${item.id}</td>
                    <td>${pill(item.type)}</td>
                    <td><b>${safe(item.name)}</b><div class="muted">${safe(item.description)}</div></td>
                    <td>${safe(item.category)}</td>
                    <td>${safe(item.location)}</td>
                    ${show_reporter ? `<td>${safe(item.reporter)}</td>` : ""}
                    <td class="nowrap">${safe(item.date)}</td>
                    <td>${pill(item.status)}</td>
                 </tr>`;
    }

    return `<div class="card table-wrap"><table>
                <tr><th>ID</th><th>Type</th><th>Item</th><th>Category</th><th>Location</th>
                ${show_reporter ? "<th>Reporter</th>" : ""}<th>Date</th><th>Status</th></tr>
                ${rows}
            </table></div>`;
}

// LOGIN PAGE

function set_login_mode(mode) {
    login_mode = mode;

    for (const tab of document.querySelectorAll("#login-tabs .tab")) {
        tab.classList.toggle("active", tab.dataset.mode === mode);
    }

    const titles = { STUDENT: "Student login", ADMIN: "Admin login", REGISTER: "Create a student account" };
    document.getElementById("login-title").textContent = titles[mode];
    document.getElementById("login-button").textContent = mode === "REGISTER" ? "Create account" : "Log in";
    document.getElementById("fullname-row").classList.toggle("hidden", mode !== "REGISTER");
}

async function submit_login(event) {
    event.preventDefault();
    const form = new FormData(event.target);

    try {
        if (login_mode === "REGISTER") {
            await api("POST", "/api/register", {
                username: form.get("username"),
                full_name: form.get("full_name"),
                password: form.get("password")
            });
            toast("Account created. You can log in now.");
            set_login_mode("STUDENT");
            return;
        }

        const result = await api("POST", "/api/login", {
            username: form.get("username"),
            password: form.get("password"),
            role: login_mode
        });

        token = result.token;
        user_name = result.name;
        user_role = result.role;
        sessionStorage.setItem("token", token);
        sessionStorage.setItem("name", user_name);
        sessionStorage.setItem("role", user_role);
        event.target.reset();
        start_app();
    } catch (error) {
        toast(error.message, true);
    }
}

function logout_local() {
    token = null;
    sessionStorage.clear();
    document.getElementById("toast").classList.add("hidden");
    document.getElementById("app-screen").classList.add("hidden");
    document.getElementById("login-screen").classList.remove("hidden");
}

async function logout() {
    try {
        await api("POST", "/api/logout", {});
    } catch (error) {
        // already logged out on the server, nothing to do
    }
    logout_local();
}

// Page Navigation

const student_pages = [
    { id: "home", title: "Home" },
    { id: "report", title: "Report item" },
    { id: "my_items", title: "My reports" },
    { id: "matches", title: "Matches" },
    { id: "my_claims", title: "My claims" }
];

const admin_pages = [
    { id: "overview", title: "Overview" },
    { id: "pending", title: "Pending claims" },
    { id: "to_close", title: "Ready to close" },
    { id: "all_items", title: "All items" }
];

async function draw_nav() {
    const pages = user_role === "ADMIN" ? admin_pages : student_pages;
    let counts = {};

    try {
        if (user_role === "ADMIN") {
            const stats = await api("GET", "/api/admin/stats");
            counts.pending = stats.pending;
            counts.to_close = stats.accepted;
        } else {
            const matches = await api("GET", "/api/my/matches");
            counts.matches = matches.filter(m => !m.claimed).length;
        }
    } catch (error) {
        counts = {};
    }

    let html = "";
    for (const page of pages) {
        const active = page.id === current_page ? "active" : "";
        const badge = counts[page.id] ? `<span class="count">${counts[page.id]}</span>` : "";
        html += `<button class="${active}" onclick="go('${page.id}')">${page.title}${badge}</button>`;
    }
    document.getElementById("nav").innerHTML = html;
}

async function go(page_id) {
    current_page = page_id;
    const page = document.getElementById("page");
    const renderers = {
        home: render_home,
        report: render_report,
        my_items: render_my_items,
        matches: render_matches,
        my_claims: render_my_claims,
        overview: render_overview,
        pending: render_pending,
        to_close: render_to_close,
        all_items: render_all_items
    };

    draw_nav();
    try {
        page.innerHTML = await renderers[page_id]();
    } catch (error) {
        page.innerHTML = empty_box(safe(error.message));
    }
}

async function start_app() {
    document.getElementById("login-screen").classList.add("hidden");
    document.getElementById("app-screen").classList.remove("hidden");
    document.getElementById("user-name").textContent = user_name;
    document.getElementById("user-role").textContent = user_role === "ADMIN" ? "Admin" : "Student";

    options = await api("GET", "/api/options");
    go(user_role === "ADMIN" ? "overview" : "home");
}

// STUDENT PAGE

async function render_home() {
    const matches = await api("GET", "/api/my/matches");
    const claims = await api("GET", "/api/my/claims");
    const items = await api("GET", "/api/my/items");

    const new_matches = matches.filter(m => !m.claimed).length;
    const accepted = claims.filter(c => c.status === "ACCEPTED").length;

    let notices = "";
    if (new_matches > 0) {
        notices += `<div class="notice good">${new_matches} found item(s) may be yours.
                    <button class="btn small" onclick="go('matches')">View matches</button></div>`;
    }
    if (accepted > 0) {
        notices += `<div class="notice good">${accepted} claim(s) accepted. Collect your item from the Lost &amp; Found office.</div>`;
    }
    if (notices === "") {
        notices = `<div class="notice info">No new notifications. We'll show matches here as soon as something similar is found.</div>`;
    }

    const lost_count = items.filter(i => i.type === "LOST").length;
    const found_count = items.filter(i => i.type === "FOUND").length;

    return page_head(`Hi, ${safe(user_name)}`, "Here's what's happening with your reports.")
        + notices
        + `<div class="grid cols-3" style="margin-top:16px">
               <div class="card stat"><div class="label">Items I lost</div><div class="value">${lost_count}</div></div>
               <div class="card stat"><div class="label">Items I found</div><div class="value">${found_count}</div></div>
               <div class="card stat"><div class="label">My claims</div><div class="value">${claims.length}</div></div>
           </div>
           <div class="grid cols-2" style="margin-top:16px">
               <button class="btn primary" onclick="open_report('LOST')">I lost something</button>
               <button class="btn" onclick="open_report('FOUND')">I found something</button>
           </div>`;
}

let report_type = "LOST";

function open_report(type) {
    report_type = type;
    go("report");
}

function pick_type(type) {
    report_type = type;
    for (const box of document.querySelectorAll(".type-option")) {
        box.classList.toggle("active", box.dataset.type === type);
    }
    document.getElementById("where-label").firstChild.textContent =
        type === "LOST" ? "Where did you lose it?" : "Where did you find it?";
}

async function render_report() {
    let category_options = `<option value="">Choose a category</option>`;
    for (const c of options.categories) {
        category_options += `<option>${safe(c)}</option>`;
    }
    let location_options = `<option value="">Choose a location</option>`;
    for (const l of options.locations) {
        location_options += `<option>${safe(l)}</option>`;
    }

    const lost_active = report_type === "LOST" ? "active" : "";
    const found_active = report_type === "FOUND" ? "active" : "";

    return page_head("Report an item", "The more detail in the description, the better the matching.")
        + `<form class="card" onsubmit="submit_report(event)" style="max-width:640px">
               <div class="type-switch">
                   <button type="button" class="type-option ${lost_active}" data-type="LOST" onclick="pick_type('LOST')">
                       <b>I lost something</b><span>You'll be notified when a match is found.</span>
                   </button>
                   <button type="button" class="type-option ${found_active}" data-type="FOUND" onclick="pick_type('FOUND')">
                       <b>I found something</b><span>Only likely owners will see it.</span>
                   </button>
               </div>
               <label>Item name <input name="name" maxlength="40" placeholder="Black leather wallet" required></label>
               <div class="grid cols-2">
                   <label>Category <select name="category" required>${category_options}</select></label>
                   <label id="where-label">${report_type === "LOST" ? "Where did you lose it?" : "Where did you find it?"}
                       <select name="location" required>${location_options}</select></label>
               </div>
               <label>Description <textarea name="description" maxlength="120"
                   placeholder="Colour, brand, stickers, what was inside..." required></textarea></label>
               <button class="btn primary" type="submit">Submit report</button>
           </form>`;
}

async function submit_report(event) {
    event.preventDefault();
    const form = new FormData(event.target);

    try {
        const result = await api("POST", "/api/items", {
            type: report_type,
            name: form.get("name"),
            category: form.get("category"),
            location: form.get("location"),
            description: form.get("description")
        });

        if (report_type === "FOUND") {
            toast(`Report #${result.id} saved. It's hidden from public view.`);
            go("my_items");
        } else if (result.matches > 0) {
            toast(`Report #${result.id} saved. ${result.matches} possible match(es) already!`);
            go("matches");
        } else {
            toast(`Report #${result.id} saved. We'll notify you when something similar is found.`);
            go("my_items");
        }
    } catch (error) {
        toast(error.message, true);
    }
}

async function render_my_items() {
    const items = await api("GET", "/api/my/items");
    return page_head("My reports", "Everything you've reported as lost or found.") + items_table(items, false);
}

async function render_matches() {
    const matches = await api("GET", "/api/my/matches");
    let html = page_head("Possible matches", "Found items that look like something you lost. Only you can see these.");

    if (matches.length === 0) {
        return html + empty_box("No matches yet. Check back later.");
    }

    for (const m of matches) {
        let action = `<button class="btn primary" onclick="claim(${m.lost.id}, ${m.found.id})">This is mine, claim it</button>`;
        if (m.claimed) {
            action = `<span class="pill PENDING">Claim submitted</span>`;
        }

        html += `<div class="card" style="margin-bottom:16px">
                    <div class="pair">
                        ${item_side(m.lost, "your report")}
                        <div class="arrow"><span class="score">${m.score}</span>match<br>strength</div>
                        ${item_side(m.found, "handed in")}
                    </div>
                    <div class="card-foot">
                        <span class="muted">Bring proof of ownership when you collect it.</span>
                        ${action}
                    </div>
                 </div>`;
    }
    return html;
}

async function claim(lost_id, found_id) {
    try {
        const result = await api("POST", "/api/claims", { lost_id: lost_id, found_id: found_id });
        toast(`Claim #${result.id} sent to the admin.`);
        go("my_claims");
    } catch (error) {
        toast(error.message, true);
    }
}

async function render_my_claims() {
    const claims = await api("GET", "/api/my/claims");
    let html = page_head("My claims", "PENDING = waiting for admin, ACCEPTED = collect your item, CLOSED = handed over.");

    if (claims.length === 0) {
        return html + empty_box("You haven't claimed anything yet.");
    }

    let rows = "";
    for (const c of claims) {
        rows += `<tr>
                    <td>#${c.id}</td>
                    <td><b>${safe(c.lost.name)}</b><div class="muted">your report #${c.lost.id}</div></td>
                    <td><b>${safe(c.found.name)}</b><div class="muted">found item #${c.found.id}</div></td>
                    <td class="nowrap">${safe(c.date)}</td>
                    <td>${pill(c.status)}</td>
                 </tr>`;
    }
    return html + `<div class="card table-wrap"><table>
                       <tr><th>Claim</th><th>Lost item</th><th>Found item</th><th>Date</th><th>Status</th></tr>
                       ${rows}
                   </table></div>`;
}

// ADMIN PAGES

async function render_overview() {
    const s = await api("GET", "/api/admin/stats");

    const card = (label, value) =>
        `<div class="card stat"><div class="label">${label}</div><div class="value">${value}</div></div>`;

    let notice = "";
    if (s.pending > 0) {
        notice = `<div class="notice info">${s.pending} claim(s) waiting for review.
                  <button class="btn small" onclick="go('pending')">Review now</button></div>`;
    }

    return page_head("Overview", "The whole system at a glance.")
        + notice
        + `<div class="grid cols-3">
               ${card("Registered students", s.students)}
               ${card("Lost reports", s.lost)}
               ${card("Found reports", s.found)}
               ${card("Pending claims", s.pending)}
               ${card("Accepted, to close", s.accepted)}
               ${card("Closed cases", s.closed)}
           </div>`;
}

function claim_card(c, buttons) {
    return `<div class="card" style="margin-bottom:16px">
                <div class="card-foot" style="margin:0 0 14px">
                    <div><b>Claim #${c.id}</b> by <b>${safe(c.student)}</b> <span class="muted">on ${safe(c.date)}</span></div>
                    ${pill(c.status)}
                </div>
                <div class="pair">
                    ${item_side(c.lost, "lost report")}
                    <div class="arrow"><span class="score">${c.score}</span>match<br>strength</div>
                    ${item_side(c.found, "found report")}
                </div>
                <div class="card-foot"><span></span><div class="actions">${buttons}</div></div>
            </div>`;
}

async function render_pending() {
    const claims = await api("GET", "/api/admin/claims?status=PENDING");
    let html = page_head("Pending claims", "Compare both reports and check the student's proof before deciding.");

    if (claims.length === 0) {
        return html + empty_box("No claims waiting. Nice.");
    }
    for (const c of claims) {
        html += claim_card(c,
            `<button class="btn danger" onclick="claim_action(${c.id}, 'reject')">Reject</button>
             <button class="btn success" onclick="claim_action(${c.id}, 'accept')">Accept</button>`);
    }
    return html;
}

async function render_to_close() {
    const claims = await api("GET", "/api/admin/claims?status=ACCEPTED");
    let html = page_head("Ready to close", "Close a case once the owner has collected the item.");

    if (claims.length === 0) {
        return html + empty_box("Nothing to close right now.");
    }
    for (const c of claims) {
        html += claim_card(c, `<button class="btn primary" onclick="claim_action(${c.id}, 'close')">Item handed over, close case</button>`);
    }
    return html;
}

async function claim_action(id, action) {
    const messages = {
        accept: "Claim accepted. Close the case after hand-over.",
        reject: "Claim rejected.",
        close: "Case closed."
    };

    try {
        await api("POST", "/api/admin/claims/action", { claim_id: id, action: action });
        toast(messages[action]);
        go(current_page);
    } catch (error) {
        toast(error.message, true);
    }
}

let admin_filter = "LOST";
let admin_search = "";

async function render_all_items() {
    const items = await api("GET", "/api/admin/items?type=" + admin_filter);
    const text = admin_search.toLowerCase();

    const shown = items.filter(i =>
        (i.name + " " + i.description + " " + i.category + " " + i.location + " " + i.reporter)
            .toLowerCase().includes(text));

    const toolbar = `<div class="toolbar">
                        <input placeholder="Search items" value="${safe(admin_search)}"
                               oninput="admin_search = this.value; redraw_items()">
                        <div class="tabs" style="margin:0">
                            <button class="tab ${admin_filter === "LOST" ? "active" : ""}" onclick="admin_filter='LOST'; go('all_items')">Lost</button>
                            <button class="tab ${admin_filter === "FOUND" ? "active" : ""}" onclick="admin_filter='FOUND'; go('all_items')">Found</button>
                        </div>
                     </div>`;

    return page_head("All items", "Admins can see every report, including hidden found items.", toolbar)
        + `<div id="items-area">${items_table(shown, true)}</div>`;
}

let search_timer = null;

function redraw_items() {
    clearTimeout(search_timer);
    search_timer = setTimeout(async () => {
        const html = await render_all_items();
        const temp = document.createElement("div");
        temp.innerHTML = html;
        document.getElementById("items-area").innerHTML = temp.querySelector("#items-area").innerHTML;
    }, 200);
}

// ---------------- start up ----------------

for (const tab of document.querySelectorAll("#login-tabs .tab")) {
    tab.addEventListener("click", () => set_login_mode(tab.dataset.mode));
}
document.getElementById("login-form").addEventListener("submit", submit_login);
document.getElementById("logout-button").addEventListener("click", logout);

if (token) {
    start_app().catch(() => logout_local());
}
