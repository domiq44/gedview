#!/bin/sh
# Installe les hooks Git du projet.
set -e
HOOK_DIR="$(git rev-parse --git-dir)/hooks"
cp scripts/pre-commit "$HOOK_DIR/pre-commit"
chmod +x "$HOOK_DIR/pre-commit"
echo "Hook pre-commit installé."
