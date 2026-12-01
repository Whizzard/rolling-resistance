#!/bin/sh
# Puts the access statistics of vmrr.de on machineum.com (2026-12-01): vmrr_stats.py under
# /opt/vmrr, hourly timer, logrotate for nginx's vmrr.de log (the log itself is configured in the
# hosts repo, sites/vmrr.de/vmrr-de.conf). Reports at https://vmrr.de/admin/stats (vmrr-api).
#
#   tools/vmrr_monitor/deploy.sh                                    code only
#   SMTP_USER=<mailbox> SMTP_PASS=<secret> tools/vmrr_monitor/deploy.sh   also writes /etc/msmtprc
#   BACKFILL=1 tools/vmrr_monitor/deploy.sh                         once: days before the own log
set -eu
HOST=${HOST:-root@machineum.com}
cd "$(dirname "$0")/../.."
rsync -a -R tools/vmrr_monitor/vmrr_stats.py tools/vmrr_monitor/vmrr-stats.service \
  tools/vmrr_monitor/vmrr-stats.timer tools/vmrr_monitor/vmrr-nginx.logrotate "$HOST:/opt/vmrr/"
if [ -n "${SMTP_PASS:-}" ]; then
  : "${SMTP_USER:?SMTP_USER=<mailbox at IONOS> too}"
  printf 'defaults\nauth on\ntls on\ntls_trust_file /etc/pki/tls/certs/ca-bundle.crt\nlogfile /var/log/msmtp.log\n\naccount vmrr\nhost smtp.ionos.de\nport 587\nfrom %s\nuser %s\npassword "%s"\n' \
    "$SMTP_USER" "$SMTP_USER" "$SMTP_PASS" | ssh "$HOST" 'umask 077; cat > /etc/msmtprc'
fi
ssh "$HOST" 'set -e
  rpm -q goaccess msmtp >/dev/null || dnf -y install goaccess msmtp
  cp /opt/vmrr/tools/vmrr_monitor/vmrr-nginx.logrotate /etc/logrotate.d/vmrr-nginx
  cp /opt/vmrr/tools/vmrr_monitor/vmrr-stats.service /opt/vmrr/tools/vmrr_monitor/vmrr-stats.timer /etc/systemd/system/
  systemctl daemon-reload
  systemctl enable --now vmrr-stats.timer >/dev/null 2>&1'
[ "${BACKFILL:-0}" = 1 ] && ssh "$HOST" 'python3 /opt/vmrr/tools/vmrr_monitor/vmrr_stats.py backfill'
ssh "$HOST" 'systemctl start vmrr-stats && systemctl is-active vmrr-stats.timer'
