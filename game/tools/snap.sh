#!/bin/zsh
# Frozen build for playtests on port 5410, so that edits do not reload the page mid-run.
set -e; cd "$(dirname "$0")/.."; npx vite build --outDir work/dist --emptyOutDir --logLevel warn; if ! curl -s -o /dev/null http://127.0.0.1:5410/; then (nohup npx vite preview --outDir work/dist --port 5410 --strictPort > work/preview.log 2>&1 &); sleep 2; fi; curl -s -o /dev/null -w "%{http_code}\n" http://127.0.0.1:5410/; du -sh work/dist
