#include "refruns.h"

#include "calc/json.h"
#include "config.h"
#include "storage.h"

namespace refruns {

namespace {
// One line of a text file into b (without line end); false at the end of the file.
bool readLine(File& in, char* b, size_t n) {
  if (!in.available()) return false;
  in.setTimeout(0);   // a file has no data to wait for; at its end read() stays -1
  const size_t k = in.readBytesUntil('\n', b, n - 1);
  b[k] = '\0';
  if (k == n - 1) while (in.available() && in.read() != '\n') {}   // overlong line: rest dropped
  return true;
}
}  // namespace

void buildIfMissing(fs::FS& f) {
  if (f.exists(REFRUN_FILE)) return;
  File out = f.open(REFRUN_FILE, "w");
  if (!out) return;
  out.println(calc::refruns::HEADER);
  File root = f.open(storage::ROOT_DIR);
  int n = 0;
  for (File d = root ? root.openNextFile() : File(); d; d = root.openNextFile()) {
    if (!d.isDirectory()) continue;
    char p[128]; snprintf(p, sizeof(p), "%s/%s/protocol.md", storage::ROOT_DIR, d.name());
    d.close();
    File in = f.open(p, "r");
    if (!in) continue;
    calc::refruns::ProtoParser pp; char b[512];
    while (!pp.done && readLine(in, b, sizeof(b))) pp.feed(b);
    in.close();
    if (!pp.r.id[0]) continue;
    char l[256]; calc::refruns::line(pp.r, l, sizeof(l)); out.println(l); n++;
  }
  out.close();
  Serial.printf("# Reference runs: %s built from %d protocols\n", REFRUN_FILE, n);
}

void append(fs::FS& f, const calc::refruns::Run& r) {
  const bool fresh = !f.exists(REFRUN_FILE);
  File out = f.open(REFRUN_FILE, "a");
  if (!out) return;
  if (fresh) out.println(calc::refruns::HEADER);
  char l[256]; calc::refruns::line(r, l, sizeof(l)); out.println(l);
  out.close();
}

void json(fs::FS& f, char* buf, size_t n, const char* tire, const char* etrto, float bar, float kmh, const char* exclude) {
  // The newest REFRUN_MAX matches: the index is in run order, so keep a ring of the last ones.
  static calc::refruns::Run hit[REFRUN_MAX];
  int cnt = 0;
  File in = f.open(REFRUN_FILE, "r");
  char b[256]; calc::refruns::Run r;
  while (in && readLine(in, b, sizeof(b)))
    if (calc::refruns::parse(b, r) && strcmp(r.id, exclude) && calc::refruns::matches(r, tire, etrto, bar, REFRUN_BAR_TOL, kmh, RUN_REF_MATCH_KMH, WARMUP_KMH)) hit[cnt++ % REFRUN_MAX] = r;
  if (in) in.close();
  size_t k = snprintf(buf, n, "{\"r\":[");
  const int m = cnt < REFRUN_MAX ? cnt : REFRUN_MAX;
  for (int i = 0; i < m && k < n; i++) {
    const calc::refruns::Run& h = hit[(cnt - 1 - i) % REFRUN_MAX];
    char s[48], d[64]; calc::jsonStr(s, sizeof(s), h.start); calc::jsonStr(d, sizeof(d), h.drum);
    k += snprintf(buf + k, n - k, "%s[%s,%s,%.2f,%.1f]", i ? "," : "", s, d, h.bar, h.w);
  }
  if (k < n) snprintf(buf + k, n - k, "]}");
}

}  // namespace refruns
