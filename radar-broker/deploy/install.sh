#!/usr/bin/env bash
set -euo pipefail
export PATH=/opt/node-v24.21.0-linux-x64/bin:$PATH
APP=/www/wwwroot/titan-radar
UNIT=/etc/systemd/system/titan-radar.service
SITE=/www/server/panel/vhost/nginx/titan-radar.conf
STAGE=/www/wwwroot/titan-radar-staging

# First-install only: refuse to overwrite existing deployments/configurations.
test ! -e "$APP"
test ! -e "$UNIT"
test ! -e "$SITE"
test -x /opt/node-v24.21.0-linux-x64/bin/node
mkdir "$APP"
tar -xzf "$STAGE/titan-radar-20261011.tar.gz" -C "$APP"
cd "$APP"
sha256sum -c SHA256SUMS
npm ci --omit=dev --ignore-scripts --no-audit --no-fund --fetch-retries=1 --fetch-timeout=30000
npm test
install -m 0644 deploy/titan-radar.service "$UNIT"
systemd-analyze verify "$UNIT"
systemctl daemon-reload
systemctl enable --now titan-radar.service
for attempt in {1..10}; do
    if curl -fsS http://127.0.0.1:3000/healthz; then break; fi
    sleep 1
done
curl -fsS http://127.0.0.1:3000/healthz
install -m 0644 deploy/titan-radar.nginx.conf "$SITE"
if ! nginx -t; then
    mv "$SITE" "$STAGE/titan-radar.nginx.failed"
    exit 1
fi
nginx -s reload
systemctl is-active titan-radar.service
systemctl is-enabled titan-radar.service
# Nginx reload is asynchronous: old workers may answer the first request.
for attempt in {1..10}; do
    if curl -fsS -H 'Host: 127.0.0.1' http://127.0.0.1/healthz; then break; fi
    sleep 1
done
curl -fsS -H 'Host: 127.0.0.1' http://127.0.0.1/healthz
echo RADAR_DEPLOY_OK
