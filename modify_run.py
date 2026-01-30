#!/usr/bin/env python3
import re

# Read the file
with open('run.sh', 'r') as f:
    content = f.read()

# Replace the help text line
content = content.replace('  (no args)    - Interactive menu', '  menu         - Interactive menu\n  (no args)    - Auto-build all components')

# Replace the final else block
old_else = '''elif [ "$1" = "advanced" ]; then
    advanced_tools_menu
    exit 0
else
    main_menu
fi'''

new_else = '''elif [ "$1" = "advanced" ]; then
    advanced_tools_menu
    exit 0
elif [ "$1" = "menu" ]; then
    main_menu
else
    # Auto-build mode when no arguments provided
    print_banner
    
    echo -e "${YELLOW}╔══════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${YELLOW}║         AUTO-BUILD MODE: Building All Components            ║${NC}"
    echo -e "${YELLOW}║   (Use './run.sh menu' for interactive mode)                ║${NC}"
    echo -e "${YELLOW}╚══════════════════════════════════════════════════════════════╝${NC}\\n"
    
    # Check dependencies first
    check_dependencies || {
        echo -e "\\n${RED}[!] Dependency check failed. Install missing components and try again.${NC}\\n"
        exit 1
    }
    
    # Compile all components
    echo -e "\\n${CYAN}[*] Starting automatic compilation of all components...${NC}\\n"
    sleep 2
    
    compile_stage1 || echo -e "${YELLOW}[!] Stage 1 compilation had issues (continuing...)${NC}"
    compile_stage3 || echo -e "${YELLOW}[!] Stage 3 compilation had issues (continuing...)${NC}"
    compile_stage2 || echo -e "${YELLOW}[!] Stage 2 compilation had issues (continuing...)${NC}"
    
    echo -e "\\n${GREEN}╔══════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${GREEN}║              AUTO-BUILD COMPLETE                             ║${NC}"
    echo -e "${GREEN}╚══════════════════════════════════════════════════════════════╝${NC}\\n"
    
    # Show final status
    show_status
    
    echo -e "\\n${CYAN}[*] Next steps:${NC}"
    echo -e "  ${YELLOW}1${NC}) Build supply chain package: ${BLUE}./run.sh supply-chain${NC}"
    echo -e "  ${YELLOW}2${NC}) Run QEMU testing:          ${BLUE}./run.sh qemu${NC}"
    echo -e "  ${YELLOW}3${NC}) Validate deployment:       ${BLUE}sudo ./utils/tier0_validator.sh${NC}"
    echo -e "  ${YELLOW}4${NC}) Send NVRAM commands:       ${BLUE}sudo ./utils/nvram_c2_client <command>${NC}\\n"
fi'''

content = content.replace(old_else, new_else)

# Write back
with open('run.sh', 'w') as f:
    f.write(content)

print("run.sh modified successfully!")
