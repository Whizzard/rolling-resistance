#!/bin/sh
# Puts the upload API on machineum.com (2026-11-30): the sources it needs in the repo layout
# under /opt/vmrr (build_run.sh, report_pdf with the firmware's layout code, the API), builds
# report_pdf there, installs and restarts the systemd service. nginx forwards /api/ to it
# (hosts repo, sites/vmrr.de/vmrr-de.conf).
#
#   tools/vmrr_api/deploy.sh            code only
#   TOKEN=<secret> tools/vmrr_api/deploy.sh   also writes /etc/vmrr-api.token (= UPLOAD_TOKEN in secrets.h)
#   PARTS=<profiles.tsv> tools/vmrr_api/deploy.sh   seeds the parts list (once, 2026-12-13: the stand's flash copy);
#                                                  an existing /var/lib/vmrr/parts.tsv is never overwritten
set -eu
HOST=${HOST:-root@machineum.com}
cd "$(dirname "$0")/../.."
rsync -a --delete -R tools/build_run.sh tools/report_pdf/build.sh tools/report_pdf/report_pdf.cpp \
  tools/vmrr_api/vmrr_api.py tools/vmrr_api/auth.py tools/vmrr_api/parts.py tools/vmrr_api/calc_cli.cpp tools/vmrr_api/vmrr-api.service firmware/src/calc firmware/src/config.h firmware/src/secrets.example.h firmware/lib/qrcodegen/src "$HOST:/opt/vmrr/"
if [ -n "${PARTS:-}" ]; then
  ssh "$HOST" 'mkdir -p /var/lib/vmrr; test ! -e /var/lib/vmrr/parts.tsv' && scp -q "$PARTS" "$HOST:/var/lib/vmrr/parts.tsv"
fi
if [ -n "${TOKEN:-}" ]; then
  printf '%s\n' "$TOKEN" | ssh "$HOST" 'umask 077; cat > /etc/vmrr-api.token'
fi
ssh "$HOST" 'set -e
  /opt/vmrr/tools/report_pdf/build.sh
  c++ -std=c++17 -O2 -I/opt/vmrr/firmware/src /opt/vmrr/tools/vmrr_api/calc_cli.cpp -o /opt/vmrr/tools/vmrr_api/calc_cli
  mkdir -p /var/lib/vmrr /var/www/vmrr-pending
  mkdir -p /var/www/vmrr-inbox
  cp /opt/vmrr/tools/vmrr_api/vmrr-api.service /etc/systemd/system/
  systemctl daemon-reload
  systemctl enable vmrr-api >/dev/null 2>&1
  systemctl restart vmrr-api
  sleep 1; systemctl is-active vmrr-api'
