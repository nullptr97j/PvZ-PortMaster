#!/bin/bash

# ============================================
# PvZ Portable - PortMaster Packager
# ============================================
#
# Creates the distributable PortMaster ZIP.
#
# Copyrighted game assets are NOT included.
# ============================================

set -euo pipefail

# ============================================
# Colors
# ============================================

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# ============================================
# Configuration
# ============================================

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

BUILD_DIR="$SCRIPT_DIR/portmaster-build"
PORTMASTER_DIR="$SCRIPT_DIR/portmaster"

DIST_ROOT="$SCRIPT_DIR/dist"
DIST_DIR="$DIST_ROOT/pvz_portable"

BINARY="$BUILD_DIR/pvz-portable"
ZIP_NAME="pvz_portable.zip"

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

    if [ ! -f "$PORTMASTER_DIR/README.md" ]; then
        print_error "Missing: $PORTMASTER_DIR/README.md"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/screenshot.png" ]; then
        print_error "Missing: $PORTMASTER_DIR/screenshot.png"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/gameinfo.xml" ]; then
        print_error "Missing: $PORTMASTER_DIR/gameinfo.xml"
        missing=1
    fi

    if [ ! -f "$PORTMASTER_DIR/pvz_portable/PvzPortable.gptk" ]; then
        print_error "Missing: $PORTMASTER_DIR/pvz_portable/PvzPortable.gptk"
        missing=1
    fi

    if [ ! -d "$PORTMASTER_DIR/pvz_portable/licenses" ]; then
        print_error "Missing: $PORTMASTER_DIR/pvz_portable/licenses/"
        missing=1
    fi

    if [ ! -d "$PORTMASTER_DIR/pvz_portable/libs.aarch64" ]; then
        print_error "Missing: $PORTMASTER_DIR/pvz_portable/libs.aarch64/"
        missing=1
    fi

    if [ "$missing" -ne 0 ]; then
        print_error "Required files are missing. Aborting."
        exit 1
    fi

    print_success "All required files present"
}

# ============================================
# Create distribution tree
# ============================================

create_distribution() {
    print_status "Creating distribution directory..."

    rm -rf "$DIST_DIR"

    mkdir -p "$DIST_DIR/pvz_portable"

    print_success "Distribution directory created"
}

# ============================================
# Copy package files
# ============================================

copy_files() {
    print_status "Copying PortMaster package files..."

    # ----------------------------------------
    # Root package files
    # ----------------------------------------

    cp "$PORTMASTER_DIR/PvzPortable.sh" \
       "$DIST_DIR/"

    cp "$PORTMASTER_DIR/port.json" \
       "$DIST_DIR/"

    cp "$PORTMASTER_DIR/README.md" \
       "$DIST_DIR/"

    cp "$PORTMASTER_DIR/screenshot.png" \
       "$DIST_DIR/"

    cp "$PORTMASTER_DIR/gameinfo.xml" \
       "$DIST_DIR/"

    chmod 755 "$DIST_DIR/PvzPortable.sh"

    # ----------------------------------------
    # Inner port directory
    # ----------------------------------------

    cp "$PORTMASTER_DIR/pvz_portable/PvzPortable.gptk" \
       "$DIST_DIR/pvz_portable/"

    cp -r "$PORTMASTER_DIR/pvz_portable/licenses" \
          "$DIST_DIR/pvz_portable/"

    cp -r "$PORTMASTER_DIR/pvz_portable/libs.aarch64" \
          "$DIST_DIR/pvz_portable/"

    # ----------------------------------------
    # Fresh executable
    # ----------------------------------------

    cp "$BINARY" \
       "$DIST_DIR/pvz_portable/pvz_portable.aarch64"

    chmod 755 "$DIST_DIR/pvz_portable/pvz_portable.aarch64"

    print_success "Package files copied"
}

# ============================================
# Create ZIP
# ============================================

create_zip() {
    print_status "Creating ZIP archive..."

    mkdir -p "$DIST_ROOT"

    rm -f "$DIST_ROOT/$ZIP_NAME"

    cd "$DIST_DIR"

    zip -r "$DIST_ROOT/$ZIP_NAME" . \
        -x "*.DS_Store" \
        -x "*.git*"

    cd "$SCRIPT_DIR"

    print_success "Created $DIST_ROOT/$ZIP_NAME"

    print_status "Package size: $(du -h "$DIST_ROOT/$ZIP_NAME" | cut -f1)"
}

# ============================================
# Show package contents
# ============================================

show_contents() {
    echo ""
    echo "========================================="
    print_status "Package contents:"
    echo "========================================="
    echo ""

    unzip -l "$DIST_ROOT/$ZIP_NAME"

    echo ""
}

# ============================================
# Summary
# ============================================

show_summary() {
    echo ""
    echo "========================================="
    print_success "DISTRIBUTION PACKAGE CREATED!"
    echo "========================================="
    echo ""
    echo "📦 Package:"
    echo "   $DIST_ROOT/$ZIP_NAME"
    echo ""
    echo "📁 Package root:"
    echo "   PvzPortable.sh"
    echo "   port.json"
    echo "   README.md"
    echo "   screenshot.png"
    echo "   gameinfo.xml"
    echo "   pvz_portable/"
    echo ""
    echo "❌ Copyrighted game assets are NOT included."
    echo ""
    echo "The package is ready to be installed"
    echo "through PortMaster."
    echo ""
}

# ============================================
# Main
# ============================================

main() {
    echo ""
    echo "========================================="
    echo "🌱 PvZ Portable - PortMaster Packager"
    echo "========================================="
    echo ""

    check_required_files
    create_distribution
    copy_files
    create_zip
    show_contents
    show_summary
}

main