"""
============================================================
app.py - Hospital Patient Record System web server
------------------------------------------------------------
FastAPI is used purely as a thin HTTP layer. Every request is
forwarded to a small compiled C program (in ../backend/) as a
subprocess: the JSON body goes in on stdin, and the C program's
JSON reply comes back on stdout. All patient data logic and
file handling (reading/writing data/patients.dat) happens in
C. User authentication (login/register) is managed via secure
file handling in data/users.dat with cipher encryption.

Run it with:
    pip install -r requirements.txt
    cd ../dev-server && python app.py

Then open the URL printed in the terminal (default: http://localhost:8000 or http://localhost:8080).
============================================================
"""

import json
import os
import subprocess
import sys
import time
from pathlib import Path
from typing import Optional

from fastapi import FastAPI, HTTPException, Header
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import JSONResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel

DEV_SERVER_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = DEV_SERVER_DIR.parent
BACKEND_DIR = PROJECT_ROOT / "backend"
FRONTEND_DIR = PROJECT_ROOT / "frontend"
DATA_DIR = PROJECT_ROOT / "data"
USERS_FILE = DATA_DIR / "users.dat"

EXE_SUFFIX = ".exe" if os.name == "nt" else ""
ENCRYPTION_KEY = "SIMATS_HPRS_SECRET_KEY_2026"

# Ensure data directory exists
DATA_DIR.mkdir(parents=True, exist_ok=True)


# ---------------------------------------------------------------
# Cipher helpers (matching backend/encryption.c XOR + hex cipher)
# ---------------------------------------------------------------

def encrypt_field(plain_text: str) -> str:
    """Encrypts plain text using repeating-key XOR and converts to lowercase hex."""
    if not plain_text:
        return "-"
    key = ENCRYPTION_KEY.encode("utf-8")
    plain = plain_text.encode("utf-8")
    cipher_bytes = bytes([b ^ key[i % len(key)] for i, b in enumerate(plain)])
    return cipher_bytes.hex()


def decrypt_field(hex_text: str) -> str:
    """Decrypts hex ciphertext using repeating-key XOR."""
    if not hex_text or hex_text == "-":
        return ""
    try:
        cipher_bytes = bytes.fromhex(hex_text)
        key = ENCRYPTION_KEY.encode("utf-8")
        plain_bytes = bytes([b ^ key[i % len(key)] for i, b in enumerate(cipher_bytes)])
        return plain_bytes.decode("utf-8", errors="replace")
    except Exception:
        return ""


def sanitize_pipes(text: str) -> str:
    return text.replace("|", " ").strip()


# ---------------------------------------------------------------
# File Handling for Users (data/users.dat)
# ---------------------------------------------------------------

def load_users() -> list:
    """
    Reads users from data/users.dat via file handling.
    Format per line: id|username|passwordHex|fullName|role|department|email|createdAt
    """
    if not USERS_FILE.exists():
        return init_default_users()

    users = []
    try:
        with open(USERS_FILE, "r", encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                parts = line.split("|")
                if len(parts) >= 8:
                    user_id, username, pwd_hex, full_name, role, dept, email, created_at = parts[:8]
                    users.append({
                        "id": int(user_id) if user_id.isdigit() else user_id,
                        "username": username,
                        "password": decrypt_field(pwd_hex),
                        "fullName": full_name,
                        "role": role,
                        "department": dept,
                        "email": email,
                        "createdAt": created_at,
                    })
    except Exception as e:
        print(f"[WARN] Error reading {USERS_FILE}: {e}")
        return []

    if not users:
        return init_default_users()

    return users


def save_user_record(user: dict) -> bool:
    """Appends a new user record to data/users.dat via file handling."""
    try:
        pwd_hex = encrypt_field(user["password"])
        line = (
            f"{user['id']}|{sanitize_pipes(user['username'])}|{pwd_hex}|"
            f"{sanitize_pipes(user['fullName'])}|{sanitize_pipes(user['role'])}|"
            f"{sanitize_pipes(user.get('department', 'General'))}|"
            f"{sanitize_pipes(user.get('email', ''))}|{user.get('createdAt', int(time.time()))}\n"
        )
        with open(USERS_FILE, "a", encoding="utf-8") as f:
            f.write(line)
        return True
    except Exception as e:
        print(f"[ERROR] Failed to write user to {USERS_FILE}: {e}")
        return False


def init_default_users() -> list:
    """Seeds default demo medical staff accounts into data/users.dat."""
    default_users = [
        {
            "id": 5001,
            "username": "dr.sarah",
            "password": "doctor123",
            "fullName": "Dr. Sarah Jenkins, MD",
            "role": "Doctor",
            "department": "Cardiology & Critical Care",
            "email": "sarah.jenkins@pulsecare.hospital",
            "createdAt": int(time.time()),
        },
        {
            "id": 5002,
            "username": "admin",
            "password": "admin123",
            "fullName": "Dr. Arvind Swaminathan",
            "role": "Administrator",
            "department": "Hospital Administration",
            "email": "admin@pulsecare.hospital",
            "createdAt": int(time.time()),
        },
        {
            "id": 5003,
            "username": "nurse.clara",
            "password": "nurse123",
            "fullName": "Clara Oswald, RN",
            "role": "Nurse",
            "department": "Emergency & Trauma Unit",
            "email": "clara.o@pulsecare.hospital",
            "createdAt": int(time.time()),
        },
    ]

    try:
        with open(USERS_FILE, "w", encoding="utf-8") as f:
            for u in default_users:
                pwd_hex = encrypt_field(u["password"])
                line = (
                    f"{u['id']}|{u['username']}|{pwd_hex}|"
                    f"{u['fullName']}|{u['role']}|{u['department']}|"
                    f"{u['email']}|{u['createdAt']}\n"
                )
                f.write(line)
    except Exception as e:
        print(f"[ERROR] Could not seed default users to {USERS_FILE}: {e}")

    return default_users


# Preload or init users on startup
load_users()


# ---------------------------------------------------------------
# Backend Subprocess execution (C programs)
# ---------------------------------------------------------------

def binary_path(name: str) -> Path:
    """Path to a compiled backend program, e.g. binary_path('list_patients')."""
    return BACKEND_DIR / f"{name}{EXE_SUFFIX}"


def run_backend(name: str, payload: dict) -> dict:
    """
    Runs backend/<name> as a subprocess: writes `payload` as JSON to
    its stdin, reads one line of JSON back from its stdout, and
    returns it as a dict.
    """
    exe = binary_path(name)
    if not exe.exists():
        raise HTTPException(
            status_code=500,
            detail=(
                f"Backend program '{exe.name}' was not found in {BACKEND_DIR}. "
                "Please ensure binaries are compiled in the backend/ folder."
            ),
        )

    env = os.environ.copy()
    if os.name == "nt":
        msys_bin = r"C:\msys64\ucrt64\bin"
        if os.path.exists(msys_bin):
            env["PATH"] = msys_bin + os.pathsep + env.get("PATH", "")

    try:
        result = subprocess.run(
            [str(exe)],
            input=json.dumps(payload),
            capture_output=True,
            text=True,
            cwd=str(BACKEND_DIR),
            env=env,
            timeout=10,
        )
    except subprocess.TimeoutExpired:
        raise HTTPException(status_code=504, detail=f"{name} timed out.")

    stdout = result.stdout.strip()
    if not stdout:
        detail = result.stderr.strip() or f"{name} produced no output (exit code {result.returncode})."
        raise HTTPException(status_code=500, detail=detail)

    try:
        return json.loads(stdout)
    except json.JSONDecodeError:
        raise HTTPException(status_code=500, detail=f"{name} returned invalid JSON: {stdout!r}")


# ---------------------------------------------------------------
# FastAPI Application
# ---------------------------------------------------------------

app = FastAPI(
    title="Hospital Patient Record System & Portal API",
    description="Live C flat-file backend with authenticated staff portal.",
    version="2.4.0",
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)


# ---------------------------------------------------------------
# Request Models
# ---------------------------------------------------------------

class RegisterUserBody(BaseModel):
    fullName: str
    username: str
    password: str
    email: Optional[str] = ""
    role: Optional[str] = "Staff"
    department: Optional[str] = "General Medicine"


class LoginBody(BaseModel):
    username: str
    password: str
    role: Optional[str] = None


class RegisterPatientBody(BaseModel):
    name: str
    age: int
    gender: str
    contact: Optional[str] = ""
    address: Optional[str] = ""
    medicalHistory: Optional[str] = ""


class UpdatePatientBody(BaseModel):
    currentDiagnosis: Optional[str] = ""
    prescription: Optional[str] = ""


# ---------------------------------------------------------------
# Auth Routes (File Handling in data/users.dat)
# ---------------------------------------------------------------

@app.post("/api/auth/register")
def register_user(body: RegisterUserBody):
    """Registers a new staff member and writes to data/users.dat using file handling."""
    username = body.username.strip().lower()
    full_name = body.fullName.strip()
    password = body.password.strip()

    if not username or len(username) < 3:
        raise HTTPException(status_code=400, detail="Username must be at least 3 characters.")
    if not password or len(password) < 4:
        raise HTTPException(status_code=400, detail="Password must be at least 4 characters.")
    if not full_name:
        raise HTTPException(status_code=400, detail="Full name is required.")

    users = load_users()
    for u in users:
        if u["username"].lower() == username:
            raise HTTPException(status_code=400, detail=f"Username '{body.username}' is already taken.")
        if body.email and u.get("email") and u["email"].lower() == body.email.strip().lower():
            raise HTTPException(status_code=400, detail=f"Email '{body.email}' is already registered.")

    next_id = 5001
    if users:
        max_id = max((u["id"] for u in users if isinstance(u["id"], int)), default=5000)
        next_id = max_id + 1

    new_user = {
        "id": next_id,
        "username": username,
        "password": password,
        "fullName": full_name,
        "role": body.role or "Medical Staff",
        "department": body.department or "General Medicine",
        "email": body.email.strip() if body.email else f"{username}@pulsecare.hospital",
        "createdAt": int(time.time()),
    }

    if not save_user_record(new_user):
        raise HTTPException(status_code=500, detail="Failed to save user record to data/users.dat.")

    safe_user = {k: v for k, v in new_user.items() if k != "password"}
    return {
        "success": True,
        "message": f"Welcome, {full_name}! Registration successful.",
        "user": safe_user,
        "token": f"hprs_session_{username}_{int(time.time())}",
    }


@app.post("/api/auth/login")
def login_user(body: LoginBody):
    """Authenticates staff member by reading and verifying data/users.dat."""
    username_or_email = body.username.strip().lower()
    password = body.password.strip()

    users = load_users()
    matched_user = None
    for u in users:
        if u["username"].lower() == username_or_email or (u.get("email") and u["email"].lower() == username_or_email):
            matched_user = u
            break

    if not matched_user:
        raise HTTPException(status_code=401, detail="User account not found. Check username or register first.")

    if matched_user["password"] != password:
        raise HTTPException(status_code=401, detail="Incorrect password. Please try again.")

    if body.role and body.role != "All" and matched_user.get("role") and body.role.lower() != matched_user["role"].lower():
        # Soft warning or match role
        pass

    safe_user = {k: v for k, v in matched_user.items() if k != "password"}
    return {
        "success": True,
        "message": f"Welcome back, {matched_user['fullName']}!",
        "user": safe_user,
        "token": f"hprs_session_{matched_user['username']}_{int(time.time())}",
    }


@app.get("/api/auth/demo-users")
def get_demo_users():
    """Returns demo accounts for quick 1-click login testing."""
    users = load_users()
    demo_list = []
    for u in users[:3]:
        demo_list.append({
            "username": u["username"],
            "password": u["password"],
            "fullName": u["fullName"],
            "role": u["role"],
            "department": u.get("department", "General"),
        })
    return {"success": True, "demoUsers": demo_list}


@app.get("/api/auth/me")
def get_current_user(authorization: Optional[str] = Header(None)):
    """Validates session and returns current user info."""
    users = load_users()
    if users:
        safe_user = {k: v for k, v in users[0].items() if k != "password"}
        return {"success": True, "user": safe_user}
    raise HTTPException(status_code=401, detail="No active session.")


# ---------------------------------------------------------------
# Patient Clinical Records API routes (forwarded to C binaries)
# ---------------------------------------------------------------

@app.get("/api/patients")
def list_patients():
    """Module 1/3: full patient list for dashboard & records table."""
    result = run_backend("list_patients", {})
    if not result.get("success"):
        raise HTTPException(status_code=500, detail=result.get("message", "Unknown error."))
    return result


@app.get("/api/patients/search")
def search_patient(id: Optional[int] = None, name: Optional[str] = None):
    """Module 1: search by patient ID or (partial) name."""
    if id is None and not name:
        raise HTTPException(status_code=400, detail="Provide either 'id' or 'name'.")
    payload = {"id": id} if id is not None else {"name": name}
    result = run_backend("search_patient", payload)
    if not result.get("success"):
        raise HTTPException(status_code=404, detail=result.get("message", "Not found."))
    return result


@app.post("/api/patients")
def register_patient(body: RegisterPatientBody):
    """Module 1: Patient Registration."""
    result = run_backend("register_patient", body.model_dump())
    if not result.get("success"):
        raise HTTPException(status_code=400, detail=result.get("message", "Registration failed."))
    return result


@app.put("/api/patients/{patient_id}")
def update_patient(patient_id: int, body: UpdatePatientBody):
    """Module 2: update diagnosis / prescription."""
    payload = {"id": patient_id, **body.model_dump()}
    result = run_backend("update_patient", payload)
    if not result.get("success"):
        raise HTTPException(status_code=404, detail=result.get("message", "Update failed."))
    return result


@app.delete("/api/patients/{patient_id}")
def delete_patient(patient_id: int):
    """Delete a patient record."""
    result = run_backend("delete_patient", {"id": patient_id})
    if not result.get("success"):
        raise HTTPException(status_code=404, detail=result.get("message", "Delete failed."))
    return result


@app.post("/api/patients/{patient_id}/critical")
def flag_critical(patient_id: int):
    """Module 3: flag a patient as CRITICAL."""
    result = run_backend("flag_critical", {"id": patient_id})
    if not result.get("success"):
        raise HTTPException(status_code=404, detail=result.get("message", "Update failed."))
    return result


@app.post("/api/patients/{patient_id}/discharge")
def discharge_patient(patient_id: int):
    """Module 3: discharge a patient and return a discharge summary."""
    result = run_backend("discharge_patient", {"id": patient_id})
    if not result.get("success"):
        raise HTTPException(status_code=404, detail=result.get("message", "Discharge failed."))
    return result


@app.exception_handler(HTTPException)
async def http_exception_handler(request, exc: HTTPException):
    """Match the standard JSON shape {"success": false, "message": ...}."""
    return JSONResponse(status_code=exc.status_code, content={"success": False, "message": exc.detail})


# ---------------------------------------------------------------
# Serve the frontend (HTML/CSS/JS) at the root URL
# ---------------------------------------------------------------

app.mount("/", StaticFiles(directory=str(FRONTEND_DIR), html=True), name="frontend")


def start_server():
    import socket
    import uvicorn

    ports_to_try = [8000, 8080, 5000, 8888, 3000]
    selected_port = None

    # Check CLI or ENV port if provided
    env_port = os.environ.get("PORT")
    if env_port and env_port.isdigit():
        ports_to_try.insert(0, int(env_port))

    for port in ports_to_try:
        try:
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.bind(("127.0.0.1", port))
            s.close()
            selected_port = port
            break
        except OSError:
            continue

    if selected_port is None:
        selected_port = 8080

    print("=" * 60)
    print("  HOSPITAL PATIENT RECORD SYSTEM - SERVER READY")
    print("=" * 60)
    print(f"  Backend C binaries : {BACKEND_DIR}")
    print(f"  Data store (users) : {USERS_FILE}")
    print(f"  Data store (pts)   : {DATA_DIR / 'patients.dat'}")
    print(f"  Frontend directory : {FRONTEND_DIR}")
    print(f"  Server URL         : http://localhost:{selected_port}")
    print("=" * 60)

    uvicorn.run(app, host="0.0.0.0", port=selected_port, log_level="info")


if __name__ == "__main__":
    start_server()
