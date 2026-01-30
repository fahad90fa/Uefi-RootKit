#!/bin/bash
# Quick operator creation script

cd "$(dirname "$0")/backend"

if [ ! -d "venv" ]; then
    echo "[!] Virtual environment not found. Run ./run.sh web-dev first."
    exit 1
fi

source venv/bin/activate
FLASK_APP=app.py python3 -m flask create-operator
deactivate
