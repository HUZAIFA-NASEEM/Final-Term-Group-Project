document.addEventListener("DOMContentLoaded", () => {
    const navLinks = [...document.querySelectorAll(".nav-link")];
    const dashboardPage = document.getElementById("dashboard-page");
    const otherPage = document.getElementById("other-page");
    const pageTitle = document.getElementById("page-title");
    const breadcrumb = document.getElementById("breadcrumb");
    const pageNames = {
        dashboard: "Dashboard", donations: "Manage Donations", "add-donation": "Add Donation",
        requests: "Food Requests", allocation: "Allocation Management", priority: "Expiry Priority",
        organizations: "Organizations", reports: "Reports & Analytics", history: "Transaction History"
    };

    const esc = value => String(value ?? "").replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
    const fmt = value => Number(value || 0).toLocaleString(undefined, {maximumFractionDigits: 2});
    const today = new Date().toISOString().slice(0, 10);

    async function api(url, options = {}) {
        const response = await fetch(url, options);
        let data;
        try { data = await response.json(); } catch { throw new Error("The server returned an invalid response."); }
        if (!response.ok || data.success === false) throw new Error(data.message || `Request failed (${response.status})`);
        return data;
    }

    function panel(content) { otherPage.innerHTML = `<div class="panel">${content}</div>`; }
    function table(headers, rows, emptyText = "No records found.") {
        return rows.length ? `<div class="table-wrapper"><table><thead><tr>${headers.map(h => `<th>${h}</th>`).join("")}</tr></thead><tbody>${rows.join("")}</tbody></table></div>` : `<p class="empty-state">${emptyText}</p>`;
    }
    function bindGo() {
        otherPage.querySelectorAll("[data-go]").forEach(el => el.addEventListener("click", () => navigate(el.dataset.go)));
    }
    function setMessage(id, message, error = false) {
        const el = document.getElementById(id);
        if (el) { el.textContent = message; el.style.color = error ? "#b91c1c" : "#15803d"; }
    }

    async function loadDashboard() {
        dashboardPage.innerHTML = `<div class="welcome-banner"><div><span class="welcome-tag">FOOD RESCUE MANAGEMENT</span><h2>Welcome to FoodRescue</h2><p>Live overview of donations, requests and food allocation.</p></div><div class="welcome-icon">🌱</div></div><div class="panel">Loading live dashboard data...</div>`;
        try {
            const [stats, donationData, priorityData] = await Promise.all([
                api("/api/dashboard"), api("/api/donations?sort=expiry"), api("/api/priority")
            ]);
            const recent = [...donationData.donations].reverse().slice(0, 5);
            const urgent = priorityData.priority.slice(0, 5);
            dashboardPage.innerHTML = `
                <div class="welcome-banner"><div><span class="welcome-tag">FOOD RESCUE MANAGEMENT</span><h2>Welcome back, Administrator!</h2><p>Monitor real donations and connect surplus food with organizations that need it.</p></div><div class="welcome-icon">🌱</div></div>
                <div class="section-heading"><div><h2>Live Dashboard Statistics</h2><p>Values loaded from the C++ backend and CSV records</p></div><span class="demo-label">LIVE DATA</span></div>
                <div class="stats-grid">
                    ${statCard("Total Donations", fmt(stats.totalDonations), "Registered food records", "green", "♧")}
                    ${statCard("Food Available", `${fmt(stats.availableFood)} kg`, "Remaining quantity", "blue", "▣")}
                    ${statCard("Food Rescued", `${fmt(stats.rescuedFood)} kg`, "Successfully allocated", "orange", "♻")}
                    ${statCard("Pending Requests", fmt(stats.pendingRequests), "Waiting in FIFO queue", "purple", "◷")}
                </div>
                <div class="content-grid">
                    <div class="panel"><div class="panel-header"><div><h3>Recent Donations</h3><p>Latest registered food donations</p></div><button class="text-button" data-go="donations">View All →</button></div>
                    ${table(["ID","Food","Remaining","Expiry","Status"], recent.map(d => `<tr><td>#${d.id}</td><td><strong>${esc(d.foodName)}</strong></td><td>${fmt(d.remainingQuantity)} kg</td><td>${esc(d.expiryDate)}</td><td>${esc(d.status)}</td></tr>`), "No donations registered yet.")}</div>
                    <div class="panel"><div class="panel-header"><div><h3>Expiry Priority</h3><p>Min-Heap order</p></div><span class="alert-icon">!</span></div>
                    ${urgent.map((d,i) => `<div class="priority-item"><div class="food-icon">${i+1}</div><div class="priority-details"><strong>${esc(d.foodName)}</strong><span>${fmt(d.remainingQuantity)} kg · ${esc(d.expiryDate)}</span></div><span class="time ${i===0?'urgent':'normal'}">${i===0?'Highest':''}</span></div>`).join("") || `<p>No available food in priority queue.</p>`}
                    <button class="full-button" data-go="priority">View Priority Queue</button></div>
                </div>
                <div class="panel bottom-panel"><div><h3>Transaction Summary</h3><p>${stats.totalTransactions} completed allocation transaction(s) are stored in permanent history.</p></div><button class="primary-button" data-go="add-donation">＋ Register Donation</button></div>`;
            bindGoDashboard();
        } catch (error) {
            dashboardPage.innerHTML = `<div class="panel"><h2>Dashboard unavailable</h2><p>${esc(error.message)}</p><button class="btn btn-primary" id="retry-dashboard">Retry</button></div>`;
            document.getElementById("retry-dashboard")?.addEventListener("click", loadDashboard);
        }
    }
    function statCard(label, value, description, color, icon) {
        return `<div class="stat-card"><div class="stat-top"><span>${label}</span><div class="stat-icon ${color}">${icon}</div></div><h2>${value}</h2><p class="stat-description">${description}</p><div class="stat-footer">Updated from backend</div></div>`;
    }
    function bindGoDashboard() {
        dashboardPage.querySelectorAll("[data-go]").forEach(el => el.addEventListener("click", () => navigate(el.dataset.go)));
    }

    async function loadDonations(search = "", sort = "") {
        panel(`<h2>Manage Donations</h2><p>Search and sort real donation records.</p><form id="donation-filter" class="toolbar"><input name="search" placeholder="Search food, provider or ID" value="${esc(search)}"><select name="sort"><option value="">Default order</option><option value="expiry" ${sort==="expiry"?"selected":""}>Earliest expiry</option><option value="quantity" ${sort==="quantity"?"selected":""}>Highest remaining quantity</option><option value="name" ${sort==="name"?"selected":""}>Food name A–Z</option></select><button class="btn btn-primary">Apply</button><button type="button" class="btn" id="clear-filter">Clear</button></form><div id="donation-results">Loading donations...</div><button class="primary-button" data-go="add-donation">＋ Register Donation</button>`);
        try {
            const data = await api(`/api/donations?search=${encodeURIComponent(search)}&sort=${encodeURIComponent(sort)}`);
            document.getElementById("donation-results").innerHTML = table(["ID","Food","Category","Quantity","Remaining","Expiry","Provider","Location","Status"], data.donations.map(d => `<tr><td>#${d.id}</td><td><strong>${esc(d.foodName)}</strong></td><td>${esc(d.category)}</td><td>${fmt(d.quantity)} kg</td><td>${fmt(d.remainingQuantity)} kg</td><td>${esc(d.expiryDate)}</td><td>${esc(d.provider)}</td><td>${esc(d.location)}</td><td>${esc(d.status)}</td></tr>`), "No matching donations.");
        } catch (error) { document.getElementById("donation-results").textContent = error.message; }
        document.getElementById("donation-filter")?.addEventListener("submit", e => { e.preventDefault(); const f = new FormData(e.currentTarget); loadDonations(f.get("search").trim(), f.get("sort")); });
        document.getElementById("clear-filter")?.addEventListener("click", () => loadDonations());
        bindGo();
    }

    function showDonationForm() {
        panel(`<h2>Register Food Donation</h2><p>Register surplus food available for rescue.</p><form id="donation-form" class="data-form"><div class="form-grid">
            <label>Food name<input name="foodName" required placeholder="e.g. Rice"></label>
            <label>Category<select name="category" required><option value="">Select category</option><option>Grains</option><option>Fruits</option><option>Vegetables</option><option>Dairy</option><option>Bakery</option><option>Prepared Meals</option><option>Other</option></select></label>
            <label>Quantity (kg)<input name="quantity" type="number" min="0.01" step="0.01" required></label>
            <label>Expiry date<input name="expiryDate" type="date" min="${today}" required></label>
            <label>Provider name<input name="provider" required placeholder="Restaurant or organization"></label>
            <label>Pickup location<input name="location" required placeholder="e.g. F-10 Islamabad"></label>
        </div><div class="form-actions"><button class="btn btn-primary">Save Donation</button><button type="button" class="btn" id="cancel-donation">Cancel</button></div><p id="donation-message" role="status"></p></form>`);
        document.getElementById("donation-form").addEventListener("submit", async e => {
            e.preventDefault(); const form = e.currentTarget; const f = new FormData(form);
            const payload = Object.fromEntries(f.entries()); payload.quantity = Number(payload.quantity);
            try { const result = await api("/api/donations", {method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(payload)}); setMessage("donation-message", `Donation saved successfully. ID: ${result.donationId}`); form.reset(); }
            catch (error) { setMessage("donation-message", error.message, true); }
        });
        document.getElementById("cancel-donation").addEventListener("click", () => navigate("donations"));
    }

    async function loadRequests() {
        panel(`<h2>Food Request Management</h2><p>Requests are processed in First-In, First-Out order and saved to CSV.</p><div id="request-content">Loading requests...</div>`);
        try {
            const [rd, dd] = await Promise.all([api("/api/requests"), api("/api/donations")]);
            const available = dd.donations.filter(d => Number(d.remainingQuantity)>0 && d.status!=="Expired" && d.status!=="Fully Allocated");
            document.getElementById("request-content").innerHTML = `
                <div class="stats-grid compact-stats"><div class="stat-card"><span>Pending Requests</span><h2>${rd.total}</h2></div><div class="stat-card"><span>Available Donations</span><h2>${available.length}</h2></div></div>
                <h3>Submit a Food Request</h3><form id="request-form" class="data-form"><div class="form-grid">
                <label>Donation<select name="donationId" required><option value="">Choose food</option>${available.map(d=>`<option value="${d.id}">${esc(d.foodName)} (#${d.id}) — ${fmt(d.remainingQuantity)} kg</option>`).join("")}</select></label>
                <label>Organization<input name="organization" required placeholder="e.g. Edhi Foundation"></label>
                <label>Requested quantity (kg)<input name="requestedQuantity" type="number" min="0.01" step="0.01" required></label></div><div class="form-actions"><button class="btn btn-primary">Add to FIFO Queue</button></div><p id="request-message" role="status"></p></form>
                <div class="panel-subheading"><h3>Pending FIFO Queue</h3><button class="btn" id="refresh-requests">Refresh</button></div>
                ${table(["Position","Request ID","Donation ID","Organization","Quantity","Status"], rd.requests.map((r,i)=>`<tr><td>${i===0?"FRONT (1)":i+1}</td><td>#${r.requestId}</td><td>#${r.donationId}</td><td>${esc(r.organization)}</td><td>${fmt(r.requestedQuantity)} kg</td><td>${esc(r.status)}</td></tr>`), "No pending requests.")}
                <div class="form-actions"><button class="btn btn-primary" id="process-request" ${rd.requests.length?"":"disabled"}>Process Oldest Request</button></div><p id="process-message" role="status"></p>`;
            document.getElementById("request-form").addEventListener("submit", async e => {
                e.preventDefault(); const f = new FormData(e.currentTarget);
                try { const result = await api("/api/requests", {method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({donationId:Number(f.get("donationId")),organization:f.get("organization").trim(),requestedQuantity:Number(f.get("requestedQuantity"))})}); setMessage("request-message", `Request #${result.requestId} saved in the queue.`); await loadRequests(); }
                catch(error) { setMessage("request-message", error.message, true); }
            });
            document.getElementById("refresh-requests").addEventListener("click", loadRequests);
            document.getElementById("process-request").addEventListener("click", async e => {
                e.currentTarget.disabled = true;
                try { const result = await api("/api/requests/process", {method:"POST"}); setMessage("process-message", `Allocated ${fmt(result.allocatedQuantity)} kg to ${result.organization}. Transaction #${result.transactionId}.`); await loadRequests(); }
                catch(error) { setMessage("process-message", error.message, true); await loadRequests(); }
            });
        } catch (error) { document.getElementById("request-content").textContent = error.message; }
    }

    async function loadPriority() {
        panel(`<h2>Expiry Priority Management</h2><p>Donations are ordered using the custom C++ Min-Heap. Earliest expiry appears first.</p><div id="priority-content">Loading heap...</div>`);
        try { const data = await api("/api/priority"); document.getElementById("priority-content").innerHTML = table(["Priority","Donation ID","Food","Expiry Date","Remaining Quantity"], data.priority.map((d,i)=>`<tr><td><strong>${i+1}</strong></td><td>#${d.donationId}</td><td>${esc(d.foodName)}</td><td>${esc(d.expiryDate)}</td><td>${fmt(d.remainingQuantity)} kg</td></tr>`), "No available donations in the expiry heap."); }
        catch(error) { document.getElementById("priority-content").textContent = error.message; }
    }

    async function loadOrganizations() {
        panel(`<h2>Organizations</h2><p>Providers and recipient organizations appearing in donation and transaction records.</p><div id="organizations-content">Loading organizations...</div>`);
        try { const data = await api("/api/organizations"); document.getElementById("organizations-content").innerHTML = data.organizations.length ? `<div class="organization-grid">${data.organizations.map((name,i)=>`<div class="organization-card"><div class="organization-avatar">${esc(name.slice(0,1).toUpperCase())}</div><div><strong>${esc(name)}</strong><p>Recorded organization / provider</p></div></div>`).join("")}</div>` : `<p>No organizations found yet. Add a donation or process a request to populate this section.</p>`; }
        catch(error) { document.getElementById("organizations-content").textContent = error.message; }
    }

    async function loadHistory() {
        panel(`<h2>Transaction History</h2><p>Completed allocations recovered from permanent transaction CSV storage.</p><div id="history-content">Loading transactions...</div>`);
        try { const data=await api("/api/transactions"); document.getElementById("history-content").innerHTML=table(["Transaction ID","Request ID","Donation ID","Organization","Food","Allocated","Date"], data.transactions.map(t=>`<tr><td>#${t.transactionId}</td><td>#${t.requestId}</td><td>#${t.donationId}</td><td>${esc(t.organization)}</td><td>${esc(t.foodName)}</td><td>${fmt(t.allocatedQuantity)} kg</td><td>${esc(t.transactionDate)}</td></tr>`), "No completed transactions yet."); }
        catch(error) { document.getElementById("history-content").textContent=error.message; }
    }

    async function loadReports() {
        panel(`<h2>Reports & Analytics</h2><p>Summary calculated from actual system records.</p><div id="reports-content">Loading report data...</div>`);
        try { const s=await api("/api/dashboard"); const total=Number(s.rescuedFood)+Number(s.availableFood); const rate=total>0?(Number(s.rescuedFood)/total*100):0; document.getElementById("reports-content").innerHTML=`<div class="stats-grid"><div class="stat-card"><span>Total Donations</span><h2>${fmt(s.totalDonations)}</h2></div><div class="stat-card"><span>Available Food</span><h2>${fmt(s.availableFood)} kg</h2></div><div class="stat-card"><span>Rescued Food</span><h2>${fmt(s.rescuedFood)} kg</h2></div><div class="stat-card"><span>Allocation Rate</span><h2>${rate.toFixed(1)}%</h2></div></div><div class="panel"><h3>System totals</h3><p>Pending requests: <strong>${s.pendingRequests}</strong></p><p>Completed transactions: <strong>${s.totalTransactions}</strong></p><p>Rescued food is calculated as original donation quantity minus remaining quantity.</p></div>`; }
        catch(error) { document.getElementById("reports-content").textContent=error.message; }
    }

    async function navigate(page) {
        if (!pageNames[page]) return;
        navLinks.forEach(link=>link.classList.toggle("active",link.dataset.page===page));
        pageTitle.textContent=page==="dashboard"?"Dashboard Overview":pageNames[page]; breadcrumb.textContent=pageNames[page];
        if(page==="dashboard"){dashboardPage.classList.remove("hidden");otherPage.classList.add("hidden");loadDashboard();return;}
        dashboardPage.classList.add("hidden");otherPage.classList.remove("hidden");
        if(page==="donations") await loadDonations();
        else if(page==="add-donation") showDonationForm();
        else if(page==="requests"||page==="allocation") await loadRequests();
        else if(page==="priority") await loadPriority();
        else if(page==="organizations") await loadOrganizations();
        else if(page==="reports") await loadReports();
        else if(page==="history") await loadHistory();
    }

    navLinks.forEach(link=>link.addEventListener("click",e=>{e.preventDefault();navigate(link.dataset.page);}));
    document.querySelectorAll("[data-go]").forEach(el=>el.addEventListener("click",()=>navigate(el.dataset.go)));
    document.getElementById("current-date").textContent=new Date().toLocaleDateString(undefined,{weekday:"short",year:"numeric",month:"short",day:"numeric"});

    async function checkServer() {
        const status=document.getElementById("server-status"), dot=document.getElementById("status-dot");
        try { await api("/api/status"); status.textContent="Backend Connected";dot.classList.add("online");dot.classList.remove("offline"); }
        catch { status.textContent="Backend Offline";dot.classList.add("offline");dot.classList.remove("online"); }
    }
    checkServer(); loadDashboard();
});
