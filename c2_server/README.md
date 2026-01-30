# UEFI Rootkit C2 Server

Production-grade Command & Control infrastructure for Tier-0 firmware implants.

---

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│ IMPLANTED DEVICES                                        │
│ ├─> ImplantSmm.efi writes beacons to NVRAM             │
│ └─> ImplantSmm.efi writes exfil data to ACPI WMI       │
└─────────────────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────────────────┐
│ BRIDGE AGENTS                                            │
│ ├─> uefi_beacond (Linux) - NVRAM → HTTPS               │
│ └─> wmi_collector (Windows) - WMI → HTTPS              │
└─────────────────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────────────────┐
│ C2 INFRASTRUCTURE (Docker)                              │
│ ├─> Flask Backend (Python) - API + WebSocket           │
│ ├─> React Frontend (Node) - Web Dashboard              │
│ └─> PostgreSQL Database - Persistent storage           │
└─────────────────────────────────────────────────────────┘
                    ↓
┌─────────────────────────────────────────────────────────┐
│ OPERATORS                                                │
│ └─> Web browser access to C2 dashboard                 │
└─────────────────────────────────────────────────────────┘
```

---

## Quick Start

### Prerequisites

- Docker 24.0+
- Docker Compose 2.20+
- OpenSSL (for certificate generation)

### 1. Generate TLS Certificates

```bash
cd c2_server/backend
mkdir -p certs

openssl req -x509 -newkey rsa:4096 -nodes \
  -keyout certs/server.key \
  -out certs/server.crt \
  -days 365 \
  -subj "/C=US/ST=State/L=City/O=Organization/CN=c2.example.com"

chmod 600 certs/server.key
chmod 644 certs/server.crt
```

### 2. Configure Environment

```bash
cd c2_server

cp .env.example .env

openssl rand -hex 32 > C2_SECRET_KEY.txt
openssl rand -hex 32 > JWT_SECRET_KEY.txt
openssl rand -hex 32 > C2_MASTER_KEY.txt

cat > .env <<EOF
C2_SECRET_KEY=$(cat C2_SECRET_KEY.txt)
JWT_SECRET_KEY=$(cat JWT_SECRET_KEY.txt)
C2_MASTER_KEY=$(cat C2_MASTER_KEY.txt)
DATABASE_URL=postgresql://c2user:$(openssl rand -hex 16)@postgres:5432/c2db
EOF

chmod 600 .env
```

### 3. Deploy with Docker

```bash
docker-compose up -d

docker-compose logs -f backend
```

### 4. Initialize Database & Create Operator

```bash
docker exec -it c2_backend flask init-db

docker exec -it c2_backend flask create-operator
```

### 5. Access Dashboard

Open browser to: `https://localhost`

Default credentials created in step 4.

---

## Components

### Backend (Flask API)

**Location**: `backend/app.py`  
**Port**: 5000 (HTTPS)  
**Database**: PostgreSQL

**API Endpoints**:
- `POST /api/auth/login` - Username/password authentication
- `POST /api/auth/totp` - TOTP 2FA verification
- `GET /api/devices` - List all implanted devices
- `GET /api/devices/<guid>` - Get device details
- `POST /api/devices/<guid>/command` - Issue remote command
- `POST /api/beacons` - Receive beacon from agent
- `POST /api/exfil` - Receive exfiltrated data

**WebSocket Events**:
- `device_update` - Device status changed
- `new_beacon` - New beacon received
- `command_update` - Command status changed

### Frontend (React Dashboard)

**Location**: `frontend/`  
**Port**: 443 (HTTPS), 80 (HTTP redirect)  
**Framework**: React 18 + Material-UI + D3.js

**Pages**:
- `/login` - Authentication (username/password + TOTP)
- `/dashboard` - Overview with stats and recent activity
- `/devices` - Device inventory with search
- `/devices/:guid` - Device details with command interface
- `/commands` - Command history and status
- `/exfil` - Exfiltrated data viewer
- `/topology` - Network topology visualization (D3.js)
- `/settings` - Configuration panel

### Bridge Agents

**Linux Agent**: `agents/uefi_beacond`
- Polls `/sys/firmware/efi/efivars/` for `SmmBeacon-*` variables
- Encrypts with ChaCha20-Poly1305
- POSTs to `/api/beacons` via HTTPS

**Windows Agent**: `agents/wmi_collector.exe`
- Queries `root\WMI` for `SmmExfil_*` classes
- Encrypts with AES-256-GCM
- POSTs to `/api/exfil` via HTTPS

See `agents/README.md` for installation instructions.

---

## Configuration

### Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| `C2_SECRET_KEY` | Flask secret key (hex) | Random |
| `JWT_SECRET_KEY` | JWT signing key (hex) | Random |
| `C2_MASTER_KEY` | Encryption master key (32 bytes) | Random |
| `DATABASE_URL` | PostgreSQL connection string | `sqlite:///c2_server.db` |
| `BEACON_TIMEOUT` | Beacon timeout (seconds) | 600 |
| `REQUIRE_CLIENT_CERT` | Enforce mutual TLS | `false` |

### Database Models

- `Operator` - C2 user accounts with TOTP
- `ImplantedDevice` - Device inventory
- `Beacon` - Heartbeat records
- `Command` - Command queue and history
- `ExfilData` - Exfiltrated data storage
- `AuditLog` - Complete audit trail

---

## Security Features

### Authentication
- JWT with 10-minute expiration
- TOTP 2FA (6-digit codes)
- Optional client certificate authentication

### Encryption
- **C2↔Agent**: ChaCha20-Poly1305 + HMAC-SHA256
- **NVRAM Payloads**: AES-256-GCM
- **Database**: Encrypted columns for sensitive data

### Hardening
- HTTPS only (no HTTP except redirect)
- CORS restricted to localhost:3000
- Session timeout (10 minutes)
- Complete audit logging
- TLS fingerprint mimicry

### OPSEC
- Mimics Windows Update TLS fingerprint
- Jittered beacon intervals (4-7 minutes)
- No persistent logs on implanted devices
- Self-destruct capability
- Dead drop resolver support (planned)

---

## Development

### Run Backend Locally

```bash
cd backend

python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt

flask init-db
flask create-operator

flask run --host=0.0.0.0 --port=5000 --cert=certs/server.crt --key=certs/server.key
```

### Run Frontend Locally

```bash
cd frontend

npm install
npm run dev
```

Access at: `http://localhost:3000`

### Run Tests

```bash
cd backend
pytest tests/

cd frontend
npm test
```

---

## Production Deployment

### Hardening Checklist

- [ ] Generate strong random keys (32+ bytes)
- [ ] Use production PostgreSQL (not SQLite)
- [ ] Enable client certificate authentication
- [ ] Configure firewall rules (restrict to VPN)
- [ ] Set up log rotation
- [ ] Enable database backups
- [ ] Use HSM for key storage
- [ ] Implement rate limiting
- [ ] Deploy behind reverse proxy (Nginx/Traefik)
- [ ] Use domain fronting or CDN
- [ ] Enable intrusion detection
- [ ] Set up alerting (failed auth, new devices)

### Reverse Proxy Example (Nginx)

```nginx
upstream c2_backend {
    server localhost:5000;
}

server {
    listen 443 ssl http2;
    server_name c2.example.com;

    ssl_certificate /etc/letsencrypt/live/c2.example.com/fullchain.pem;
    ssl_certificate_key /etc/letsencrypt/live/c2.example.com/privkey.pem;

    location / {
        proxy_pass https://c2_backend;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection 'upgrade';
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
    }
}
```

---

## Troubleshooting

### Backend won't start

```bash
docker-compose logs backend

docker exec -it c2_backend python -c "import flask; print(flask.__version__)"
```

### Database connection errors

```bash
docker-compose ps postgres

docker exec -it c2_postgres psql -U c2user -d c2db
```

### Frontend can't reach backend

```bash
docker-compose logs frontend

curl -k https://localhost:5000/api/auth/login
```

### Agent can't connect to C2

```bash
telnet c2.example.com 443

openssl s_client -connect c2.example.com:443 -showcerts
```

---

## Monitoring

### Check Service Status

```bash
docker-compose ps
docker-compose logs -f --tail=100

docker stats
```

### Database Queries

```bash
docker exec -it c2_postgres psql -U c2user -d c2db

SELECT COUNT(*) FROM implanted_devices;
SELECT COUNT(*) FROM beacons WHERE timestamp > NOW() - INTERVAL '1 hour';
SELECT COUNT(*) FROM commands WHERE status = 'pending';
```

### View Audit Log

```bash
docker exec -it c2_backend python -c "
from app import app, db, AuditLog
with app.app_context():
    logs = AuditLog.query.order_by(AuditLog.timestamp.desc()).limit(20).all()
    for log in logs:
        print(f'{log.timestamp} [{log.operator.username}] {log.action}')
"
```

---

## License

Authorized red team operations only. Not for malicious use.
