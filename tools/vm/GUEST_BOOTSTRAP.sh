#!/usr/bin/env bash
# Run INSIDE the isolated Ubuntu guest after verifying this script.
set -Eeuo pipefail
if [[ "$(id -u)" -eq 0 ]]; then echo 'Run as your regular Ubuntu user, not root'; exit 2; fi
if [[ "$(uname -s)" != Linux ]]; then exit 2; fi
sudo apt-get update
sudo DEBIAN_FRONTEND=noninteractive apt-get install -y ca-certificates curl git python3 python3-venv python3-pip build-essential cmake ninja-build pkg-config libgl1-mesa-dev libasound2-dev libx11-dev openssh-server nodejs npm
# Codex CLI is installed from the official npm package. Authentication remains interactive.
sudo npm install -g @openai/codex
mkdir -p "$HOME/retrofps-workspace" "$HOME/retrofps-inbox" "$HOME/retrofps-outbox"
chmod 700 "$HOME/retrofps-workspace" "$HOME/retrofps-inbox" "$HOME/retrofps-outbox"
echo 'Guest tools installed. Next: codex login (interactive).'
echo 'SSH server installed but no host port forwarding or password remote login enabled by this script.'
