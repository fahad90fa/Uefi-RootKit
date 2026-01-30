# Contributing to UEFI Rootkit Framework

Thank you for your interest in contributing to this security research project! This document provides guidelines for contributing code, documentation, and improvements.

## 🎯 Contribution Goals

We welcome contributions that:
- ✅ Improve detection and mitigation capabilities
- ✅ Enhance code quality and security
- ✅ Add support for additional platforms
- ✅ Improve documentation and educational value
- ✅ Fix bugs and address issues

## ⚠️ Important Notice

**This project is for authorized security research only.** All contributions must:
- Serve legitimate defensive security purposes
- Not facilitate unauthorized access
- Include appropriate warnings and safeguards
- Comply with ethical security research standards

## 🚀 Getting Started

### 1. Fork and Clone

```bash
# Fork the repository on GitHub
# Then clone your fork
git clone https://github.com/YOUR_USERNAME/uefi-rootkit.git
cd uefi-rootkit
git remote add upstream https://github.com/ORIGINAL_OWNER/uefi-rootkit.git
```

### 2. Set Up Development Environment

```bash
# Install dependencies
sudo apt update
sudo apt install -y build-essential gcc nasm iasl uuid-dev git python3 nodejs npm

# Initialize submodules
git submodule update --init --recursive

# Build project to verify setup
./run.sh
```

### 3. Create a Branch

```bash
# Create a feature branch
git checkout -b feature/your-feature-name

# Or a bugfix branch
git checkout -b fix/issue-description
```

## 📝 Contribution Types

### Code Contributions

#### Firmware Implants (C/UEFI)
- Follow EDK2 coding standards
- Use explicit type definitions (`UINT32`, `EFI_STATUS`)
- Include error handling for all operations
- Add comments for complex firmware interactions
- Test on QEMU before submitting

**Example:**
```c
EFI_STATUS
EFIAPI
MyFunction (
  IN  EFI_HANDLE        ImageHandle,
  IN  EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  
  // Clear documentation of purpose
  Status = PerformOperation();
  if (EFI_ERROR(Status)) {
    return Status;
  }
  
  return EFI_SUCCESS;
}
```

#### C2 Backend (Python/Flask)
- Follow PEP 8 style guide
- Use type hints where applicable
- Write docstrings for all functions
- Include error handling and logging
- Add unit tests for new features

**Example:**
```python
def process_beacon(device_guid: str, beacon_data: dict) -> dict:
    """
    Process incoming beacon from implanted device.
    
    Args:
        device_guid: Unique device identifier
        beacon_data: Beacon payload containing system info
        
    Returns:
        dict: Response with queued commands
        
    Raises:
        ValueError: If beacon_data is malformed
    """
    logger.info(f"Processing beacon from {device_guid}")
    # Implementation
```

#### C2 Frontend (JavaScript/React)
- Use ESLint with provided configuration
- Follow React hooks best practices
- Add PropTypes or TypeScript types
- Ensure responsive design
- Test on multiple browsers

**Example:**
```javascript
const DeviceCard = ({ device, onSelect }) => {
  const [expanded, setExpanded] = useState(false);
  
  return (
    <Card onClick={() => onSelect(device.guid)}>
      {/* Component implementation */}
    </Card>
  );
};

DeviceCard.propTypes = {
  device: PropTypes.object.isRequired,
  onSelect: PropTypes.func.isRequired,
};
```

### Documentation Contributions

- Fix typos and grammatical errors
- Improve clarity and readability
- Add missing documentation for features
- Translate documentation (if applicable)
- Add diagrams and visual aids

### Detection & Mitigation

- Add new detection methods
- Improve validation scripts
- Add YARA rules for implant detection
- Contribute SIEM integration examples
- Document defensive techniques

## 🔍 Code Review Process

### Pull Request Guidelines

1. **Clear Title**: Use descriptive PR titles
   - ✅ "Add CHIPSEC detection module for SEC implant"
   - ❌ "Update code"

2. **Description**: Explain what and why
   ```markdown
   ## Changes
   - Added detection for SEC phase implant via CHIPSEC
   - Checks for SPI FLOCKDN register tampering
   - Validates Boot Guard ACM integrity
   
   ## Testing
   - Tested on ThinkPad T480s
   - Validated false positive rate on clean systems
   
   ## Related Issues
   Closes #123
   ```

3. **Small, Focused PRs**: One feature/fix per PR
4. **Pass All Tests**: Ensure CI/CD passes
5. **Update Documentation**: Document new features

### Code Review Checklist

- [ ] Code follows project style guidelines
- [ ] All tests pass
- [ ] New features have tests
- [ ] Documentation updated
- [ ] No security vulnerabilities introduced
- [ ] No hardcoded secrets or credentials
- [ ] Ethical use warnings included where appropriate

## 🧪 Testing

### Unit Tests

```bash
# Python backend tests
cd c2_server/backend
source venv/bin/activate
pytest tests/

# Frontend tests
cd c2_server/frontend
npm test
```

### Integration Tests

```bash
# Test full build
./run.sh clean
./run.sh

# Test supply chain package
./run.sh supply-chain

# Test in QEMU
./run.sh qemu
```

### Manual Testing Checklist

- [ ] Build completes without errors
- [ ] Firmware implants load in QEMU
- [ ] C2 server starts successfully
- [ ] Authentication works correctly
- [ ] NVRAM commands execute properly
- [ ] Detection scripts identify implants

## 📋 Commit Guidelines

### Commit Message Format

```
type(scope): Brief description

Detailed explanation of changes (if needed)

- Bullet points for multiple changes
- Reference issues: Fixes #123

Signed-off-by: Your Name <your.email@example.com>
```

### Commit Types

- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation changes
- `style`: Code formatting (no functional changes)
- `refactor`: Code restructuring
- `test`: Adding or updating tests
- `chore`: Maintenance tasks

### Examples

```bash
# Good commits
git commit -m "feat(c2): Add WebSocket authentication for real-time updates"
git commit -m "fix(implant): Correct SPI unlock sequence for newer chipsets"
git commit -m "docs(readme): Add Fedora installation instructions"

# Bad commits
git commit -m "fixed stuff"
git commit -m "update"
```

## 🔒 Security Guidelines

### Reporting Security Issues

**DO NOT** open public issues for security vulnerabilities.

Instead:
1. Email fahad1562009@gmail.com with details
2. Include proof of concept if available
3. Allow 90 days for fix before disclosure
4. We'll credit you in acknowledgments

### Secure Coding Practices

1. **No Hardcoded Secrets**
   ```python
   # Bad
   API_KEY = "sk_live_abc123"
   
   # Good
   API_KEY = os.environ.get('API_KEY')
   ```

2. **Input Validation**
   ```python
   # Validate all user input
   if not re.match(r'^[a-f0-9\-]{36}$', device_guid):
       raise ValueError("Invalid GUID format")
   ```

3. **Secure Defaults**
   ```python
   # Require explicit opt-in for dangerous operations
   def flash_firmware(image_path, force=False):
       if not force:
           raise ValueError("Must explicitly set force=True")
   ```

## 🎨 Code Style

### C/UEFI Code

Follow [EDK2 C Coding Standards](https://github.com/tianocore/tianocore.github.io/wiki/Code-Style-C):
- 2-space indentation
- Camel case for functions: `MyFunction()`
- All caps for constants: `MAX_BUFFER_SIZE`
- Explicit types: `UINT32`, not `unsigned int`

### Python Code

Follow [PEP 8](https://pep8.org/):
- 4-space indentation
- Snake case for functions: `my_function()`
- Type hints encouraged
- Docstrings for all public functions

### JavaScript/React Code

Follow Airbnb style guide:
- 2-space indentation
- Camel case for variables: `myVariable`
- Pascal case for components: `MyComponent`
- Use hooks, avoid class components

## 📚 Resources

### Useful Documentation

- [UEFI Specification](https://uefi.org/specifications)
- [EDK2 Documentation](https://github.com/tianocore/tianocore.github.io/wiki)
- [CHIPSEC Documentation](https://chipsec.github.io/)
- [Intel Software Developer Manuals](https://software.intel.com/content/www/us/en/develop/articles/intel-sdm.html)

### Testing Platforms

- QEMU with OVMF firmware
- Real hardware (with authorization!)
- Virtual machines for C2 testing

## 🤝 Community

### Communication Channels

- **GitHub Issues**: Bug reports and feature requests
- **GitHub Discussions**: General questions and ideas
- **Pull Requests**: Code contributions

### Code of Conduct

- Be respectful and professional
- Focus on technical merit
- No harassment or discrimination
- Use inclusive language
- Assume good intentions

## ✅ Checklist Before Submitting

- [ ] Code builds successfully
- [ ] All tests pass
- [ ] Code follows style guidelines
- [ ] Documentation updated
- [ ] Commit messages are clear
- [ ] PR description is complete
- [ ] Ethical considerations addressed
- [ ] No security vulnerabilities introduced

## 📄 License

By contributing, you agree that your contributions will be licensed under the same Research License as the project.

## 🙏 Recognition

All contributors will be acknowledged in:
- README.md acknowledgments section
- Release notes for their contributions
- Security hall of fame (for vulnerability reporters)

---

**Thank you for contributing to defensive security research!**

For questions, open an issue or discussion on GitHub.
