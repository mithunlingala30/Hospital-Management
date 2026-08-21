/* ============================================================
   PulseCare HPRS — Master Application Logic (app.js)
   ------------------------------------------------------------
   - Seamless routing for Landing Page, Login, Register, & Clinical Portal
   - File-handled user authentication with encrypted data store (data/users.dat)
   - Real-time patient management via C backend flat-file engine (data/patients.dat)
   ============================================================ */

// Relative API base so it works on port 8000, 8080, 5000, etc.
const API_BASE = "/api";

let patientsCache = [];
let currentUser = null;

/* ------------------------------------------------------------ */
/* SESSION & AUTH STATE */
/* ------------------------------------------------------------ */

function initAuth() {
  const saved = localStorage.getItem("hprs_user");
  if (saved) {
    try {
      currentUser = JSON.parse(saved);
    } catch (e) {
      currentUser = null;
    }
  }

  // If no user saved, set demo doctor as default session
  if (!currentUser) {
    currentUser = {
      username: "dr.sarah",
      fullName: "Dr. Sarah Jenkins, MD",
      role: "Doctor",
      department: "Cardiology & Critical Care",
      email: "sarah.jenkins@pulsecare.hospital"
    };
    localStorage.setItem("hprs_user", JSON.stringify(currentUser));
  }

  updateUserProfileUI();
}

function setCurrentUser(user) {
  currentUser = user;
  localStorage.setItem("hprs_user", JSON.stringify(user));
  updateUserProfileUI();
}

function logoutUser() {
  currentUser = null;
  localStorage.removeItem("hprs_user");
  showToast("Logged out successfully.");
  navigateTo("landing");
}

function updateUserProfileUI() {
  if (!currentUser) return;
  const nameEl = document.getElementById("userNameDisplay");
  const roleEl = document.getElementById("userRoleDisplay");
  const avatarEl = document.getElementById("userAvatar");

  if (nameEl) nameEl.textContent = currentUser.fullName || currentUser.username;
  if (roleEl) roleEl.textContent = `${currentUser.role || "Staff"} · ${currentUser.department || "General"}`;
  
  if (avatarEl) {
    const initials = (currentUser.fullName || currentUser.username || "DR")
      .split(" ")
      .map(n => n[0])
      .join("")
      .substring(0, 2)
      .toUpperCase();
    avatarEl.textContent = initials;
  }
}

/* ------------------------------------------------------------ */
/* PAGE VIEW ROUTING */
/* ------------------------------------------------------------ */

function navigateTo(page) {
  // Available pages: 'landing', 'login', 'register-staff', 'portal'
  const publicNav = document.getElementById("publicNav");
  const allViews = document.querySelectorAll(".page-view");

  allViews.forEach(v => v.classList.remove("active"));

  if (page === "portal") {
    const portalView = document.getElementById("view-portal");
    if (portalView) portalView.classList.add("active");
    if (publicNav) publicNav.style.display = "none";
    window.location.hash = "portal";
    refreshData();
  } else if (page === "login") {
    const loginView = document.getElementById("view-login");
    if (loginView) loginView.classList.add("active");
    if (publicNav) publicNav.style.display = "block";
    window.location.hash = "login";
    window.scrollTo({ top: 0, behavior: "smooth" });
  } else if (page === "register-staff") {
    const regView = document.getElementById("view-register-staff");
    if (regView) regView.classList.add("active");
    if (publicNav) publicNav.style.display = "block";
    window.location.hash = "register";
    window.scrollTo({ top: 0, behavior: "smooth" });
  } else {
    // Default: Landing page
    const landingView = document.getElementById("view-landing");
    if (landingView) landingView.classList.add("active");
    if (publicNav) publicNav.style.display = "block";
    window.location.hash = "home";
    window.scrollTo({ top: 0, behavior: "smooth" });
    refreshData();
  }
}

function scrollToSection(id) {
  const el = document.getElementById(id);
  if (el) {
    el.scrollIntoView({ behavior: "smooth" });
  }
}

function handleHashChange() {
  const hash = window.location.hash.replace("#", "");
  if (hash === "portal") {
    navigateTo("portal");
  } else if (hash === "login") {
    navigateTo("login");
  } else if (hash === "register") {
    navigateTo("register-staff");
  } else {
    navigateTo("landing");
  }
}

/* ------------------------------------------------------------ */
/* PORTAL INTERNAL TAB SWITCHING */
/* ------------------------------------------------------------ */

document.getElementById("mainNav")?.addEventListener("click", (e) => {
  const btn = e.target.closest(".nav-item");
  if (!btn) return;
  document.querySelectorAll(".nav-item").forEach((b) => b.classList.remove("active"));
  document.querySelectorAll(".view").forEach((v) => v.classList.remove("active"));
  btn.classList.add("active");
  const targetView = document.getElementById(`view-${btn.dataset.view}`);
  if (targetView) targetView.classList.add("active");
});

/* ------------------------------------------------------------ */
/* TOAST NOTIFICATIONS */
/* ------------------------------------------------------------ */

let toastTimer = null;
function showToast(message, isError = false) {
  const toast = document.getElementById("toast");
  if (!toast) return;
  toast.textContent = message;
  toast.classList.toggle("error", isError);
  toast.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove("show"), 3500);
}

/* ------------------------------------------------------------ */
/* API FETCH HELPERS */
/* ------------------------------------------------------------ */

async function apiGet(path) {
  const res = await fetch(`${API_BASE}${path}`);
  const data = await res.json();
  if (!res.ok || data.success === false) {
    throw new Error(data.message || `Request failed (${res.status})`);
  }
  return data;
}

async function apiPost(path, body, method = "POST") {
  const res = await fetch(`${API_BASE}${path}`, {
    method,
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(body),
  });
  const data = await res.json();
  if (!res.ok || data.success === false) {
    throw new Error(data.message || `Request failed (${res.status})`);
  }
  return data;
}

/* ------------------------------------------------------------ */
/* AUTHENTICATION FORM HANDLERS */
/* ------------------------------------------------------------ */

// Login Form Submit
document.getElementById("loginForm")?.addEventListener("submit", async (e) => {
  e.preventDefault();
  const form = e.target;
  const username = form.username.value.trim();
  const password = form.password.value;
  const role = form.role.value;
  const submitBtn = document.getElementById("loginSubmitBtn");

  submitBtn.disabled = true;
  submitBtn.textContent = "Verifying credentials…";

  try {
    const res = await apiPost("/auth/login", { username, password, role });
    setCurrentUser(res.user);
    showToast(res.message || `Welcome, ${res.user.fullName}!`);
    navigateTo("portal");
    form.reset();
  } catch (err) {
    showToast(err.message, true);
  } finally {
    submitBtn.disabled = false;
    submitBtn.textContent = "Sign In to Portal ➔";
  }
});

// Register Staff Form Submit
document.getElementById("registerStaffForm")?.addEventListener("submit", async (e) => {
  e.preventDefault();
  const form = e.target;
  const fullName = form.fullName.value.trim();
  const username = form.username.value.trim();
  const email = form.email.value.trim();
  const role = form.role.value;
  const department = form.department.value;
  const password = form.password.value;
  const confirmPassword = form.confirmPassword.value;
  const submitBtn = document.getElementById("regSubmitBtn");

  if (password !== confirmPassword) {
    showToast("Passwords do not match. Please verify.", true);
    return;
  }

  submitBtn.disabled = true;
  submitBtn.textContent = "Saving to data/users.dat…";

  try {
    const res = await apiPost("/auth/register", {
      fullName,
      username,
      email,
      role,
      department,
      password,
    });

    setCurrentUser(res.user);
    showToast(res.message || "Account registered successfully!");
    navigateTo("portal");
    form.reset();
  } catch (err) {
    showToast(err.message, true);
  } finally {
    submitBtn.disabled = false;
    submitBtn.textContent = "Create Account & Save to Data Folder";
  }
});

// Quick 1-Click Demo Fill & Login
function fillAndLogin(username, password) {
  const uInput = document.getElementById("loginUsername");
  const pInput = document.getElementById("loginPassword");
  if (uInput && pInput) {
    uInput.value = username;
    pInput.value = password;
    document.getElementById("loginForm")?.dispatchEvent(new Event("submit"));
  }
}

// 1-Click Doctor Login from Landing Hero
function quickDemoDoctorLogin() {
  fillAndLogin("dr.sarah", "doctor123");
}

function togglePasswordVisibility(fieldId) {
  const field = document.getElementById(fieldId);
  if (field) {
    field.type = field.type === "password" ? "text" : "password";
  }
}

/* ------------------------------------------------------------ */
/* PATIENT DATA RENDERING */
/* ------------------------------------------------------------ */

function statusClass(status) {
  if (status === "Critical") return "status-critical";
  if (status === "Discharged") return "status-discharged";
  return "status-active";
}

function renderAll() {
  renderStats();
  renderDashboardTable();
  renderRecordsTable();
}

function renderStats() {
  const total = patientsCache.length;
  const critical = patientsCache.filter((p) => p.status === "Critical").length;
  const active = patientsCache.filter((p) => p.status === "Active" || !p.status).length;
  const discharged = patientsCache.filter((p) => p.status === "Discharged").length;

  // Portal Vitals stats
  const statTotal = document.getElementById("statTotal");
  const statCrit = document.getElementById("statCritical");
  const statAct = document.getElementById("statActive");
  const statDisch = document.getElementById("statDischarged");

  if (statTotal) statTotal.textContent = total;
  if (statCrit) statCrit.textContent = critical;
  if (statAct) statAct.textContent = active;
  if (statDisch) statDisch.textContent = discharged;

  // Hero Preview stats on landing page
  const hTotal = document.getElementById("heroStatTotal");
  const hCrit = document.getElementById("heroStatCritical");
  const hAct = document.getElementById("heroStatActive");
  const hDisch = document.getElementById("heroStatDischarged");

  if (hTotal) hTotal.textContent = total;
  if (hCrit) hCrit.textContent = critical;
  if (hAct) hAct.textContent = active;
  if (hDisch) hDisch.textContent = discharged;
}

function renderDashboardTable() {
  const tbody = document.getElementById("dashboardTableBody");
  if (!tbody) return;

  if (patientsCache.length === 0) {
    tbody.innerHTML = `<tr class="empty-row"><td colspan="6">No patient records in data/patients.dat yet. Register one to get started.</td></tr>`;
    return;
  }

  tbody.innerHTML = patientsCache
    .map(
      (p) => `
    <tr>
      <td><span class="mono">#${p.patientID}</span></td>
      <td><strong>${escapeHtml(p.name)}</strong></td>
      <td>${p.age}</td>
      <td>${escapeHtml(p.gender)}</td>
      <td><span class="status-badge ${statusClass(p.status)}">${p.status || "Active"}</span></td>
      <td>
        <button class="btn btn-ghost btn-sm" onclick="openEditModal(${p.patientID})">Update Chart</button>
      </td>
    </tr>
  `
    )
    .join("");
}

function renderRecordsTable() {
  const tbody = document.getElementById("recordsTableBody");
  if (!tbody) return;

  if (patientsCache.length === 0) {
    tbody.innerHTML = `<tr class="empty-row"><td colspan="6">No patient records yet.</td></tr>`;
    return;
  }

  tbody.innerHTML = patientsCache
    .map(
      (p) => `
    <tr>
      <td><span class="mono">#${p.patientID}</span></td>
      <td><strong>${escapeHtml(p.name)}</strong></td>
      <td>${p.age}</td>
      <td>${escapeHtml(p.gender)}</td>
      <td><span class="status-badge ${statusClass(p.status)}">${p.status || "Active"}</span></td>
      <td>
        <button class="btn btn-ghost btn-sm" onclick="openEditModal(${p.patientID})">Edit Diagnosis</button>
        <button class="btn btn-sm btn-critical" onclick="deletePatient(${p.patientID})" style="margin-left: 6px;">Delete</button>
      </td>
    </tr>
  `
    )
    .join("");
}

function escapeHtml(str) {
  if (!str) return "";
  return String(str)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#039;");
}

/* ------------------------------------------------------------ */
/* PATIENT CLINICAL WORKFLOW ACTIONS */
/* ------------------------------------------------------------ */

// Patient Registration
document.getElementById("registerForm")?.addEventListener("submit", async (e) => {
  e.preventDefault();
  const form = e.target;
  const hint = document.getElementById("registerHint");

  const body = {
    name: form.name.value.trim(),
    age: parseInt(form.age.value, 10),
    gender: form.gender.value,
    contact: form.contact.value.trim(),
    address: form.address.value.trim(),
    medicalHistory: form.medicalHistory.value.trim(),
  };

  try {
    if (hint) hint.textContent = "Writing encrypted record to data/patients.dat…";
    const res = await apiPost("/patients", body);
    showToast(`Patient #${res.patientID} registered & saved to data folder.`);
    form.reset();
    if (hint) hint.textContent = "";
    await refreshData();
    // Switch to Overview
    document.querySelector('[data-view="dashboard"]')?.click();
  } catch (err) {
    showToast(err.message, true);
    if (hint) hint.textContent = err.message;
  }
});

// Search Patient
document.getElementById("searchBtn")?.addEventListener("click", doSearch);
document.getElementById("searchInput")?.addEventListener("keydown", (e) => {
  if (e.key === "Enter") doSearch();
});

async function doSearch() {
  const query = document.getElementById("searchInput").value.trim();
  const out = document.getElementById("searchResult");
  if (!query) {
    out.innerHTML = "";
    return;
  }

  const isNumeric = /^\d+$/.test(query);
  const param = isNumeric ? `id=${query}` : `name=${encodeURIComponent(query)}`;

  try {
    out.innerHTML = `<div class="card" style="margin-bottom: 20px;"><small>Searching flat-file store…</small></div>`;
    const res = await apiGet(`/patients/search?${param}`);
    const p = res.patient;

    out.innerHTML = `
      <div class="card" style="margin-bottom: 24px; border-left: 4px solid var(--teal);">
        <div style="display: flex; justify-content: space-between; align-items: start; margin-bottom: 14px;">
          <div>
            <h3 style="margin: 0 0 4px; font-family: var(--font-display); font-size: 20px;">
              ${escapeHtml(p.name)} <span class="mono" style="font-size: 14px; color: var(--teal-dark);">#${p.patientID}</span>
            </h3>
            <small style="color: var(--text-soft); font-size: 13px;">${p.age} yrs &middot; ${escapeHtml(p.gender)}</small>
          </div>
          <span class="status-badge ${statusClass(p.status)}">${p.status || "Active"}</span>
        </div>

        <div style="display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 12px; font-size: 13.5px; margin-bottom: 16px;">
          <div><strong>Contact:</strong> ${escapeHtml(p.contact || "—")}</div>
          <div><strong>Address:</strong> ${escapeHtml(p.address || "—")}</div>
          <div><strong>Diagnosis:</strong> ${escapeHtml(p.currentDiagnosis || "Pending")}</div>
          <div><strong>Prescription:</strong> ${escapeHtml(p.prescription || "None recorded")}</div>
        </div>

        <div style="font-size: 13px; color: var(--text-soft); background: var(--paper); padding: 10px 14px; border-radius: var(--radius); margin-bottom: 14px;">
          <strong>Medical History:</strong> ${escapeHtml(p.medicalHistory || "None recorded.")}
        </div>

        <div style="display: flex; gap: 8px;">
          <button class="btn btn-primary btn-sm" onclick="openEditModal(${p.patientID})">Update Diagnosis / Rx</button>
          <button class="btn btn-critical btn-sm" onclick="flagCriticalDirect(${p.patientID})">Flag Critical</button>
        </div>
      </div>
    `;
  } catch (err) {
    out.innerHTML = `<div class="card" style="margin-bottom: 24px; color: var(--alert);"><p style="margin: 0;">${escapeHtml(err.message)}</p></div>`;
  }
}

// Emergency & Discharge Forms
document.getElementById("criticalForm")?.addEventListener("submit", async (e) => {
  e.preventDefault();
  const id = parseInt(e.target.patientId.value, 10);
  await flagCriticalDirect(id);
  e.target.reset();
});

async function flagCriticalDirect(id) {
  try {
    const res = await apiPost(`/patients/${id}/critical`, {});
    showToast(res.message || `Patient #${id} flagged as CRITICAL.`);
    await refreshData();
  } catch (err) {
    showToast(err.message, true);
  }
}

document.getElementById("dischargeForm")?.addEventListener("submit", async (e) => {
  e.preventDefault();
  const id = parseInt(e.target.patientId.value, 10);
  const out = document.getElementById("dischargeSummary");

  try {
    const res = await apiPost(`/patients/${id}/discharge`, {});
    showToast(res.message || `Patient #${id} discharged.`);
    e.target.reset();
    await refreshData();

    if (res.summary) {
      out.innerHTML = `
        <div class="discharge-report">
          <h4>Clinical Discharge Summary &middot; Patient #${id}</h4>
          <p><strong>Patient Name:</strong> ${escapeHtml(res.summary.name)}</p>
          <p><strong>Final Diagnosis:</strong> ${escapeHtml(res.summary.currentDiagnosis || "Resolved / Stable")}</p>
          <p><strong>Prescription &amp; Follow-up:</strong> ${escapeHtml(res.summary.prescription || "Follow standard protocol")}</p>
          <p><strong>Discharge Status:</strong> <span class="status-badge status-discharged">Discharged</span></p>
          <small style="color: var(--text-faint);">Generated on ${new Date().toLocaleString()}</small>
        </div>
      `;
    }
  } catch (err) {
    showToast(err.message, true);
  }
});

// Delete Patient
async function deletePatient(id) {
  if (!confirm(`Are you sure you want to delete Patient #${id}? This action cannot be undone.`)) {
    return;
  }
  try {
    const res = await fetch(`${API_BASE}/patients/${id}`, { method: "DELETE" });
    const data = await res.json();
    if (!res.ok || data.success === false) {
      throw new Error(data.message || "Failed to delete patient.");
    }
    showToast(`Patient #${id} deleted from data/patients.dat.`);
    await refreshData();
  } catch (err) {
    showToast(err.message, true);
  }
}

// Edit Modal
let editingPatientId = null;

function openEditModal(id) {
  const patient = patientsCache.find((p) => p.patientID === id);
  editingPatientId = id;
  const modal = document.getElementById("editModalBackdrop");
  const modalId = document.getElementById("editModalId");
  const form = document.getElementById("editForm");

  if (modalId) modalId.textContent = `#${id}`;
  if (form) {
    form.currentDiagnosis.value = patient ? patient.currentDiagnosis || "" : "";
    form.prescription.value = patient ? patient.prescription || "" : "";
  }
  if (modal) modal.classList.add("show");
}

document.getElementById("editModalCancel")?.addEventListener("click", () => {
  document.getElementById("editModalBackdrop")?.classList.remove("show");
  editingPatientId = null;
});

document.getElementById("editForm")?.addEventListener("submit", async (e) => {
  e.preventDefault();
  if (!editingPatientId) return;

  const form = e.target;
  const body = {
    currentDiagnosis: form.currentDiagnosis.value.trim(),
    prescription: form.prescription.value.trim(),
  };

  try {
    await apiPost(`/patients/${editingPatientId}`, body, "PUT");
    showToast(`Patient #${editingPatientId} updated successfully.`);
    document.getElementById("editModalBackdrop")?.classList.remove("show");
    editingPatientId = null;
    await refreshData();
  } catch (err) {
    showToast(err.message, true);
  }
});

/* ------------------------------------------------------------ */
/* DATA SYNC & INIT */
/* ------------------------------------------------------------ */

async function refreshData() {
  const syncLabel = document.getElementById("syncLabel");
  const syncDot = document.getElementById("syncDot");

  try {
    const res = await apiGet("/patients");
    patientsCache = res.patients || [];
    renderAll();

    if (syncLabel) syncLabel.textContent = `Connected (${patientsCache.length} records)`;
    if (syncDot) syncDot.style.background = "#10B981";
  } catch (err) {
    console.warn("Backend poll error:", err.message);
    if (syncLabel) syncLabel.textContent = "Backend offline";
    if (syncDot) syncDot.style.background = "#E0284F";
  }
}

// Window Event Listeners
window.addEventListener("hashchange", handleHashChange);

window.addEventListener("DOMContentLoaded", () => {
  initAuth();
  handleHashChange();
  refreshData();
  // Poll backend every 10 seconds for real-time live sync
  setInterval(refreshData, 10000);
});
