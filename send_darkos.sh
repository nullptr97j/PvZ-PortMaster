#!/bin/bash

# ============================================
# Plants vs. Zombies - DarkOS Sender
# ============================================
#
# Deploys the current PvZ Portable build to
# a PortMaster installation over SSH.
#
# Repository layout:
#
# portmaster/
# ├── port.json
# ├── README.md
# ├── screenshot.png
# ├── gameinfo.xml
# ├── PvzPortable.sh
# └── pvz_portable/
#     ├── pvz_portable.aarch64
#     ├── PvzPortable.gptk
#     ├── libs.aarch64/
#     └── licenses/
#
# Device layout:
#
# /roms2/ports/
# ├── PvzPortable.sh
# └── pvz_portable/
#     ├── port.json
#     ├── README.md
#     ├── screenshot.png
#     ├── gameinfo.xml
#     ├── pvz_portable.aarch64
#     ├── PvzPortable.gptk
#     ├── libs.aarch64/
#     ├── licenses/
#     ├── main.pak
#     └── properties/
#
# ============================================

set -euo pipefail

# ============================================
# Configuration
# ============================================

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

PORTMASTER_DIR="$SCRIPT_DIR/portmaster"
PORT_DIR="$PORTMASTER_DIR/pvz_portable"

BUILD_DIR="$SCRIPT_DIR/portmaster-build"
ASSET_DIR="$SCRIPT_DIR/out"

BINARY="$BUILD_DIR/pvz-portable"

HANDHELD_IP="192.168.0.18"
SSH_USER="ark"

REMOTE_PORTS="/roms2/ports"
REMOTE_PORT="$REMOTE_PORTS/pvz_portable"
REMOTE_LAUNCHER="$REMOTE_PORTS/PvzPortable.sh"

# ============================================
# Output helpers
# ============================================

print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# ============================================
# Checks
# ============================================

check_ssh_connection() {
    print_status "Testing SSH connection to $SSH_USER@$HANDHELD_IP..."

    if ssh \
        -o ConnectTimeout=5 \
        -o BatchMode=yes \
        "$SSH_USER@$HANDHELD_IP" \
        "echo Connected" > /dev/null 2>&1
    then
        print_success "SSH connection successful"
    else
        print_error "Cannot connect to $HANDHELD_IP"
        echo ""
        echo "Make sure:"
        echo "  1. RGB30 is powered on"
        echo "  2. RGB30 is connected to the network"
        echo "  3. SSH is enabled"
        echo "  4. The IP address is correct: $HANDHELD_IP"
        exit 1
    fi
}

check_required_files() {
    print_status "Checking required files..."

    local missing=0

    if [ ! -f "$BINARY" ]; then
        print_error "Missing build: $BINARY"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/PvzPortable.sh" ]; then
        print_error "Missing: $PORTMASTER_DIR/PvzPortable.sh"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/port.json" ]; then
        print_error "Missing: $PORTMASTER_DIR/port.json"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/gameinfo.xml" ]; then
        print_error "Missing: $PORTMASTER_DIR/gameinfo.xml"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/README.md" ]; then
        print_error "Missing: $PORTMASTER_DIR/README.md"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/screenshot.png" ]; then
        print_error "Missing: $PORTMASTER_DIR/screenshot.png"
        missing=1
    fi

    if [ ! -f "$PORT_DIR/PvzPortable.gptk" ]; then
        print_error "Missing: $PORT_DIR/PvzPortable.gptk"
        missing=1
    fi

    if [ ! -d "$PORT_DIR/libs.aarch64" ]; then
        print_error "Missing: $PORT_DIR/libs.aarch64"
        missing=1
    fi

    if [ ! -d "$PORT_DIR/licenses" ]; then
        print_error "Missing: $PORT_DIR/licenses"
        missing=1
    fi

    if [ ! -f "$ASSET_DIR/main.pak" ]; then
        print_error "Missing game asset: $ASSET_DIR/main.pak"
        missing=1
    fi

    if [ ! -d "$ASSET_DIR/properties" ]; then
        print_error "Missing game assets: $ASSET_DIR/properties/"
        missing=1
    fi

    if [ "$missing" -ne 0 ]; then
        print_error "Required files are missing. Aborting."
        exit 1
    fi

    print_success "All required files present"
}

# ============================================
# Prepare local tree
# ============================================

update_binary() {
    print_status "Updating PortMaster binary..."

    cp "$BINARY" "$PORT_DIR/pvz_portable.aarch64"
    chmod 755 "$PORT_DIR/pvz_portable.aarch64"

    print_success "Binary updated"
}

# ============================================
# Remote setup
# ============================================

prepare_remote_directories() {
    print_status "Preparing remote directories..."

    ssh "$SSH_USER@$HANDHELD_IP" \
        "mkdir -p '$REMOTE_PORT' '$REMOTE_PORT/properties'"

    print_success "Remote directories ready"
}

# ============================================
# Transfer PortMaster files
# ============================================

transfer_launcher() {
    print_status "Transferring launcher..."

    scp \
        "$PORTMASTER_DIR/PvzPortable.sh" \
        "$SSH_USER@$HANDHELD_IP:$REMOTE_PORTS/"

    print_success "Launcher transferred"
}

transfer_portmaster_files() {
    print_status "Transferring PortMaster files..."

    # Metadata lives in the outer portmaster directory.
    rsync -avzP \
        "$PORTMASTER_DIR/port.json" \
        "$PORTMASTER_DIR/README.md" \
        "$PORTMASTER_DIR/gameinfo.xml" \
        "$PORTMASTER_DIR/screenshot.png" \
        "$SSH_USER@$HANDHELD_IP:$REMOTE_PORT/"

    # The contents of the inner pvz_portable directory are
    # flattened into the actual PortMaster installation.
    rsync -avzP \
        "$PORT_DIR/" \
        "$SSH_USER@$HANDHELD_IP:$REMOTE_PORT/"

    print_success "PortMaster files transferred"
}

# ============================================
# Transfer copyrighted game assets
# ============================================

transfer_game_assets() {
    print_status "Transferring game assets..."

    scp \
        "$ASSET_DIR/main.pak" \
        "$SSH_USER@$HANDHELD_IP:$REMOTE_PORT/"

    rsync -avzP \
        "$ASSET_DIR/properties/" \
        "$SSH_USER@$HANDHELD_IP:$REMOTE_PORT/properties/"

    print_success "Game assets transferred"
}

# ============================================
# Verify installation
# ============================================

verify_installation() {
    print_status "Verifying installation..."

    local failed=0

    if ssh "$SSH_USER@$HANDHELD_IP" \
        "test -x '$REMOTE_LAUNCHER'"
    then
        print_success "Launcher found"
    else
        print_error "Launcher missing: $REMOTE_LAUNCHER"
        failed=1
    fi

    if ssh "$SSH_USER@$HANDHELD_IP" \
        "test -x '$REMOTE_PORT/pvz_portable.aarch64'"
    then
        print_success "Game binary found"
    else
        print_error "Game binary missing: $REMOTE_PORT/pvz_portable.aarch64"
        failed=1
    fi

    if ssh "$SSH_USER@$HANDHELD_IP" \
        "test -f '$REMOTE_PORT/main.pak'"
    then
        print_success "main.pak found"
    else
        print_error "main.pak missing"
        failed=1
    fi

    if ssh "$SSH_USER@$HANDHELD_IP" \
        "test -d '$REMOTE_PORT/properties'"
    then
        print_success "properties directory found"
    else
        print_error "properties directory missing"
        failed=1
    fi

    if [ "$failed" -ne 0 ]; then
        print_error "Installation verification failed."
        exit 1
    fi

    print_success "Installation verified"
}

# ============================================
# Summary
# ============================================

show_summary() {
    echo ""
    echo "========================================="
    print_success "DEPLOYMENT COMPLETE!"
    echo "========================================="
    echo ""
    echo "📦 Game:"
    echo "   PvZ Portable"
    echo ""
    echo "📍 Port directory:"
    echo "   $REMOTE_PORT/"
    echo ""
    echo "🎮 Launcher:"
    echo "   $REMOTE_LAUNCHER"
    echo ""
    echo "📡 Target:"
    echo "   $SSH_USER@$HANDHELD_IP"
    echo ""
    echo "The latest build and local game assets"
    echo "have been deployed to the RGB30."
    echo ""
}

# ============================================
# Main
# ============================================

main() {
    echo ""
    echo "========================================="
    echo "🌱 PvZ Portable - DarkOS Sender"
    echo "========================================="
    echo ""

    check_ssh_connection
    check_required_files

    update_binary

    prepare_remote_directories

    transfer_launcher
    transfer_portmaster_files
    transfer_game_assets

    verify_installation

    show_summary
}

main