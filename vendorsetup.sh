#!/bin/bash

# Decompress prebuilt compressed GMS APEXes for Linux 4.9 compatibility
if [ -d "vendor/pixel/gms" ]; then
    find vendor/pixel/gms -type f -name "*.apex" -print0 2>/dev/null | while IFS= read -r -d '' f; do
        if unzip -l "$f" 2>/dev/null | grep -q "original_apex"; then
            echo "[RMX1971] Decompressing $f..."
            unzip -p "$f" original_apex > "${f}.tmp" && mv "${f}.tmp" "$f"
        fi
    done
fi
