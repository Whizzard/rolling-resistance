// Host tests of the calculation cores in src/calc/ -- run on the COMPUTER (pio test -e native).
//
// The expected values are computed by hand or independently, not with the
// formula under test: the fit gets an exact line, the spin-down a curve integrated
// with known A1/B1/J, the time known calendar dates.
#include <unity.h>
#include "../../src/calc/missedmark.h"

#include <cmath>
#include <cstring>

#include <cstdio>

#include "calc/reststill.h"
#include "calc/runid.h"
#include "calc/airspybook.h"
#include "calc/crc32.h"
#include "calc/json.h"
#include "calc/zip.h"
#include "calc/rawlog.h"
#include "calc/linfit.h"
#include "calc/loss.h"
#include "calc/warmup.h"
#include "calc/spindown.h"
#include "calc/timefmt.h"
#include "calc/settle.h"
#include "calc/bifilar.h"
#include "calc/wheelmodel.h"
#include "calc/tirewatch.h"
#include "calc/drift.h"
#include "calc/runtime.h"
#include "calc/report_pdf.h"
#include "calc/armcheck.h"
#include "calc/ratewatch.h"
#include "calc/markspeed.h"
#include "calc/coastfit.h"
#include "calc/markslearn.h"
#include "calc/tachoslip.h"
#include "calc/drumlearn.h"
#include "calc/lift.h"
#include "calc/pendulum.h"
#include "calc/armpend.h"
#include "calc/otaline.h"
#include "calc/lease.h"
#include "calc/start.h"
#include "calc/accel.h"
#include "calc/bleed.h"
#include "calc/refruns.h"
#include "calc/otapull.h"
#include "calc/runstats.h"
#include "calc/markcheck.h"
#include "calc/wheelj.h"
#include <string>
#include <vector>

void setUp() {}
void tearDown() {}

// ------------------------------------------------------------ LinFit
static void test_linfit_exact_line() {
  calc::LinFit f;
  for (int x = 0; x < 10; x++) f.add(x, 2.0 + 3.0 * x);
  float a, b;
  TEST_ASSERT_TRUE(f.solve(a, b));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, b);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 2.0f, a);
}
static void test_linfit_too_few_points() {
  calc::LinFit f; f.add(0, 1); f.add(1, 2);
  float a, b;
  TEST_ASSERT_FALSE(f.solve(a, b));                 // three points required
  TEST_ASSERT_FLOAT_WITHIN(1e-9f, 1.0f, static_cast<float>(f.slope(2)));   // allowed with two
}
static void test_linfit_degenerate_x() {
  calc::LinFit f;
  for (int i = 0; i < 5; i++) f.add(4.0, i);        // all x equal: no slope can be determined
  TEST_ASSERT_TRUE(std::isnan(f.slope()));
  float a, b;
  TEST_ASSERT_FALSE(f.solve(a, b));
}
static void test_linfit_min_den_guard() {
  calc::LinFit f;                                   // t over only 0.1 s: variance T^2/12 = 0.00083 n^2
  for (int i = 0; i < 20; i++) f.add(i * 0.005, 10.0 + i);
  TEST_ASSERT_TRUE(std::isnan(f.slope(10, 0.02 * 20 * 20)));   // the limit from state.cpp applies
  TEST_ASSERT_FALSE(std::isnan(f.slope(10, 0.0)));
}
// The calibration fit (calib.cpp evaluate, LinFit since 2026-12-06): counts = a + b F over a zero
// and loads; the same sums as the old inline code, so the factor is unchanged. All readings at one
// mass give no slope under CAL_FIT_MIN_DEN_N2.
static void test_linfit_calibration() {
  const float kg[] = {0.0f, 0.2f, 0.5f, 1.0f, 2.0f, 0.0f};
  const double a = 12345.0, b = 52000.0;           // counts at zero, counts per N
  calc::LinFit f;
  for (float m : kg) { const double F = m * 9.80665; f.add(F, a + b * F); }
  const double bb = f.slope(2, CAL_FIT_MIN_DEN_N2);
  TEST_ASSERT_FLOAT_WITHIN(1e-3, b, bb);
  TEST_ASSERT_FLOAT_WITHIN(1e-2, a, f.intercept(static_cast<float>(bb)));
  calc::LinFit same;
  for (int i = 0; i < 4; i++) same.add(1.0 * 9.80665, a + i);
  TEST_ASSERT_TRUE(std::isnan(same.slope(2, CAL_FIT_MIN_DEN_N2)));
}

// ------------------------------------------------------------ Scatter
static void test_sd_from_sums() {
  // 1, 2, 3, 4: mean 2.5, sample variance 5/3
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, std::sqrt(5.0f / 3.0f), calc::sdFromSums(10.0, 30.0, 4));
  TEST_ASSERT_TRUE(std::isnan(calc::sdFromSums(5.0, 25.0, 1)));
  TEST_ASSERT_FLOAT_WITHIN(1e-9f, 0.0f, calc::sdFromSums(6.0, 12.0, 3));   // three times 2: scatter 0
}

// ------------------------------------------------------------ Loss model
static void test_loss_idle_only() {
  // A0 + B0 w^2 at w = 10: 0.1 + 0.001 * 100 = 0.2
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.2f, calc::lossNm(10.0f, 0.45f, 0.1f, 0.001f, true, 1, 1, false, NAN));
  TEST_ASSERT_FLOAT_WITHIN(1e-9f, 0.0f, calc::lossNm(10.0f, 0.45f, 0.1f, 0.001f, false, 1, 1, false, NAN));
}
static void test_loss_wheel_via_power_balance() {
  // Independent: wheel loss as power at the wheel, divided by omega of the drum.
  const float w = 12.0f, rDrum = 0.45f, uWheel = 1.54f, a1 = 0.012f, b1 = 7.1e-5f;
  const float rWheel = uWheel / (2.0f * static_cast<float>(M_PI));
  const float wWheel = w * rDrum / rWheel;                        // same surface speed
  const float pWheel = (a1 + b1 * wWheel * wWheel) * wWheel;      // W
  const float expected = pWheel / w;                               // Nm at the drum shaft
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected, calc::lossNm(w, rDrum, 0, 0, false, a1, b1, true, uWheel));
}
static void test_loss_wheel_needs_circumference() {
  TEST_ASSERT_FLOAT_WITHIN(1e-9f, 0.0f, calc::lossNm(12.0f, 0.45f, 0, 0, false, 0.01f, 1e-5f, true, NAN));
  TEST_ASSERT_FLOAT_WITHIN(1e-9f, 0.0f, calc::lossNm(12.0f, 0.45f, 0, 0, false, 0.01f, 1e-5f, true, 0.0f));
}

// ------------------------------------------------------------ Spin-down fit
static void test_spindown_recovers_a1_b1() {
  // dw/dt = -(A + B w^2)/J, Euler with a small step; samples as at the wheel: one per revolution.
  const double A = 0.012, B = 7.1e-5, J = 0.11;
  double w = 49.0, t = 0.0, I = 0.0;
  calc::SpindownSums s;
  double nextSample = 0.0;
  while (w > 5.0) {
    if (t >= nextSample) { s.add(t, I, w); nextSample += 2.0 * M_PI / w; }
    const double dt = 1e-4;
    I += w * w * dt;
    w -= (A + B * w * w) / J * dt;
    t += dt;
  }
  float a1, b1, resid; double w0;
  TEST_ASSERT_TRUE(s.solve(J, a1, b1, w0, resid));
  TEST_ASSERT_FLOAT_WITHIN(0.01f * A, A, a1);     // 1 %
  TEST_ASSERT_FLOAT_WITHIN(0.01f * B, B, b1);
  TEST_ASSERT_FLOAT_WITHIN(0.05, 49.0, w0);
  TEST_ASSERT_TRUE(resid < 0.01f);
}
static void test_spindown_negative_a_constrained() {
  // A loss rising faster than w^2 (here w^3) makes the free A + B w^2 fit put A < 0;
  // solvePositive must refit with A = 0 and keep B positive.
  const double J = 0.0697;
  double w = 38.0, t = 0.0, I = 0.0;
  calc::SpindownSums s;
  double nextSample = 0.0;
  while (w > 6.0) {
    if (t >= nextSample) { s.add(t, I, w); nextSample += 2.0 * M_PI / w; }
    const double dt = 1e-4;
    I += w * w * dt;
    w -= (1.5e-6 * w * w * w) / J * dt;
    t += dt;
  }
  float a1, b1, resid; double w0; int forced;
  TEST_ASSERT_TRUE(s.solve(J, a1, b1, w0, resid));
  TEST_ASSERT_TRUE(a1 < 0.0f);                       // the free fit is unphysical
  TEST_ASSERT_TRUE(s.solvePositive(J, a1, b1, w0, resid, forced));
  TEST_ASSERT_EQUAL_INT(1, forced);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, a1);
  TEST_ASSERT_TRUE(b1 > 0.0f);
  // Only a safety net: the B-only model is coarse for such a curve (here 0.024 against
  // 0.054 Nm at 33 rad/s), but physical and of the right order.
  TEST_ASSERT_TRUE(b1 * 33.0f * 33.0f > 0.3f * 0.054f && b1 * 33.0f * 33.0f < 3.0f * 0.054f);
}
static void test_spindown_singular() {
  calc::SpindownSums s;
  for (int i = 0; i < 6; i++) s.add(1.0, 2.0, 3.0);   // the same point six times
  float a1, b1, resid; double w0;
  TEST_ASSERT_FALSE(s.solve(0.1, a1, b1, w0, resid));
  calc::SpindownSums e;
  e.add(0, 0, 10); e.add(1, 100, 9);
  TEST_ASSERT_FALSE(e.solve(0.1, a1, b1, w0, resid));  // two points, three unknowns
}

// ------------------------------------------------------------ Time, JSON
static void test_fmt_time() {
  char b[32];
  calc::fmtTime(0, b, sizeof(b), true);
  TEST_ASSERT_EQUAL_STRING("\xe2\x80\x94", b);
  calc::fmtTime(951868800u, b, sizeof(b), true);   // 2000-03-01 00:00 UTC
  TEST_ASSERT_EQUAL_STRING("2000-03-01 00:00", b);
  calc::fmtTime(1709210040u, b, sizeof(b), true);   // leap day
  TEST_ASSERT_EQUAL_STRING("2024-02-29 12:34", b);
  calc::fmtTime(1795615380u, b, sizeof(b), false);  // file name form
  TEST_ASSERT_EQUAL_STRING("2026-11-25-1403", b);
}
static void test_json_str_escapes() {
  char b[32];
  const size_t n = calc::jsonStr(b, sizeof(b), "a\"b\\c\nd");
  TEST_ASSERT_EQUAL_STRING("\"a\\\"b\\\\c d\"", b);
  TEST_ASSERT_EQUAL_UINT(std::strlen(b), n);
}
static void test_json_str_truncates_safely() {
  char b[6];
  calc::jsonStr(b, sizeof(b), "abcdefgh");
  TEST_ASSERT_TRUE(std::strlen(b) < sizeof(b));   // always null-terminated, never overflowed
  TEST_ASSERT_EQUAL_CHAR('"', b[0]);
}

// ------------------------------------------------------------ CRC-32, ZIP
static void test_crc32_catalog_value() {
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926u, calc::crc32(0, reinterpret_cast<const uint8_t*>("123456789"), 9));
  // the same in two pieces
  uint32_t c = calc::crc32(0, reinterpret_cast<const uint8_t*>("1234"), 4);
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926u, calc::crc32(c, reinterpret_cast<const uint8_t*>("56789"), 5));
  TEST_ASSERT_EQUAL_HEX32(0u, calc::crc32(0, nullptr, 0));
}
static void test_zip_stored_archive() {
  // One file "a.txt" with "hello": 30+5 + 5 + 46+5 + 22 = 113 bytes, signatures in place.
  const char* data = "hello";
  const uint32_t crc = calc::crc32(0, reinterpret_cast<const uint8_t*>(data), 5);
  uint8_t z[256]; size_t p = 0;
  p += calc::zipLocalHeader(z + p, "a.txt", crc, 5);
  std::memcpy(z + p, data, 5); p += 5;
  const uint32_t cd = p;
  p += calc::zipCentralHeader(z + p, "a.txt", crc, 5, 0);
  p += calc::zipEndRecord(z + p, 1, p - cd, cd);
  const uint32_t sizes[] = {5}; const size_t nl[] = {5};
  TEST_ASSERT_EQUAL_UINT32(113u, calc::zipArchiveSize(sizes, nl, 1));
  TEST_ASSERT_EQUAL_UINT(113u, p);
  TEST_ASSERT_EQUAL_HEX8(0x50, z[0]); TEST_ASSERT_EQUAL_HEX8(0x4b, z[1]); TEST_ASSERT_EQUAL_HEX8(0x03, z[2]); TEST_ASSERT_EQUAL_HEX8(0x04, z[3]);
  TEST_ASSERT_EQUAL_HEX8(0x01, z[cd + 2]); TEST_ASSERT_EQUAL_HEX8(0x02, z[cd + 3]);
  TEST_ASSERT_EQUAL_HEX8(0x05, z[p - 22 + 2]); TEST_ASSERT_EQUAL_HEX8(0x06, z[p - 22 + 3]);
  TEST_ASSERT_EQUAL_MEMORY("hello", z + 35, 5);
  // for checking with a real unzipper (python3 -m zipfile -t /tmp/rr_test.zip)
  if (FILE* f = std::fopen("/tmp/rr_test.zip", "wb")) { std::fwrite(z, 1, p, f); std::fclose(f); }
}

// ------------------------------------------------------------ Raw data (raw_*.csv)
// Times deliberately out of order (an edge arrives after the controller packet) and across
// the overflow of micros(); the expected lines are written by hand. The stream also goes to
// /tmp/rr_test_raw.csv for tools/rawlog.py and python3 csv.
static void test_rawcsv_records() {
  using namespace calc::rawcsv;
  char b[2048]; size_t n = 0;
  Encoder e;
  const uint32_t t0 = 0xFFFFFF00u;                      // 256 µs before the overflow
  e.begin(t0);
  size_t len[10]; int k = 0;
  len[k] = e.sync(b + n, sizeof(b) - n, t0, 1764000000u); n += len[k++];
  len[k] = e.vesc(b + n, sizeof(b) - n, t0 + 1000, -12345, 678, -250, 1234, -56, 361, 254, -15, 0, 2); n += len[k++];
  len[k] = e.edge(b + n, sizeof(b) - n, t0 + 400, 0x80 | 0);   // older than the line before
  n += len[k++];
  len[k] = e.edge(b + n, sizeof(b) - n, t0 + 1500, 2); n += len[k++];   // motor Hall
  len[k] = e.hx711(b + n, sizeof(b) - n, t0 + 2000, -8388608); n += len[k++];   // smallest 24-bit value
  len[k] = e.ctrl(b + n, sizeof(b) - n, t0 + 2000, 1550, -123, 1, 4); n += len[k++];
  len[k] = e.tire(b + n, sizeof(b) - n, t0 + 70000000u, 4250, -35, 87); n += len[k++];   // 70 s later
  len[k] = e.tire(b + n, sizeof(b) - n, t0 + 70000000u, 0xFFFF, INT16_MIN, 0xFF); n += len[k++];
  len[k] = e.note(b + n, sizeof(b) - n, t0 + 70000001u, "a\"b\\c, d\ne"); n += len[k++];
  len[k] = e.gap(b + n, sizeof(b) - n, t0 + 70000002u, 99); n += len[k++];
  b[n] = '\0';
  const char* expLines =
    "S,0,1764000000,4294967040\n"
    "M,1000,-12345,678,-0.250,12.34,-0.56,36.1,25.4,-1.5,0,2\n"
    "D,400,1\n"
    "H,1500,0\n"
    "T,2000,-8388608\n"
    "C,2000,15.50,-0.0123,1,4\n"
    "P,70000000,4.250,-3.5,87\n"
    "P,70000000,,,\n"
    "N,70000001,\"a\"\"b\\c, d e\"\n"
    "G,70000002,99\n";
  TEST_ASSERT_EQUAL_STRING(expLines, b);

  // split into the per-type CSVs
  const char* expCsv[] = {
    "0,sync,1764000000\n",
    "1000,-12345,678,-0.250,12.34,-0.56,36.1,25.4,-1.5,0,2\n",
    "400,drum,1\n",
    "1500,motor,0\n",
    "2000,-8388608\n",
    "2000,15.50,-0.0123,1,4\n",
    "70000000,4.250,-3.5,87\n",
    "70000000,,,\n",
    "70000001,note,\"a\"\"b\\c, d e\"\n",
    "70000002,gap,99\n"};
  const Kind expK[] = {K_SYNC, K_VESC, K_DRUM, K_MOTOR, K_HX, K_CTRL, K_TIRE, K_TIRE, K_NOTE, K_GAP};
  Summary sm; size_t off = 0; char line[200];
  for (int i = 0; i < 10; i++) {
    Rec r;
    TEST_ASSERT_TRUE(parseLine(b + off, len[i], r));
    TEST_ASSERT_EQUAL_UINT8(expK[i], r.kind);
    TEST_ASSERT_TRUE(csvLine(line, sizeof(line), r) > 0);
    TEST_ASSERT_EQUAL_STRING(expCsv[i], line);
    sm.add(r, len[i]);
    off += len[i];
  }
  TEST_ASSERT_EQUAL_UINT(n, off);
  { Rec r; size_t o8 = 0; for (int i = 0; i < 8; i++) o8 += len[i];
    TEST_ASSERT_TRUE(parseLine(b + o8, len[8], r)); TEST_ASSERT_EQUAL_UINT8(K_NOTE, r.kind);
    char t[40]; unquote(t, sizeof(t), r.body, r.bodyLen); TEST_ASSERT_EQUAL_STRING("a\"b\\c, d e", t); }
  TEST_ASSERT_EQUAL_UINT32(1, sm.n[K_DRUM]); TEST_ASSERT_EQUAL_UINT32(1, sm.n[K_MOTOR]); TEST_ASSERT_EQUAL_UINT32(2, sm.n[K_TIRE]);
  TEST_ASSERT_EQUAL_UINT32(1, sm.edges[2]); TEST_ASSERT_EQUAL_UINT32(0, sm.rejected[2]);
  TEST_ASSERT_EQUAL_INT64(0, sm.t0); TEST_ASSERT_EQUAL_INT64(70000002, sm.t1);
  TEST_ASSERT_EQUAL_UINT32(1, sm.edges[0]); TEST_ASSERT_EQUAL_UINT32(1, sm.rejected[0]);
  TEST_ASSERT_EQUAL_UINT64(99, sm.gapBytes);
  TEST_ASSERT_EQUAL_UINT32(1764000000u, sm.unixStart);
  uint64_t tot = 0; for (int i = 0; i < K_N; i++) tot += sm.bytes[i];
  TEST_ASSERT_EQUAL_UINT64(n, tot);

  char h[160];
  TEST_ASSERT_TRUE(csvHeader(h, sizeof(h), K_VESC) > 0);
  TEST_ASSERT_EQUAL_STRING("t_us,erpm,tacho,duty,i_motor_A,i_in_A,v_in_V,t_fet_C,t_motor_C,fault,status\n", h);
  csvHeader(h, sizeof(h), K_NOTE); TEST_ASSERT_EQUAL_STRING("t_us,event,value\n", h);
  csvHeader(h, sizeof(h), K_DRUM); TEST_ASSERT_EQUAL_STRING("t_us,channel,echo\n", h);
  TEST_ASSERT_TRUE(csvBelongs(K_DRUM, K_WHEEL)); TEST_ASSERT_FALSE(csvBelongs(K_DRUM, K_HX));

  // cut off and foreign lines are not records
  Rec r;
  TEST_ASSERT_FALSE(parseLine(b + len[0], 30, r));                       // vesc with 5 of 10 fields
  TEST_ASSERT_FALSE(parseLine("N,5,\"open", 9, r));                     // quote never closed
  TEST_ASSERT_FALSE(parseLine("T,5", 3, r));                             // no field
  TEST_ASSERT_FALSE(parseLine("D,5,mark,0", 10, r));                     // edge with a channel column
  TEST_ASSERT_FALSE(parseLine("L,5,1", 5, r));                           // reserved, not written yet
  TEST_ASSERT_FALSE(parseLine("bogus,5,1", 9, r));
  TEST_ASSERT_FALSE(parseLine("kind,plateau,v_kmh", 18, r));            // points.csv header
  TEST_ASSERT_FALSE(parseLine("measure,1,28.80", 15, r));
  // a line that does not fit is refused, not written half
  char small[20];
  TEST_ASSERT_EQUAL_UINT(0, e.vesc(small, sizeof(small), t0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0));
  TEST_ASSERT_EQUAL_UINT(0, e.edge(small, sizeof(small), t0, 5));        // unknown channel: not written
  {  // drum edge withdrawn as crosstalk from the wheel Hall (bit 6, 2026-12-08)
    char x[32]; const size_t m = e.edge(x, sizeof(x), t0 + 70000003u, 0x40 | 0); x[m] = '\0';
    TEST_ASSERT_EQUAL_STRING("D,70000003,2\n", x);
  }
  // a long note is cut, but stays a valid record
  { char big[400]; std::memset(big, '"', 300); big[300] = '\0';
    char o[REC_MAX]; const size_t m = e.note(o, sizeof(o), t0, big);
    TEST_ASSERT_TRUE(m > 0 && m < sizeof(o)); TEST_ASSERT_EQUAL_CHAR('\n', o[m - 1]);
    TEST_ASSERT_TRUE(parseLine(o, m, r)); }
  if (FILE* f = std::fopen("/tmp/rr_test_raw.csv", "wb")) { std::fwrite(b, 1, n, f); std::fclose(f); }
}

// Metadata JSON with NaN as null and an escaped stand revision, and the legend; written to
// /tmp/rr_test_raw.json and .md and checked with python3 json there.
static void test_rawcsv_meta() {
  using namespace calc::rawcsv;
  static const char* const ph[] = {"IDLE", "TARE"};
  HeaderInfo h;
  h.csvFile = "rr_test_raw.csv"; h.legendFile = "rr_test_raw.md";
  h.firmware = "Nov 27 2026 10:00:00"; h.commit = "abc1234"; h.standRev = "rev \"B\"\\2\nnew cell";
  h.startLocal = "2026-11-27 10:00:00"; h.unixStartLocal = 1795773600u; h.runId = "";
  h.marksPerRev = 8; h.wheelMarksPerRev = 1; h.motorPolePairs = 15;
  h.drumCircM = 0.4523f; h.torqueArmM = 0.1f; h.wheelCircM = NAN;
  h.directionSign = -1; h.vescPollMs = 200; h.hx711RateSps = 80; h.hx711GainPulses = 1; h.syncMs = 1000;
  h.loadcellCapacityN = 49.03f; h.loadEmptyKg = 1.0f; h.loadWeightKg = 2.0f; h.loadArmM = 0.3f;
  h.nPerCount = NAN; h.tareOffset = -81234; h.validity = -1; h.validityWhy = "not calibrated: Setup \xE2\x86\x92 Calibrate";
  h.cal.present = true; h.cal.ver = 1; h.cal.npc = 1.2345e-5f; h.cal.linPctFS = NAN; h.cal.method = "single point (k)";
  h.phases = ph; h.phaseN = 2;
  static char b[HEADER_MAX];
  const size_t n = header(b, sizeof(b), h);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_NULL(std::strstr(b, "nan"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"stand_rev\": \"rev \\\"B\\\"\\\\2 new cell\""));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"run_id\": null"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"loadcell_n_per_count\":null"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"wheel_circumference_m\":null"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"drum_circumference_m\":0.4523,"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"npc\":1.2345e-05,"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"T\":[[\"t_us\",\"us\"],[\"raw_counts\",\"HX711 counts\"]]"));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"D\":{\"name\":\"drum\","));
  TEST_ASSERT_NOT_NULL(std::strstr(b, "\"L\":{\"name\":\"axle_load\""));
  // the storage task's way: file keys + "," + header without its "{" gives the same text
  { HeaderInfo h2 = h; h2.csvFile = nullptr; static char c[HEADER_MAX]; const size_t cn = header(c, sizeof(c), h2);
    char fk[160]; const size_t fn = headerFiles(fk, sizeof(fk), "rr_test_raw.csv", "rr_test_raw.md");
    TEST_ASSERT_TRUE(cn > 0 && fn > 0);
    static char j[HEADER_MAX + 200]; std::snprintf(j, sizeof(j), "%s,%s", fk, c + 1);
    TEST_ASSERT_EQUAL_STRING(b, j); }
  char small[200]; TEST_ASSERT_EQUAL_UINT(0, header(small, sizeof(small), h));   // too small: refused
  static char md[LEGEND_MAX];
  const size_t mn = legend(md, sizeof(md), "rr_test_raw", "Recorded by the guided run `2026-11-27-100000`.");
  TEST_ASSERT_TRUE(mn > 0);
  TEST_ASSERT_NOT_NULL(std::strstr(md, "| `M` | erpm (1/min electrical), tacho (steps), duty (0..1),"));
  TEST_ASSERT_NOT_NULL(std::strstr(md, "| `L` | | axle load cells"));
  TEST_ASSERT_NOT_NULL(std::strstr(md, "grep '^T,' rr_test_raw.csv"));
  if (FILE* f = std::fopen("/tmp/rr_test_raw.json", "wb")) { std::fwrite(b, 1, n, f); std::fclose(f); }
  if (FILE* f = std::fopen("/tmp/rr_test_raw.md", "wb")) { std::fwrite(md, 1, mn, f); std::fclose(f); }
  std::printf("json %u B, md %u B\n", static_cast<unsigned>(n), static_cast<unsigned>(mn));
}

// Streamed entry (data descriptor): written to /tmp and checked there by
// python3 -m zipfile -t, like the non-streamed one above.
static void test_zip_streamed_entry() {
  uint8_t z[256]; size_t p = 0;
  p += calc::zipLocalHeaderStreamed(z + p, "b.csv");
  TEST_ASSERT_EQUAL_HEX8(0x08, z[6]);
  std::memcpy(z + p, "x,y\n", 4); p += 4;
  const uint32_t crc = calc::crc32(0, reinterpret_cast<const uint8_t*>("x,y\n"), 4);
  p += calc::zipDataDescriptor(z + p, crc, 4);
  const size_t cd = p;
  p += calc::zipCentralHeader(z + p, "b.csv", crc, 4, 0, 0, calc::ZIP_DOS_DATE_1980, calc::ZIP_FLAG_DESCRIPTOR);
  p += calc::zipEndRecord(z + p, 1, p - cd, cd);
  TEST_ASSERT_EQUAL_UINT(30u + 5 + 4 + 16 + 46 + 5 + 22, p);
  if (FILE* f = std::fopen("/tmp/rr_test_stream.zip", "wb")) { std::fwrite(z, 1, p, f); std::fclose(f); }
}

void test_warmup_settled() {
  // Minute values of M (Nm) from run 2026-11-26-1542: minutes 13-17 and 1-5.
  const float flat[5] = {0.3698f, 0.3618f, 0.3758f, 0.3649f, 0.3612f};
  const float rising[5] = {0.4285f, 0.3883f, 0.3834f, 0.3809f, 0.3680f};
  const float gap[5] = {0.37f, NAN, 0.37f, 0.37f, 0.37f};
  const float tFlat[5] = {21.0f, 21.1f, 21.1f, 21.2f, 21.3f};
  const float tWarming[5] = {20.0f, 21.0f, 22.0f, 23.0f, 24.0f};
  const float nanT[5] = {NAN, NAN, NAN, NAN, NAN};
  TEST_ASSERT_TRUE(calc::warmupSettled(flat, tFlat, 5, 0.025f, 0.2f));
  TEST_ASSERT_TRUE(calc::warmupSettled(flat, nanT, 5, 0.025f, 0.2f));     // no sensor: power alone
  TEST_ASSERT_FALSE(calc::warmupSettled(rising, tFlat, 5, 0.025f, 0.2f));  // 0.06 Nm spread
  TEST_ASSERT_FALSE(calc::warmupSettled(flat, tWarming, 5, 0.025f, 0.2f)); // tire still warming 1 K/min
  TEST_ASSERT_FALSE(calc::warmupSettled(gap, tFlat, 5, 0.025f, 0.2f));     // a missing minute
}

// Warm-up minute mean (calc/warmup.h WarmAvg): a sample without Crr (no wheel load) does not
// count as Crr 0 (review 2026-12-06); without finite torque or power it does not count at all.
void test_warmup_minute_mean() {
  calc::WarmAvg a;
  float m, p, c;
  TEST_ASSERT_FALSE(a.mean(m, p, c));
  a.add(1.0f, 10.0f, 0.004f); a.add(1.2f, 12.0f, NAN); a.add(NAN, 99.0f, 1.0f); a.add(5.0f, INFINITY, 1.0f);
  TEST_ASSERT_TRUE(a.mean(m, p, c));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.1f, m);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 11.0f, p);
  TEST_ASSERT_FLOAT_WITHIN(1e-7f, 0.004f, c);
  a.reset(); a.add(1.0f, 10.0f, NAN);
  TEST_ASSERT_TRUE(a.mean(m, p, c));
  TEST_ASSERT_TRUE(std::isnan(c));
}

// ---- Statistics of a run (calc/runstats.h, 2026-12-06): the u(Crr) budget, by hand.
// The same run as analysis/tests/test_crr.py: r 0.45 m, 400 N, two plateaus.
static const float RS_R = 0.45f, RS_LOAD = 400.0f;
static calc::Point rsPt(uint8_t pl, float v, float m, bool ok = true, uint32_t tMs = 0) {
  calc::Point p; p.plateau = pl; p.v = v; p.m = m; p.ok = ok; p.tMs = tMs; p.revs = 1; return p;
}
static float rsLoss(float kmh) {   // A0 + B0 w^2 + (A1 + B1 w_wheel^2) r_drum / r_wheel, written out
  const float w = kmh / 3.6f / RS_R, rw = 1.5f / (2.0f * PI_F), ww = w * RS_R / rw;
  return 0.05f + 0.0005f * w * w + (0.01f + 0.00005f * ww * ww) * RS_R / rw;
}
static calc::RunData rsRun(const calc::Point* meas, uint8_t n, const float* pl, uint8_t pn) {
  calc::RunData d;
  d.meas = {meas, n}; d.plateaus = pl; d.plateauN = pn; d.anchorKmh = 25.0f;
  d.rDrum = RS_R; d.loadN = RS_LOAD; d.a0 = 0.05f; d.b0 = 0.0005f;
  d.a1 = 0.01f; d.b1 = 0.00005f; d.wheelCircM = 1.5f; d.wheelUsed = true; d.jWheelMeasured = true;
  return d;
}
void test_anchor_for() {   // only selected speeds are driven (2026-12-08)
  const float a[] = {15, 28.8f, 40}, b[] = {65}, c[] = {15, 40, 60};
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 28.8f, calc::anchorFor(a, 3, 28.8f));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 65.0f, calc::anchorFor(b, 1, 28.8f));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 40.0f, calc::anchorFor(c, 3, 28.8f));
  TEST_ASSERT_TRUE(std::isnan(calc::anchorFor(a, 0, 28.8f)));
}
void test_runstats_plateau() {
  const float pl[2] = {20.0f, 30.0f};
  const calc::Point meas[7] = {rsPt(0, 20, 1.00f), rsPt(0, 20, 1.02f), rsPt(0, 20, 0.98f),
                               rsPt(1, 30, 1.5f), rsPt(1, 30, 1.5f), rsPt(1, 30, 1.5f), rsPt(1, 30, 9.99f, false)};
  calc::RunData d = rsRun(meas, 7, pl, 2);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, rsLoss(20.0f), calc::lossNm(d, 20.0f));
  uint8_t dof = 0;
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, std::sqrt(0.0008f / 4), calc::pooledSd(d, dof));
  TEST_ASSERT_EQUAL(4, dof);
  const calc::PlStat s0 = calc::plateauStat(d, calc::RUN_CFG, 0), s1 = calc::plateauStat(d, calc::RUN_CFG, 1);
  TEST_ASSERT_EQUAL(3, s0.n); TEST_ASSERT_EQUAL(3, s0.all); TEST_ASSERT_EQUAL(3, s1.n); TEST_ASSERT_EQUAL(4, s1.all);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, s0.m);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.02f, s0.sd);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, s1.sd);
  TEST_ASSERT_FLOAT_WITHIN(1e-8f, 1.0f / RS_R / RS_LOAD, s0.cRaw);
  TEST_ASSERT_FLOAT_WITHIN(1e-8f, (1.0f - rsLoss(20.0f)) / RS_R / RS_LOAD, s0.cCorr);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, std::sqrt(0.0008f / 4) / std::sqrt(3.0f), s0.uA);
  // No post-run: idle part = the criterion; budget = root sum of squares of the parts.
  const calc::RunCfg& c = calc::RUN_CFG;
  const float mR = 1.0f - rsLoss(20.0f), sq = s0.uA / mR, idle = c.driftLimitN * RS_R / mR;
  const float rel = std::sqrt(sq * sq + c.uK * c.uK + c.uArm * c.uArm + c.uN * c.uN + c.uP * c.uP + c.uBearing * c.uBearing
                              + idle * idle + c.uWheel * c.uWheel + c.uRemount * c.uRemount);
  TEST_ASSERT_FLOAT_WITHIN(1e-9f, s0.cCorr * rel, s0.u);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, idle, s0.uIdleRel);
  TEST_ASSERT_TRUE(s0.nuEff > 0);
  // Without references there is no drift factor.
  TEST_ASSERT_TRUE(std::isnan(s0.kDrift) && std::isnan(s0.cNorm));
  // Estimated J_wheel: the larger wheel part.
  d.jWheelMeasured = false;
  TEST_ASSERT_TRUE(calc::plateauStat(d, calc::RUN_CFG, 0).u > s0.u);
}
void test_runstats_drift() {
  const float pl[2] = {20.0f, 30.0f};
  const calc::Point meas[1] = {rsPt(0, 20, 1.0f)};
  const calc::Point pre[3] = {rsPt(0, 20, 0.30f), rsPt(0, 20, 0.32f), rsPt(1, 30, 0.40f)};
  const calc::Point post[2] = {rsPt(0, 20, 0.33f), rsPt(1, 30, 0.40f)};
  calc::RunData d = rsRun(meas, 1, pl, 2);
  d.pre = {pre, 3}; d.post = {post, 2};
  const calc::Drift x = calc::drift(d, 0);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.31f, x.pre); TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.02f, x.preSpread);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.02f / RS_R, x.n);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, calc::drift(d, 1).n);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.02f / RS_R, calc::baselineUncN(d, calc::RUN_CFG));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.02f / RS_R, calc::worstDriftN(d));
  // A plateau without a comparison: the criterion.
  d.post = {post, 1};
  TEST_ASSERT_FLOAT_WITHIN(1e-7f, calc::RUN_CFG.driftLimitN, calc::baselineUncN(d, calc::RUN_CFG));
  // Pre-run skipped, model adopted: "pre" is the model at the plateau.
  d.pre = {nullptr, 0}; d.baseTaken = true; d.post = {post, 2};
  const float w = 20.0f / 3.6f / RS_R;
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.05f + 0.0005f * w * w, calc::drift(d, 0).pre);
  TEST_ASSERT_TRUE(std::isnan(calc::drift(d, 0).preSpread));
  // No post-run at all: the criterion.
  d.post = {nullptr, 0};
  TEST_ASSERT_FLOAT_WITHIN(1e-7f, calc::RUN_CFG.driftLimitN, calc::baselineUncN(d, calc::RUN_CFG));
}
void test_runstats_anchor_and_references() {
  const float pl[1] = {20.0f};
  // Reference 25 km/h before (t 100 s) and after (t 300 s), the plateau in between (t 200 s).
  const calc::Point meas[2] = {rsPt(0, 20, 1.0f, true, 200000), rsPt(0, 20, 1.0f, true, 200000)};
  const calc::Point a0[1] = {rsPt(0, 25, 1.2f, true, 100000)}, a1[1] = {rsPt(0, 25, 1.1f, true, 300000)};
  calc::RunData d = rsRun(meas, 2, pl, 1);
  float dNm; bool have;
  calc::anchorDrift(d, calc::RUN_CFG, dNm, have);
  TEST_ASSERT_FALSE(have);
  d.anchorPre = {a0, 1}; d.anchor = {a1, 1};
  calc::anchorDrift(d, calc::RUN_CFG, dNm, have);
  TEST_ASSERT_TRUE(have); TEST_ASSERT_FLOAT_WITHIN(1e-6f, -0.1f, dNm);
  calc::RefSample rs[calc::REF_SAMPLES_MAX];
  TEST_ASSERT_EQUAL(2, calc::refSamples(d, calc::RUN_CFG, rs, calc::REF_SAMPLES_MAX));
  const float f0 = (1.2f - rsLoss(25.0f)) / RS_R, f1 = (1.1f - rsLoss(25.0f)) / RS_R;
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, f0, rs[0].fN); TEST_ASSERT_FLOAT_WITHIN(1e-3f, 300.0f, rs[1].tS);
  const calc::PlStat s = calc::plateauStat(d, calc::RUN_CFG, 0);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, f0 / (0.5f * (f0 + f1)), s.kDrift);
  TEST_ASSERT_FLOAT_WITHIN(1e-8f, s.cCorr * s.kDrift, s.cNorm);
  // Reference speed only: the block's thirds stand in for before and after.
  const float ref[1] = {25.0f};
  calc::Point blk[9];
  for (int i = 0; i < 9; i++) blk[i] = rsPt(0, 25, i < 3 ? 1.0f : i < 6 ? 1.05f : 1.1f, true, 1000u * (i + 1));
  calc::RunData r = rsRun(blk, 9, ref, 1);
  TEST_ASSERT_TRUE(calc::refOnly(r, calc::RUN_CFG));
  calc::anchorDrift(r, calc::RUN_CFG, dNm, have);
  TEST_ASSERT_TRUE(have); TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.1f, dNm);
  TEST_ASSERT_EQUAL(3, calc::refSamples(r, calc::RUN_CFG, rs, calc::REF_SAMPLES_MAX));
}
void test_runstats_fit_ab() {
  const float a = 0.04f, b = 0.0006f;
  calc::Point p[4];
  const float v[4] = {10, 20, 30, 40};
  for (int i = 0; i < 4; i++) { const float w = v[i] / 3.6f / RS_R; p[i] = rsPt(static_cast<uint8_t>(i), v[i], a + b * w * w); }
  float fa = 0, fb = 0;
  TEST_ASSERT_TRUE(calc::fitAB({p, 4}, RS_R, fa, fb));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, a, fa); TEST_ASSERT_FLOAT_WITHIN(1e-7f, b, fb);
  TEST_ASSERT_FALSE(calc::fitAB({p, 2}, RS_R, fa, fb));
  float lo, hi; calc::speedRange({p, 4}, lo, hi);
  TEST_ASSERT_EQUAL_FLOAT(10.0f, lo); TEST_ASSERT_EQUAL_FLOAT(40.0f, hi);
}

// Run id: tire type + ETRTO + date and time (2026-11-28).
void test_run_id() {
  char b[64];
  calc::runId(b, sizeof(b), "Schwalbe SX-R", "42-406", 1795871991u - 3600u);
  TEST_ASSERT_EQUAL_STRING("schwalbe-sx-r-42-406-2026-11-28-1219", b);
  calc::runId(b, sizeof(b), "Continental GP 5000 32-622", "32-622", 1795871991u);
  TEST_ASSERT_EQUAL_STRING("continental-gp-5000-32-622-2026-11-28-1319", b);
  calc::runId(b, sizeof(b), "", "", 1795871991u);
  TEST_ASSERT_EQUAL_STRING("2026-11-28-1319", b);
  calc::runId(b, sizeof(b), "Ä  Reifen!", "", 1795871991u);
  TEST_ASSERT_EQUAL_STRING("reifen-2026-11-28-1319", b);
}

// ---------------------------------------------------------------- 2026-11-28 lessons
// Each test below covers a fault found on the stand or in the logs that day.

// Settling: SETTLE_MS, SETTLE_STEADY_MS, SETTLE_MAX_MS, SETTLE_GIVEUP_MS, SETTLE_TOL_KMH,
// 2 * SPEED_TOLERANCE_KMH, SETTLE_DVDT_KMH_S as in config.h (values copied: config.h needs Arduino).
static const calc::SettleCfg kSettle = {15000, 5000, 60000, 240000, 0.3f, 2.0f, 0.010f};

// Simulates SPINUP and SETTLE as state.cpp runs them (SPINUP -> SETTLE when |v - ramp| <
// SPEED_TOLERANCE_KMH 0.5, SETTLE_RESPIN -> SPINUP, spinupGiveUp), v(t) and ramp(t) sampled
// every 100 ms. Returns POINT / POINT_UNSTEADY and when (ms after the plateau change); with
// stopAtRespin the first RESPIN; SETTLE_WAIT if nothing happened within limitMs.
template <class FV, class FR>
static calc::SettleOut runSettle(float target, FV v, FR ramp, uint32_t t0, uint32_t limitMs, uint32_t& atMs,
                                 bool stopAtRespin = false) {
  calc::Settle s; calc::settlePlateau(s, t0);
  bool settling = false;
  for (uint32_t t = 0; t <= limitMs; t += 100) {
    const uint32_t now = t0 + t;
    if (!settling) {
      if (std::fabs(v(t) - ramp(t)) < 0.5f) { calc::settleBegin(s, now); settling = true; }
      else if (calc::spinupGiveUp(s, kSettle, now)) { atMs = t; return calc::SETTLE_POINT_UNSTEADY; }
      else continue;
    }
    const calc::SettleOut o = calc::settleStep(s, kSettle, now, v(t), ramp(t), target);
    if (o == calc::SETTLE_RESPIN) { if (stopAtRespin) { atMs = t; return o; } settling = false; continue; }
    if (o != calc::SETTLE_WAIT) { atMs = t; return o; }
  }
  atMs = limitMs; return calc::SETTLE_WAIT;
}

// Run 2026-11-28-1709: drum followed the 0.5 km/h/s ramp 40 -> 60 within 0.3 km/h; that
// counted as steady and points were taken while accelerating. Now: no point before the ramp
// stands at 60 plus SETTLE_STEADY_MS.
void test_settle_ramp_following_is_not_steady() {
  auto ramp = [](uint32_t t) { float r = 40.0f + 0.5f * t / 1000.0f; return r > 60.0f ? 60.0f : r; };
  auto v = [&](uint32_t t) { return ramp(t) - 0.1f; };   // always within the band of the RAMP
  uint32_t at = 0;
  const calc::SettleOut o = runSettle(60.0f, v, ramp, 1000, 300000, at);
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT, o);
  TEST_ASSERT_TRUE(at >= 39900 + 5000);   // ramp within 0.05 km/h of 60 after 39.9 s, then 5 s steady
  TEST_ASSERT_TRUE(at <= 45100);
}

// Run 2026-11-28-2011: within the band, but creeping up at 0.03 km/h/s. No point while it
// creeps; once it levels off (here after 25 s, 28.6 -> 28.9 km/h), a point after the next
// steady window. Before 2026-11-29 the point came at 15 s, in the middle of the creep.
void test_settle_creeping_is_not_steady() {
  auto ramp = [](uint32_t) { return 28.8f; };
  auto v = [](uint32_t t) { const float s = t / 1000.0f; return 28.6f + 0.012f * (s < 25 ? s : 25.0f); };
  uint32_t at = 0;
  const calc::SettleOut o = runSettle(28.8f, v, ramp, 1000, 300000, at);
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT, o);
  TEST_ASSERT_TRUE(at >= 25000);
  TEST_ASSERT_TRUE(at <= 35100);
}
// Point validity by the inertia residual (2026-12-13): SX-R 2026-12-12 13:18, 65 km/h point #1
// (M 1.3681 Nm, J*dw/dt 0.0245 Nm, -0.024 km/h/s) was thrown away by the dv/dt limit; 0.09 % residual.
void test_point_valid_by_residual() {
  TEST_ASSERT_TRUE(calc::pointValid(-0.0245f, 1.3681f, UNC_J_REL, POINT_INERT_RESID_MAX));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.000895f, calc::inertResidual(-0.0245f, 1.3681f, 0.05f));
  TEST_ASSERT_FALSE(calc::pointValid(0.7f, 1.4f, UNC_J_REL, POINT_INERT_RESID_MAX));   // half of M leaned on the correction
  TEST_ASSERT_FALSE(calc::pointValid(NAN, 1.4f, UNC_J_REL, POINT_INERT_RESID_MAX));
  TEST_ASSERT_FALSE(calc::pointValid(0.01f, 0.0f, UNC_J_REL, POINT_INERT_RESID_MAX));
}
// Creeping until SETTLE_MAX_MS: the point is taken anyway, marked unsteady.
void test_settle_creeping_forever_ends_unsteady() {
  auto ramp = [](uint32_t) { return 28.8f; };
  auto w = [](uint32_t t) { return 28.6f + 0.02f * (t % 10000) / 1000.0f; };   // saw tooth in the band, never level
  uint32_t at = 0;
  const calc::SettleOut o = runSettle(28.8f, w, ramp, 1000, 300000, at);
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT_UNSTEADY, o);
  TEST_ASSERT_TRUE(at >= 59900);
}

// Bifilar J as the Setup page computes it: SX-R wheel 1.435 kg, 210 mm, 590 mm, 10 swings in
// 24.5 s gave J_wheel 0.0400 kg m^2 (wheels.md 2026-11-28); incomplete input gives NAN.
void test_bifilar_j() {
  TEST_ASSERT_FLOAT_WITHIN(0.00005f, 0.0400f, calc::bifilarJ(1.435f, 210, 590, 10, 24.5f));
  TEST_ASSERT_TRUE(std::isnan(calc::bifilarJ(1.435f, 210, NAN, 10, 24.5f)));
}

void test_settle_normal_plateau() {
  auto ramp = [](uint32_t) { return 28.8f; };
  auto v = [](uint32_t) { return 28.85f; };
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT, runSettle(28.8f, v, ramp, 5000, 300000, at));
  TEST_ASSERT_EQUAL_UINT32(15000, at);   // SETTLE_MS rules, steady long since
}

// The ramp runs only SPEEDCTL_LEAD_KMH (2.3) ahead of the drum: drum stuck at 89 for 100 km/h
// means the ramp never reaches the target, and 2.3 km/h off the ramp also means SPINUP never
// hands over to SETTLE. Must not hang: give up SETTLE_GIVEUP_MS after the plateau change.
void test_settle_unreachable_target_gives_up() {
  auto v = [](uint32_t) { return 89.0f; };
  auto ramp = [](uint32_t) { return 89.0f + 2.3f; };
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT_UNSTEADY, runSettle(100.0f, v, ramp, 0, 400000, at));
  TEST_ASSERT_EQUAL_UINT32(240000, at);
}

// Ramp at the target, drum oscillating +-0.45 km/h (inside SPINUP's 0.5, outside SETTLE_TOL
// 0.3): never steady, ends SETTLE_MAX_MS after the ramp reached the target (here at once).
// (With +-0.6 SPINUP never hands over and the give-up after 240 s ends it.)
void test_settle_oscillation_ends_after_max() {
  auto ramp = [](uint32_t) { return 40.0f; };
  auto v = [](uint32_t t) { return (t / 1000) % 2 ? 40.45f : 39.55f; };
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT_UNSTEADY, runSettle(40.0f, v, ramp, 0, 400000, at));
  TEST_ASSERT_EQUAL_UINT32(60000, at);
}

void test_settle_off_ramp_respins() {
  auto ramp = [](uint32_t) { return 40.0f; };
  auto v = [](uint32_t t) { return t < 3000 ? 40.0f : 37.0f; };   // 3 km/h below the ramp
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(calc::SETTLE_RESPIN, runSettle(40.0f, v, ramp, 0, 10000, at, true));
  TEST_ASSERT_EQUAL_UINT32(3000, at);
}

// Unreachable target where the drum still creeps along the ramp within 0.5 km/h (the 1709
// case at 78-89 km/h): SETTLE, never steady, give-up from the plateau change.
void test_settle_slow_climb_gives_up() {
  auto v = [](uint32_t t) { float x = 60.0f + 0.1f * t / 1000.0f; return x > 95.0f ? 95.0f : x; };
  auto ramp = [&](uint32_t t) { return v(t) + 0.3f; };
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT_UNSTEADY, runSettle(100.0f, v, ramp, 7000, 400000, at));
  TEST_ASSERT_EQUAL_UINT32(240000, at);
}

// millis() wraps after 49.7 days; unsigned differences keep working across it.
void test_settle_millis_wrap() {
  auto ramp = [](uint32_t) { return 28.8f; };
  auto v = [](uint32_t) { return 28.8f; };
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(calc::SETTLE_POINT, runSettle(28.8f, v, ramp, 0xFFFFFFFFu - 4000u, 300000, at));
  TEST_ASSERT_EQUAL_UINT32(15000, at);
}

// Profile edit: a wheel model fitted with another J must go, UI rounding must not drop it.
void test_wheel_model_stale() {
  TEST_ASSERT_FALSE(calc::wheelModelStale(0.04000f, 0.0399958f, 1.435f, 1.435f));   // UI recompute vs 5 decimals
  TEST_ASSERT_TRUE(calc::wheelModelStale(NAN, 0.0400f, 1.400f, 1.435f));            // bifilar entered
  TEST_ASSERT_TRUE(calc::wheelModelStale(0.0400f, 0.0450f, 1.435f, 1.435f));
  TEST_ASSERT_TRUE(calc::wheelModelStale(0.0400f, NAN, 1.435f, 1.435f));            // J cleared
  TEST_ASSERT_TRUE(calc::wheelModelStale(NAN, NAN, 1.400f, 1.435f));                // estimate from mass changes
  TEST_ASSERT_FALSE(calc::wheelModelStale(0.0400f, 0.0400f, 1.400f, 1.435f));       // J measured: mass irrelevant
  TEST_ASSERT_FALSE(calc::wheelModelStale(NAN, NAN, 1.435f, 1.4351f));
}

// J history (2026-12-21): the newest counts unless one is chosen; a chosen one that is gone falls back.
void test_wheel_j_pick() {
  const calc::JRec r[3] = {{1000, 0.0400f, 0.0002f, 'a', NAN, NAN}, {3000, 0.0345f, 0.0001f, 'a', NAN, NAN}, {2000, 0.0350f, NAN, 'a', NAN, NAN}};
  TEST_ASSERT_EQUAL(-1, calc::pickJ(r, 0, calc::J_SEL_NEWEST));
  TEST_ASSERT_EQUAL(1, calc::pickJ(r, 3, calc::J_SEL_NEWEST));
  TEST_ASSERT_EQUAL(-1, calc::pickJ(r, 3, calc::J_SEL_LIST));
  TEST_ASSERT_EQUAL(2, calc::pickJ(r, 3, 2000));
  TEST_ASSERT_EQUAL(1, calc::pickJ(r, 3, 4242));
  TEST_ASSERT_TRUE(calc::sameJ(r[0], 0.0400f, 0.0002f));
  TEST_ASSERT_TRUE(calc::sameJ(r[2], 0.0350f, NAN));
  TEST_ASSERT_FALSE(calc::sameJ(r[0], 0.0401f, 0.0002f));
}

// Run 2026-11-28-1709 re-evaluated with the bifilar J: Crr 0.00514 -> 0.00534 at 28.8 km/h.
void test_wheel_loss_delta_run_1709() {
  const float rDrum = 2.842f / (2.0f * static_cast<float>(M_PI)), load = 488.4f, k = 0.0400f / 0.0693f;
  const float dF = calc::wheelLossDeltaN(28.90f, rDrum, 0.01547f, 0.00003745f, 1.5159f, k);
  TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.00020f, dF / load);
  TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.00534f, 0.00514f + dF / load);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calc::wheelLossDeltaN(28.9f, rDrum, 0.01547f, 0.00003745f, 1.5159f, 1.0f));
}

// Run schwalbe-sx-r-42-406-2026-11-28-1806: 0.8485 m instead of 1.524 m went into the profile
// from the end of the wheel spin-down (lifted wheel faster than the coasting drum).

// ---- Tire watch (calc/tirewatch.h, 2026-11-28, before the first 6 bar run)
// Automatic pressure change (calc/bleed.h): the firmware's settings from config.h.
// The dose planner, its model and limits tested at 40 turns (the firmware's BLEED_TURNS_MAX is smaller).
static calc::BleedCfg multiTurn() { calc::BleedCfg c = calc::BLEED_CFG; c.turnsMax = 40; return c; }
static const calc::BleedCfg BCFG = multiTurn();
// The firmware's planner on run -1352 (2026-12-10, 28-406 at 8.26 bar, target 7.26): a probe of
// BLEED_PROBE_TURNS, then 50 % of the way, 80 % of the rest, then the rest aimed at the target, each at most
// BLEED_RAMP x the last dose's passes.
static calc::BleedOut fwSettle(calc::Bleed& b, uint32_t& t, float bar) {
  for (int i = 0; i < 1000; i++) { t += 500; const calc::BleedOut o = calc::bleedStep(b, calc::BLEED_CFG, t, bar); if (o != calc::BLEED_WAIT) return o; }
  return calc::BLEED_WAIT;
}
static int fwPlan(const calc::Bleed& b, double bar, double gain, int last) {
  const double pa = bar + ATM_BAR;
  const double n = std::min<double>(last * BLEED_RAMP, std::floor(b.vol / b.c * std::log(pa / (pa - gain * (bar - b.target)))));
  return static_cast<int>(std::max(1.0, std::min<double>(BLEED_TURNS_MAX, n)));
}
void test_bleed_firmware_doses() {
  const double V = 8.395e-4, atm = ATM_BAR;
  calc::Bleed b; uint32_t t = 1000;
  calc::bleedArm(b, 7.26f, 0.1f, t, static_cast<float>(V), NAN, 0.5f);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 8.261f));
  TEST_ASSERT_EQUAL(BLEED_PROBE_TURNS, b.turns);                       // probe
  TEST_ASSERT_TRUE(t - 1000 <= BLEED_STABLE_MS + 500);   // before the first dose: only a steady value, no AirSpy lag (2026-12-12)
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 8.111f));
  TEST_ASSERT_FLOAT_WITHIN(1e-8f, V / BLEED_PROBE_TURNS * std::log((8.261 + atm) / (8.111 + atm)), b.c);
  int last = b.turns;
  TEST_ASSERT_EQUAL(fwPlan(b, 8.111, BLEED_GAIN_FIRST, BLEED_PROBE_TURNS), b.turns);   // 50 %, ramped
  TEST_ASSERT_TRUE(b.turns > BLEED_PROBE_TURNS);
  TEST_ASSERT_TRUE(b.turns <= BLEED_PROBE_TURNS * BLEED_RAMP);
  last = b.turns; calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 7.95f));
  TEST_ASSERT_EQUAL(fwPlan(b, 7.95, BLEED_GAIN_SECOND, last), b.turns);     // 80 % of the rest, ramped
  last = b.turns; calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 7.70f));
  TEST_ASSERT_EQUAL(fwPlan(b, 7.70, BLEED_GAIN, last), b.turns);            // the rest
  last = b.turns; calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 7.46f));               // 0.2 above: near, half of the rest
  TEST_ASSERT_EQUAL(fwPlan(b, 7.46, BLEED_GAIN_NEAR, last), b.turns);
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, fwSettle(b, t, 7.27f));
}
// 2026-12-10 20:36 (GP5000 30-584): 23 passes overshot to 5.74 for a target of 5.96. Below the window by at
// most `under` is reached (the run measures there), further below given up; the floor stays.
void test_bleed_under() {
  calc::Bleed b; uint32_t t = 1000;
  calc::bleedArm(b, 5.96f, 0.1f, t, 1.363e-3f, NAN, BLEED_STEP_BAR * BLEED_UNDER_STEP);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 6.941f));
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, fwSettle(b, t, 5.738f));
  calc::bleedArm(b, 5.96f, 0.1f, t, 1.363e-3f, NAN, 0.3f);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 6.941f));
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_TOO_MUCH, fwSettle(b, t, 5.60f));
  calc::bleedArm(b, 5.96f, 0.1f, t, 1.363e-3f, NAN, 2.0f);           // never past the floor
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, fwSettle(b, t, 6.941f));
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_TOO_MUCH, fwSettle(b, t, 5.96f - TIRE_DROP_BAR - 0.01f));
}
static const calc::BleedLim& BLIM = calc::BLEED_LIM;
void test_stop_test() {
  const float kt = 0.389f;
  calc::StopTest t; t.start();                                     // good: 1.08 all the way
  for (uint32_t ms = 0; ms < 24000; ms += 25) TEST_ASSERT_FALSE(t.step(ms, 1.08f * kt * 6.0f, 6.0f, kt, 4.0f, 3000, 0.95f, 2));
  TEST_ASSERT_TRUE(t.blocks >= 7); TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.08f, t.worst);
  t.start(); uint32_t hit = 0;                                     // the arm touches after 3 s, as in run 1615
  for (uint32_t ms = 0; ms < 24000 && !hit; ms += 25) if (t.step(ms, (ms < 3000 ? 0.97f : 0.85f) * kt * 6.0f, 6.0f, kt, 4.0f, 3000, 0.95f, 2)) hit = ms;
  TEST_ASSERT_TRUE(hit > 6000 && hit < 9500); TEST_ASSERT_TRUE(t.bad);
  t.start();                                                       // a single low block is no finding
  for (uint32_t ms = 0; ms < 24000; ms += 25) TEST_ASSERT_FALSE(t.step(ms, (ms < 3000 ? 0.90f : 1.08f) * kt * 6.0f, 6.0f, kt, 4.0f, 3000, 0.95f, 2));
  t.start();                                                       // too little current: not judged
  for (uint32_t ms = 0; ms < 24000; ms += 25) t.step(ms, 0.1f, 3.0f, kt, 4.0f, 3000, 0.95f, 2);
  TEST_ASSERT_TRUE(t.blocks == 0 && std::isnan(t.worst) && !t.bad);
}
// AirSpy lag (2026-12-09): from the dose's end to the start of the steady value; the wait set in Setup
// moves the give-up alike.
// Valve pass window (2026-12-09): lead scales with the period, start wraps into [0, 360).
void test_bleed_pass_win() {
  calc::BleedPassWin w = calc::bleedPassWin(NAN, 22.0f, 540.0f, 45.0f);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, w.sDeg); TEST_ASSERT_EQUAL_FLOAT(360.0f, w.eDeg);
  w = calc::bleedPassWin(90.0f, 0.0f, 540.0f, 45.0f);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 45.0f, w.sDeg); TEST_ASSERT_FLOAT_WITHIN(1e-3f, 135.0f, w.eDeg);
  w = calc::bleedPassWin(90.0f, 54.0f, 540.0f, 45.0f);   // 54 ms of 540 = 36 deg earlier
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 9.0f, w.sDeg); TEST_ASSERT_FLOAT_WITHIN(1e-3f, 135.0f, w.eDeg);
  w = calc::bleedPassWin(270.0f, 54.0f, 1080.0f, 45.0f); // larger wheel, same latency: half the angle
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 207.0f, w.sDeg);
  w = calc::bleedPassWin(10.0f, 0.0f, 540.0f, 45.0f);    // before the magnet: wraps
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 325.0f, w.sDeg); TEST_ASSERT_FLOAT_WITHIN(1e-3f, 415.0f, w.eDeg);
}

void test_bleed_settle() {
  const calc::BleedCfg c = calc::bleedCfgWait(20000);
  TEST_ASSERT_EQUAL_UINT32(20000 + BLEED_WAIT_MAX_MS - BLEED_WAIT_MIN_MS, c.waitMaxMs);
  calc::Bleed b; calc::bleedArm(b, 3.0f, 0.1f, 0);
  calc::bleedReleased(b, 1000);                    // a dose ended at 1 s
  b.before = 4.0f; b.turns = 1;
  calc::BleedOut o = calc::BLEED_WAIT;
  for (uint32_t t = 1000; t < 60000 && o == calc::BLEED_WAIT; t += 500)
    o = calc::bleedStep(b, c, t, t < 9000 ? 4.0f - (t - 1000) * 1e-4f : 3.2f);   // sinks slowly, steady from 9 s
  TEST_ASSERT_NOT_EQUAL(calc::BLEED_WAIT, o);
  TEST_ASSERT_UINT32_WITHIN(500, 8000, b.settleMs);
}

void test_bleed_plan() {
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 5.0f, calc::bleedNext(6.0f, 3.0f, 1.0f, 0.1f));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3.0f, calc::bleedNext(4.15f, 3.0f, 1.0f, 0.1f));   // remainder 0.15: no stage of its own
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3.3f, calc::bleedNext(4.3f, 3.0f, 1.0f, 0.1f));
  TEST_ASSERT_EQUAL(4, calc::bleedStages(6.0f, 3.0f, 1.0f, 0.1f));
  TEST_ASSERT_FALSE(calc::bleedMore(3.0f, 3.0f, 0.1f));
  TEST_ASSERT_NULL(calc::bleedPlanError(6.0f, 3.0f, 1.0f, 0.1f, BLIM));
  TEST_ASSERT_NOT_NULL(calc::bleedPlanError(3.0f, 4.0f, 1.0f, 0.1f, BLIM));    // end above the start
  TEST_ASSERT_NOT_NULL(calc::bleedPlanError(6.0f, 1.0f, 1.0f, 0.1f, BLIM));    // too low
  TEST_ASSERT_NOT_NULL(calc::bleedPlanError(6.0f, 3.0f, 0.2f, 0.1f, BLIM));    // windows touch
  TEST_ASSERT_NOT_NULL(calc::bleedPlanError(6.0f, 2.0f, 0.3f, 0.1f, BLIM));    // too many
  TEST_ASSERT_NOT_NULL(calc::bleedPlanError(6.0f, 3.0f, 0.0f, NAN, BLIM));
}
// Tire losing perTurn bar per wheel turn; the AirSpy follows with 8 s time constant (assumed).
static calc::BleedOut bleedRun(calc::Bleed& b, float& real, float perTurn, float target, float leakPerS = 0.0f, float sensor = 1.0f) {
  uint32_t t = 1000; float seen = real;
  calc::bleedArm(b, target, 0.1f, t);
  for (int i = 0; i < 100000; i++) {
    t += 500; real -= leakPerS * 0.5f; seen += (real - seen) * 0.5f / 8.0f;
    const calc::BleedOut o = calc::bleedStep(b, BCFG, t, sensor > 0 ? seen : NAN);
    if (o == calc::BLEED_WAIT) continue;
    if (o != calc::BLEED_PRESS) return o;
    real -= perTurn * b.turns; t += b.turns * 500;
    calc::bleedReleased(b, t);
  }
  return calc::BLEED_WAIT;
}
void test_bleed_reaches_window() {
  const float rate[] = {0.002f, 0.01f, 0.03f, 0.1f, 0.15f};
  for (float q : rate) {
    calc::Bleed b; float real = 6.0f;
    TEST_ASSERT_EQUAL(calc::BLEED_DONE, bleedRun(b, real, q, 5.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.13f, 5.0f, real);
  }
  calc::Bleed b; float real = 5.05f;   // already there (Repeat after a stop): no dose
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, bleedRun(b, real, 0.1f, 5.0f));
  TEST_ASSERT_EQUAL(0, b.tries);
}
// Reference runs (2026-12-05): protocol lines -> index line -> back, and the match.
void test_refruns() {
  using namespace calc::refruns;
  ProtoParser p;
  const char* lines[] = {
    "# Measurement run continental-gp5000-s-tr-30-584-2026-12-02-1134",
    "Tire: Continental GP5000 S TR · ETRTO: 30-584 · Tube: Tubeless · Pressure cold: 6.06 bar · after warm-up: 6.07 bar",
    "AirSpy temperature start: 13.0 °C · start 2026-12-02 11:34 · end 2026-12-02 11:58",
    "Stand revision: Drum 0.2: plate screwed again with more screws (2026-11-29)",
    "## Warm-up 28.8 km/h", "| min | M Nm | P W | Crr corr. |", "|---|---|---|---|",
    "| 1 | 0.9368 | 16.6 | 0.00424 |", "| 10 | 0.9832 | 17.4 | 0.00445 |",
    "## Measurement points", "| 1 | 9 | 99.9 |"};
  for (const char* l : lines) p.feed(l);
  TEST_ASSERT_EQUAL_STRING("continental-gp5000-s-tr-30-584-2026-12-02-1134", p.r.id);
  TEST_ASSERT_EQUAL_STRING("Continental GP5000 S TR", p.r.tire);
  TEST_ASSERT_EQUAL_STRING("30-584", p.r.etrto);
  TEST_ASSERT_EQUAL_STRING("2026-12-02 11:34", p.r.start);
  TEST_ASSERT_EQUAL_STRING("Drum 0.2", p.r.drum);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 6.06f, p.r.bar);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 17.4f, p.r.w);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 28.8f, p.r.kmh);
  char b[256]; line(p.r, b, sizeof(b));
  Run r; TEST_ASSERT_TRUE(parse(b, r));
  TEST_ASSERT_FALSE(parse(HEADER, r));
  TEST_ASSERT_TRUE(parse(b, r));
  TEST_ASSERT_TRUE(matches(r, "continental gp5000 s tr", "30-584", 6.2f, 0.15f, 28.8f, 0.5f, 28.8f));
  TEST_ASSERT_FALSE(matches(r, "Continental GP5000 S TR", "30-584", 6.25f, 0.15f, 28.8f, 0.5f, 28.8f));
  TEST_ASSERT_FALSE(matches(r, "Continental GP5000 S TR", "28-584", 6.06f, 0.15f, 28.8f, 0.5f, 28.8f));
  TEST_ASSERT_FALSE(matches(r, "Continental GP5000 S TR", "30-584", 6.06f, 0.15f, 65.0f, 0.5f, 28.8f));   // other warm-up speed
  Run old; TEST_ASSERT_TRUE(parse("id1;T;30-584;6.06;2026-12-02 11:34;;17.4", old));   // before 2026-12-08: no speed
  TEST_ASSERT_TRUE(std::isnan(old.kmh));
  TEST_ASSERT_TRUE(matches(old, "T", "30-584", 6.06f, 0.15f, 28.8f, 0.5f, 28.8f));
  TEST_ASSERT_FALSE(matches(old, "T", "30-584", 6.06f, 0.15f, 65.0f, 0.5f, 28.8f));
  char d[24]; drumLabel("not entered (Setup)", d, sizeof(d)); TEST_ASSERT_EQUAL_STRING("", d);
}

// Pull update (2026-12-05): latest.json, the signed text, newer only.
void test_ota_pull() {
  const char* js = "{\"version\": 1764930000, \"build\": \"2026-12-05 10:00:00\", \"commit\": \"8bb1cd88\", \"date\": \"2026-12-05\", "
                   "\"size\": 1523456, \"sha256\": \"00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff\", "
                   "\"mac\": \"ffeeddccbbaa99887766554433221100ffeeddccbbaa99887766554433221100\", \"bin\": \"/firmware/vmrr-fw-2026-12-05.bin\"}";
  calc::PullInfo r;
  TEST_ASSERT_TRUE(calc::pullParse(js, r));
  TEST_ASSERT_EQUAL_UINT32(1764930000UL, r.version);
  TEST_ASSERT_EQUAL_UINT32(1523456UL, r.size);
  TEST_ASSERT_EQUAL_STRING("/firmware/vmrr-fw-2026-12-05.bin", r.bin);
  TEST_ASSERT_EQUAL_STRING("2026-12-05", r.date);
  TEST_ASSERT_EQUAL_HEX8(0x11, r.sha[1]);
  TEST_ASSERT_EQUAL_HEX8(0xee, r.mac[1]);
  char m[128]; calc::pullSigned(m, sizeof(m), r);
  TEST_ASSERT_EQUAL_STRING("PULL:1764930000:1523456:00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff", m);
  TEST_ASSERT_TRUE(calc::pullWanted(r, 1764900000UL, 0));
  TEST_ASSERT_FALSE(calc::pullWanted(r, 1764930000UL, 0));   // the same build
  TEST_ASSERT_FALSE(calc::pullWanted(r, 1764990000UL, 0));   // a newer one sent by hand stays
  TEST_ASSERT_FALSE(calc::pullWanted(r, 1764900000UL, 1764930000UL));   // fell back before
  calc::PullInfo bad;
  TEST_ASSERT_FALSE(calc::pullParse("{\"version\":1,\"size\":2,\"sha256\":\"00\",\"mac\":\"00\",\"bin\":\"/x\"}", bad));
}

// Web UI alone (2026-12-13): ui.json, the signed text, only for the running firmware.
void test_ui_pull() {
  const char* js = "{\"fw\": 1765620000, \"version\": 1765621000, \"build\": \"2026-12-13 11:00:00\", \"size\": 82452, "
                   "\"sha256\": \"00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff\", "
                   "\"mac\": \"ffeeddccbbaa99887766554433221100ffeeddccbbaa99887766554433221100\", \"bin\": \"/firmware/ui-1765621000.html.gz\"}";
  calc::UiInfo r;
  TEST_ASSERT_TRUE(calc::uiParse(js, r));
  TEST_ASSERT_EQUAL_UINT32(1765620000UL, r.fw);
  TEST_ASSERT_EQUAL_UINT32(1765621000UL, r.version);
  TEST_ASSERT_EQUAL_STRING("2026-12-13 11:00:00", r.build);
  TEST_ASSERT_EQUAL_STRING("/firmware/ui-1765621000.html.gz", r.bin);
  char m[160]; calc::uiSigned(m, sizeof(m), r);
  TEST_ASSERT_EQUAL_STRING("UI:1765620000:1765621000:82452:00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff", m);
  TEST_ASSERT_TRUE(calc::uiWanted(r, 1765620000UL, 0, 262144));
  TEST_ASSERT_FALSE(calc::uiWanted(r, 1765625000UL, 0, 262144));            // another firmware keeps its own UI
  TEST_ASSERT_FALSE(calc::uiWanted(r, 1765620000UL, 1765621000UL, 262144)); // already there
  TEST_ASSERT_FALSE(calc::uiWanted(r, 1765620000UL, 0, 80000));             // too large
  calc::UiInfo bad;
  TEST_ASSERT_FALSE(calc::uiParse("{\"version\":1,\"size\":2,\"sha256\":\"00\",\"mac\":\"00\",\"bin\":\"/x\"}", bad));
}

void test_bleed_gives_up() {
  { calc::Bleed b; float real = 6.0f; TEST_ASSERT_EQUAL(calc::BLEED_NO_AIR, bleedRun(b, real, 0.0f, 5.0f)); TEST_ASSERT_EQUAL(4, b.tries); TEST_ASSERT_EQUAL(40, b.turns); }
  { calc::Bleed b; float real = 6.0f; TEST_ASSERT_EQUAL(calc::BLEED_TOO_MUCH, bleedRun(b, real, 1.3f, 5.0f)); TEST_ASSERT_EQUAL(1, b.tries); }
  { calc::Bleed b; float real = 6.0f; TEST_ASSERT_EQUAL(calc::BLEED_TOO_MUCH, bleedRun(b, real, 0.0f, 5.0f, 0.02f)); }   // valve stays open: the floor
  { calc::Bleed b; float real = 6.0f; TEST_ASSERT_EQUAL(calc::BLEED_UNSTEADY, bleedRun(b, real, 0.0f, 5.0f, 0.012f)); }   // never still for BLEED_STABLE_MS
  { calc::Bleed b; float real = 6.0f; TEST_ASSERT_EQUAL(calc::BLEED_NO_SENSOR, bleedRun(b, real, 0.1f, 5.0f, 0.0f, 0.0f)); }
}

static const calc::TireCfg TCFG = {0.5f, 0.08f, 10.0f, 2000, 2000};
// 28.8 km/h, 1.513 m wheel: one revolution every 189 ms. Runs `ms` from t, returns the first trip.
static calc::TireTrip tireRun(calc::TireWatch& w, uint32_t& t, uint32_t& revs, uint32_t ms, float bar,
                              float circ, float kmh = 28.8f, bool steady = true, bool turning = true) {
  uint32_t next = t + 189;
  for (uint32_t end = t + ms; t < end; t += 10) {
    if (turning && t >= next) { revs++; next += 189; }
    calc::TireTrip r = calc::tireStep(w, TCFG, t, bar, revs, circ, 1.513f, kmh, steady);
    if (r != calc::TIRE_OK) return r;
  }
  return calc::TIRE_OK;
}
void test_tire_normal_run_no_trip() {
  // Run 1854: 4.07 bar cold, 4.12 warm; circumference live 1.5126 within noise.
  calc::TireWatch w; uint32_t t = 1000, revs = 0; calc::tireArm(w, t, revs);
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 60000, 4.07f, 1.513f));
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 60000, 4.12f, 1.52f));
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 60000, NAN, 1.50f));    // AirSpy stale
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 60000, 3.60f, 1.51f));  // 0.47 bar down: below the threshold
}
void test_tire_pressure_drop_trips() {
  calc::TireWatch w; uint32_t t = 0, revs = 0; calc::tireArm(w, t, revs);
  tireRun(w, t, revs, 5000, 6.0f, 1.513f);
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 1500, 5.4f, 1.513f));   // one AirSpy outlier does not trip
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 1000, 6.0f, 1.513f));
  uint32_t t0 = t;
  TEST_ASSERT_EQUAL(calc::TIRE_PRESSURE, tireRun(w, t, revs, 5000, 5.4f, 1.513f));
  TEST_ASSERT_UINT32_WITHIN(20, 2000, t - t0);
}
void test_tire_flat_circumference_trips() {
  // Flat on the rim: about 13 % smaller. Not during a ramp, only at steady speed.
  calc::TireWatch w; uint32_t t = 0, revs = 0; calc::tireArm(w, t, revs);
  tireRun(w, t, revs, 5000, 6.0f, 1.513f);
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 30000, 6.0f, 1.40f, 40.0f, false));   // ramping: lag, ignored
  TEST_ASSERT_EQUAL(calc::TIRE_CIRC, tireRun(w, t, revs, 5000, NAN, 1.32f));
}
void test_tire_reference_only_when_steady() {
  // Spin-up with a lagging integral must not become the reference.
  calc::TireWatch w; uint32_t t = 0, revs = 0; calc::tireArm(w, t, revs);
  for (; t < 5000; t += 10) calc::tireStep(w, TCFG, t, NAN, revs, 1.43f, 1.43f, 20.0f, false);
  TEST_ASSERT_TRUE(std::isnan(w.refCirc));
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w, t, revs, 30000, NAN, 1.513f));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.513f, w.refCirc);
}
void test_tire_wheel_still_trips() {
  calc::TireWatch w; uint32_t t = 0, revs = 0; calc::tireArm(w, t, revs);
  tireRun(w, t, revs, 3000, NAN, 1.513f);
  TEST_ASSERT_EQUAL(calc::TIRE_STILL, tireRun(w, t, revs, 3000, NAN, 1.513f, 28.8f, true, false));
  // Below TIRE_MIN_KMH (stopping) a still wheel is fine; without any revolution (no sensor) too.
  calc::TireWatch w2; t = 0; revs = 0; calc::tireArm(w2, t, revs);
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w2, t, revs, 10000, NAN, NAN, 28.8f, true, false));
  calc::TireWatch w3; t = 0; revs = 0; calc::tireArm(w3, t, revs);
  tireRun(w3, t, revs, 3000, NAN, 1.513f);
  TEST_ASSERT_EQUAL(calc::TIRE_OK, tireRun(w3, t, revs, 10000, NAN, 1.513f, 5.0f, true, false));
}


// ---- Drift normalisation with reference brackets (calc/drift.h, 2026-11-28)
void test_drift_factor_interpolates() {
  // Run 1854 shape: F_ref 2.561 N after the warm-up, 2.526 N after the plateaus (-0.035 N).
  calc::RefSample r[] = {{700, 2.561f}, {1300, 2.526f}};
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, calc::driftFactor(r, 2, 700));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.561f / 2.5435f, calc::driftFactor(r, 2, 1000));   // half way
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.561f / 2.526f, calc::driftFactor(r, 2, 1300));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.561f / 2.526f, calc::driftFactor(r, 2, 1500));     // held after the last
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, calc::driftFactor(r, 2, 100));                 // held before the first
}
// Remaining-time model (calc/runtime.h, 2026-11-29).
static const float RT_START[calc::TK_N] = {15.0f, 0.60f, 1.13f, 0.71f, 0.41f, 99.8f, 600.0f, 27.1f};
void test_runtime_window_keeps_last_three() {
  calc::TimeWin w;
  TEST_ASSERT_EQUAL_FLOAT(7.0f, calc::timeMean(w, 7.0f));          // empty: start value
  calc::timePush(w, 1); calc::timePush(w, 2); calc::timePush(w, 3); calc::timePush(w, 10);
  TEST_ASSERT_EQUAL_UINT8(3, w.n);
  TEST_ASSERT_EQUAL_FLOAT(10.0f, w.v[0]);                            // newest first
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, calc::timeMean(w, 7.0f));  // (10 + 3 + 2) / 3, the 1 has dropped out
}
void test_runtime_commit_splits_transitions() {
  // One run as in log j: warm-up -> reference without a speed change (settle 15 s), then
  // 15 -> 28.8 loaded in 30.6 s, 60 -> 28.8 in 37.2 s, idle 15 -> 28.8 in 23.3 s.
  calc::RunTimes r;
  calc::timeTrans(r, 15.0f, 0.2f, true);
  calc::timeTrans(r, 30.6f, 13.8f, true);
  calc::timeTrans(r, 37.2f, -31.2f, true);
  calc::timeTrans(r, 23.3f, 13.8f, false);
  calc::timeAdd(r, calc::TK_POINT, 100.0f); calc::timeAdd(r, calc::TK_POINT, 99.0f);
  calc::timeAdd(r, calc::TK_STOP, NAN);                               // ignored
  calc::Timing t;
  calc::timeCommit(t, r, RT_START, 1795900000u, RT_SAME_KMH);
  TEST_ASSERT_EQUAL_UINT8(1, t.w[calc::TK_SETTLE].n);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 15.0f, t.w[calc::TK_SETTLE].v[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (30.6f - 15.0f) / 13.8f, t.w[calc::TK_UPLOAD].v[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (37.2f - 15.0f) / 31.2f, t.w[calc::TK_DOWN].v[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (23.3f - 15.0f) / 13.8f, t.w[calc::TK_UP].v[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 99.5f, t.w[calc::TK_POINT].v[0]);
  TEST_ASSERT_EQUAL_UINT8(0, t.w[calc::TK_STOP].n);                    // no sample: window untouched
  TEST_ASSERT_EQUAL_UINT32(1795900000u, t.epoch);
  // A run without a settle sample uses the model's settle for the rates; a change shorter
  // than settle gives rate 0, never negative.
  calc::RunTimes r2; calc::timeTrans(r2, 10.0f, 11.2f, false);
  calc::timeCommit(t, r2, RT_START, 0, RT_SAME_KMH);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, t.w[calc::TK_UP].v[0]);
  TEST_ASSERT_EQUAL_UINT8(2, t.w[calc::TK_UP].n);
}
void test_runtime_sequence_remaining() {
  calc::Timing t;
  const calc::TimeModel m = calc::timeModel(t, RT_START, RT_SAME_KMH);             // start values
  const float seq[] = {28.8f, 15.0f, 28.8f, 40.0f};
  // whole: 28.8 -> 28.8 settle; 28.8 -> 15 down; 15 -> 28.8 up loaded; 28.8 -> 40 up loaded; 3 points each
  const float pts = 3 * (99.8f / 28.8f) + 3 * (99.8f / 15.0f) + 3 * (99.8f / 28.8f) + 3 * (99.8f / 40.0f);
  const float tr = 15.0f + (15.0f + 0.71f * 13.8f) + (15.0f + 1.13f * 13.8f) + (15.0f + 1.13f * 11.2f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, tr + pts, calc::seqRemainS(m, 28.8f, seq, 4, 3, true, 0, NAN));
  // at the last item, 10 s into it; past its estimate it counts zero, never negative
  const float lastItem = 15.0f + 1.13f * 11.2f + 3 * (99.8f / 40.0f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, lastItem - 10.0f, calc::seqRemainS(m, 28.8f, seq, 4, 3, true, 3, 10.0f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calc::seqRemainS(m, 28.8f, seq, 4, 3, true, 3, 1000.0f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calc::seqRemainS(m, 28.8f, seq, 4, 3, true, 4, 0.0f));   // past the end
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.41f * 60.0f, calc::stopS(m, 60.0f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calc::pointS(m, 0.0f));
}
void test_drift_factor_brackets_and_fallbacks() {
  calc::RefSample r[] = {{900, 2.50f}, {700, 2.60f}, {1100, 2.55f}};   // unsorted: the mid point came in late
  calc::sortSamples(r, 3);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 700, r[0].tS); TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1100, r[2].tS);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.60f / 2.55f, calc::driftFactor(r, 3, 800));   // between 700 and 900
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.60f / 2.525f, calc::driftFactor(r, 3, 1000));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, calc::driftFactor(r, 1, 1000));                  // one sample: no correction
  TEST_ASSERT_EQUAL_FLOAT(1.0f, calc::driftFactor(r, 3, NAN));
  calc::RefSample z[] = {{0, 0.0f}, {10, 2.5f}};
  TEST_ASSERT_EQUAL_FLOAT(1.0f, calc::driftFactor(z, 2, 5));                      // no usable first reference
}

void test_wheel_circ_storable() {
  const float st = 0.3f, rel = 0.05f;
  TEST_ASSERT_FALSE(calc::wheelCircStorable(false, false, 0.0f, st, 1.524f, NAN, rel));     // not driven / lifted
  TEST_ASSERT_FALSE(calc::wheelCircStorable(true, true, 0.0f, st, 1.524f, NAN, rel));       // spin-down
  TEST_ASSERT_FALSE(calc::wheelCircStorable(true, false, 0.5f, st, 1.524f, NAN, rel));      // accelerating
  TEST_ASSERT_FALSE(calc::wheelCircStorable(true, false, NAN, st, 1.524f, NAN, rel));
  TEST_ASSERT_FALSE(calc::wheelCircStorable(true, false, 0.0f, st, 0.8485f, 1.524f, rel));  // the 1806 value
  TEST_ASSERT_FALSE(calc::wheelCircStorable(true, false, 0.0f, st, 0.3f, NAN, rel));        // implausible
  TEST_ASSERT_TRUE(calc::wheelCircStorable(true, false, 0.1f, st, 1.526f, 1.524f, rel));
  TEST_ASSERT_TRUE(calc::wheelCircStorable(true, false, 0.0f, st, 1.524f, NAN, rel));       // new wheel
}

// Long tire names: the time stamp must stay whole and the raw-log path must fit
// rawlog.cpp g_base[144]: "/vmrr/" + id + "/raw_" + id + "-b" + '\0' <= 144.
void test_run_id_length() {
  char b[64];
  const char* tire = "Continental Grand Prix 5000 S TR Tubeless Ready Black Edition";
  calc::runId(b, sizeof(b), tire, "28-622abcdefg", 1795871991u);
  TEST_ASSERT_TRUE(strlen(b) <= 63);
  const size_t L = strlen(b);
  TEST_ASSERT_EQUAL_STRING("2026-11-28-1319", b + L - 15);   // time complete at the end
  TEST_ASSERT_TRUE(b[L - 16] == '-' && b[L - 17] != '-');
  TEST_ASSERT_TRUE(6 + 63 + 5 + 63 + 2 + 1 <= 144);
  TEST_ASSERT_TRUE(6 + L + 5 + L + 2 + 1 <= 144);
  calc::runId(b, sizeof(b), "Schwalbe SX-R", "42-406", 1795871991u);
  TEST_ASSERT_EQUAL_STRING("schwalbe-sx-r-42-406-2026-11-28-1319", b);
}

// Pressure k of a series without a clock (review 2026-12-06): series id + "-p<k+1>", never
// "-p2-p3", and a 63-character id is cut so the suffix fits.
void test_series_stage_id() {
  char b[64];
  calc::seriesStageId(b, sizeof(b), "schwalbe-sx-r-42-406-2026-11-28-1319", 1);
  TEST_ASSERT_EQUAL_STRING("schwalbe-sx-r-42-406-2026-11-28-1319-p2", b);
  calc::seriesStageId(b, sizeof(b), "schwalbe-sx-r-42-406-2026-11-28-1319", 2);
  TEST_ASSERT_EQUAL_STRING("schwalbe-sx-r-42-406-2026-11-28-1319-p3", b);
  char longId[64]; memset(longId, 'a', 63); longId[63] = '\0';
  calc::seriesStageId(b, sizeof(b), longId, 7);
  TEST_ASSERT_EQUAL(63u, strlen(b));
  TEST_ASSERT_EQUAL_STRING("-p8", b + 60);
}

// PDF: a plateau without a valid point (100 km/h in run 2026-11-28-1709) put NaN into the
// chart path and broke the rest of page 1; the idle table needs post-only rows.
static bool pdfToString(void* ctx, const char* p, size_t n) { static_cast<std::string*>(ctx)->append(p, n); return true; }
static void fillRun(calc::report::Data& d) {
  using namespace calc::report;
  strcpy(d.id, "schwalbe-sx-r-42-406-2026-11-28-1709"); strcpy(d.url, "https://vmrr.de/logs/x");
  strcpy(d.tire, "Schwalbe SX-R"); strcpy(d.etrto, "42-406");
  d.loadKg = 49.8f; d.loadN = 488.4f; d.barCold = 4.12f; d.tTireWarm = 11.3f; d.refKmh = 28.8f;
  d.rDrum = 2.842f / (2.0f * static_cast<float>(M_PI)); d.uDrum = 2.842f; d.jDrum = 1.94f; d.uJRel = 0.05f; d.arm = 0.085f; d.npc = 23.696e-6f;
  d.a0 = 0.07136f; d.b0 = 0.0002505f; d.haveBase = true; d.a1 = 0.01547f; d.b1 = 0.00003745f; d.uWheel = 1.5159f; d.wheelUsed = true; d.jWheel = 0.0693f;
  d.uncK = 0.002f; d.uncArm = 0.0012f; d.uncN = 0.005f; d.uncP = 0.01f; d.uncBearing = 0.0065f; d.uncWheel = 0.035f;
  const float vs[5] = {15, 28.8f, 40, 60, 100}, cr[5] = {0.00478f, 0.00514f, 0.0053f, 0.00528f, NAN};
  for (int i = 0; i < 5; i++) {
    Pl& p = d.pl[d.plN++]; p = Pl();
    p.v = p.vNom = vs[i]; p.cCorr = cr[i]; p.froll = cr[i] * d.loadN; p.cRaw = cr[i] * 1.2f; p.m = 1.2f + 0.01f * vs[i];
    p.sd = i == 4 ? NAN : 0.004f; p.u = cr[i] * 0.038f; p.uA = 0.003f; p.uIdleRel = 0.008f; p.uSyncRel = NAN; p.uInertRel = 0.001f;
    p.n = i == 4 ? 0 : 3; p.all = 3; p.dof = 6;
    if (i == 4) { p.m = p.froll = p.cRaw = p.u = p.uA = NAN; }
  }
  for (int k = 0; k < 4; k++) for (int j = 0; j < 3; j++) {
    Pt& t = d.pt[d.ptN++]; t = Pt(); t.kind = MEAS; t.plateau = static_cast<uint8_t>(k); t.v = vs[k]; t.vSd = 0.02f;
    t.m = 1.2f + 0.01f * vs[k]; t.mInert = 0.01f; t.sd = 0.01f; t.ripple = 0.4f; t.bar = 4.15f; t.tTire = 11.8f; t.ok = true;
  }
  for (int k = 0; k < 4; k++) for (int j = 0; j < 2; j++) {   // idle only after the run (W02 case)
    Pt& t = d.pt[d.ptN++]; t = Pt(); t.kind = POST; t.plateau = static_cast<uint8_t>(k); t.v = vs[k]; t.m = 0.08f + 0.0001f * vs[k] * vs[k]; t.ok = true;
    t.vSd = t.mInert = t.sd = t.ripple = t.bar = t.tTire = NAN;
  }
  for (int j = 0; j < 3; j++) { Pt& t = d.pt[d.ptN++]; t = Pt(); t.kind = ANCHOR_PRE; t.v = 28.8f; t.m = 1.385f; t.ok = true; t.vSd = t.mInert = t.sd = t.ripple = t.bar = t.tTire = NAN; }
  for (int j = 0; j < 3; j++) { Pt& t = d.pt[d.ptN++]; t = Pt(); t.kind = ANCHOR_POST; t.v = 28.8f; t.m = 1.361f; t.ok = true; t.vSd = t.mInert = t.sd = t.ripple = t.bar = t.tTire = NAN; }
  for (int i = 0; i < 10; i++) { calc::report::Warm& w = d.warm[d.warmN++]; w.min = static_cast<uint8_t>(i + 1); w.m = 1.13f; w.p = 20.0f; w.crr = 0.0051f; w.bar = 4.15f; w.tTire = 11.5f; }
  strcpy(d.warn[d.warnN++], "W03 Point 78.6 km/h #3 invalid: net dv/dt 0.403 km/h/s");
}
static void checkPdf(const std::string& s) {
  TEST_ASSERT_TRUE(s.rfind("%PDF-1.4", 0) == 0);
  TEST_ASSERT_TRUE(s.find("nan") == std::string::npos);
  TEST_ASSERT_TRUE(s.find("inf") == std::string::npos);
  TEST_ASSERT_TRUE(s.find("/Count 2") != std::string::npos);
  const size_t sx = s.rfind("startxref\n");
  TEST_ASSERT_TRUE(sx != std::string::npos);
  const unsigned long off = strtoul(s.c_str() + sx + 10, nullptr, 10);
  TEST_ASSERT_TRUE(s.compare(off, 4, "xref") == 0);
}
void test_pdf_plateau_without_result() {
  static calc::report::Data d; d = calc::report::Data(); fillRun(d);
  std::string s;
  TEST_ASSERT_TRUE(calc::report::write(d, pdfToString, &s));
  checkPdf(s);
  TEST_ASSERT_TRUE(s.find("(100.0)") != std::string::npos);   // the empty plateau still listed
}
void test_pdf_all_nan_does_not_crash() {
  static calc::report::Data d; d = calc::report::Data();
  d.plN = 2; d.pl[0] = calc::report::Pl(); d.pl[1] = calc::report::Pl();
  for (int i = 0; i < 2; i++) { calc::report::Pl& p = d.pl[i];
    p.v = p.vNom = p.m = p.sd = p.froll = p.cRaw = p.cCorr = p.u = p.uA = p.uIdleRel = p.uSyncRel = p.uInertRel = NAN; }
  std::string s;
  calc::report::write(d, pdfToString, &s);
  checkPdf(s);
}

// Load arm on its stop (calc/armcheck.h, 2026-11-29): numbers of run 2026-11-29-1615.
void test_sealant_j() {
  // 30 ml in a 28-622: ring at r = 0.311 + 0.028 - SEALANT_CASING_M
  const double r = 0.339 - SEALANT_CASING_M;
  TEST_ASSERT_FLOAT_WITHIN(1e-7, 30e-6 * SEALANT_DENSITY_KG_M3 * r * r, calc::arm::sealantJ(30, 28, 622));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calc::arm::sealantJ(0, 28, 622));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calc::arm::sealantJ(30, 0, 622));
}

void test_arm_ratio_free_and_on_stop() {
  calc::ArmBlock b;
  for (int k = 0; k < 100; k++) b.add(1.07f + (k % 2 ? 0.08f : -0.08f), 2.85f);   // freed: M 1.07, kt*I 1.109
  const float r = b.ratio(0.389f, 2.0f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.965f, r);
  TEST_ASSERT_TRUE(calc::armRatioOk(r, 0.90f, 1.25f));
  TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.0804f, b.sd());
  b.reset();
  for (int k = 0; k < 100; k++) b.add(0.92f, 2.93f);                              // on the stop: 0.81
  TEST_ASSERT_FALSE(calc::armRatioOk(b.ratio(0.389f, 2.0f), 0.90f, 1.25f));
}
void test_arm_ratio_low_current_not_judged() {
  calc::ArmBlock b;
  for (int k = 0; k < 10; k++) b.add(0.10f, 0.5f);                                // no-load: too little current
  TEST_ASSERT_TRUE(std::isnan(b.ratio(0.389f, 2.0f)));
  TEST_ASSERT_TRUE(calc::armRatioOk(b.ratio(0.389f, 2.0f), 0.90f, 1.25f));
  calc::ArmBlock e;
  TEST_ASSERT_TRUE(std::isnan(e.ratio(0.389f, 2.0f)));
}

// Load-cell rate watch (calc/ratewatch.h, 2026-12-23): 83.8 values/s measured at calibration, 0.95.
void test_airspybook() {
  using calc::AirBook; using calc::AirKnown;
  AirBook a;
  a.seen("AIRSPY-1", 1000, 90, 4.5f);
  a.seen("AIRSPY-2", 2000, NAN, NAN);
  TEST_ASSERT_EQUAL(2, a.count());
  a.seen("AIRSPY-1", 3000, NAN, 4.2f);          // NAN keeps the battery
  TEST_ASSERT_EQUAL_FLOAT(90, a.e[a.find("AIRSPY-1")].batt);
  TEST_ASSERT_EQUAL_FLOAT(4.2f, a.e[a.find("AIRSPY-1")].bar);
  TEST_ASSERT_TRUE(a.forget("AIRSPY-2", 2500));
  TEST_ASSERT_FALSE(a.forget("AIRSPY-2", 2600));  // already gone
  TEST_ASSERT_EQUAL(1, a.count());
  // the other medium missed the delete: the merge keeps it deleted
  AirBook b; b.seen("AIRSPY-2", 2000, 50, 3.0f); b.seen("AIRSPY-3", 4000, 70, NAN);
  TEST_ASSERT_TRUE(a.merge(b));
  TEST_ASSERT_FALSE(a.e[a.find("AIRSPY-2")].shown());
  TEST_ASSERT_TRUE(a.e[a.find("AIRSPY-3")].shown());
  TEST_ASSERT_FALSE(a.merge(b));                  // nothing new
  // connected again after the delete: back
  a.seen("AIRSPY-2", 5000, NAN, NAN);
  TEST_ASSERT_TRUE(a.e[a.find("AIRSPY-2")].shown());
  // a file line round trip
  char l[160]; AirKnown k;
  calc::airLine(a.e[a.find("AIRSPY-1")], l, sizeof(l));
  TEST_ASSERT_TRUE(calc::airParse(l, k));
  TEST_ASSERT_EQUAL_STRING("AIRSPY-1", k.name);
  TEST_ASSERT_EQUAL_UINT32(3000, k.last);
  TEST_ASSERT_EQUAL_FLOAT(90, k.batt);
  TEST_ASSERT_FLOAT_WITHIN(0.005f, 4.2f, k.bar);
  TEST_ASSERT_FALSE(calc::airParse(calc::AIRBOOK_HEAD, k));
  TEST_ASSERT_TRUE(calc::airParse("AIRSPY-9,10,x,,,0", k));
  TEST_ASSERT_TRUE(std::isnan(k.batt) && std::isnan(k.bar));
  // full: a tombstone gives way first, then the oldest
  AirBook f; char n[24];
  for (int i = 0; i < AIRSPY_BOOK_MAX; i++) { snprintf(n, sizeof(n), "AIRSPY-%d", i); f.seen(n, 100 + i, NAN, NAN); }
  f.forget("AIRSPY-5", 1000);
  f.seen("AIRSPY-new", 2000, NAN, NAN);
  TEST_ASSERT_EQUAL(-1, f.find("AIRSPY-5"));
  f.seen("AIRSPY-new2", 2001, NAN, NAN);
  TEST_ASSERT_EQUAL(-1, f.find("AIRSPY-0"));
  TEST_ASSERT_EQUAL(AIRSPY_BOOK_MAX, f.count());
}

void test_ratewatch() {
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 83.8f, calc::rateRef(83.8f, 80.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 80.0f, calc::rateRef(NAN, 80.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 80.0f, calc::rateRef(41.0f, 80.0f));   // calibrated with a slow loop: nominal
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 83.8f, calc::rateOf(838, 10000));
  TEST_ASSERT_TRUE(std::isnan(calc::rateOf(5, 0)));
  TEST_ASSERT_FALSE(calc::rateLow(80.0f, 83.8f, 0.95f));   // 79.6 is the limit
  TEST_ASSERT_TRUE(calc::rateLow(79.0f, 83.8f, 0.95f));
  TEST_ASSERT_FALSE(calc::rateLow(NAN, 83.8f, 0.95f));
  calc::RateWatch w;
  TEST_ASSERT_FALSE(w.add(83.7f, 83.8f, 0.95f, 6, "webui", 3));
  TEST_ASSERT_TRUE(w.add(60.0f, 90.0f, 0.95f, 40, "run", 35));    // first low point: warn; the first ref stays
  TEST_ASSERT_FALSE(w.add(55.0f, 83.8f, 0.95f, 30, "state", 20)); // second: counted only
  TEST_ASSERT_FALSE(w.add(NAN, 83.8f, 0.95f, 90, "x", 90));       // not judged, not counted
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 83.8f, w.ref);
  TEST_ASSERT_EQUAL_UINT16(3, w.n);
  TEST_ASSERT_EQUAL_UINT16(2, w.lowN);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 55.0f, w.spsMin);
  TEST_ASSERT_EQUAL_UINT32(40, w.loopMaxMs);
  TEST_ASSERT_EQUAL_UINT32(35, w.sectMaxMs);
  TEST_ASSERT_EQUAL_STRING("run", w.sect);
}

// Drum marks with missed pulses (calc/markspeed.h): spacings of run 2026-11-29-1857, 28.8 km/h.
// Idle loss from a coast-down (calc/coastfit.h): drum 2.0 lifted as measured live 2026-12-07
// (raw_2026-12-07-232834: -dw/dt = 0.0577 + 0.0039 w + 0.00005 w^2 rad/s^2, J 1.6), 28.8 down to
// 8 km/h, marks every 0.02 s. The fitted a0 + b0 w^2 gives the loss within 5 % over that range.
// Learning a drum by itself (calc/drumlearn.h): three run-ups, relay stops between, the last coasts.
void test_drum_learn() {
  const calc::DrumLearnCfg c{28.8f, 16.0f, 0.1f, 400.0f, 3};
  calc::DrumLearn l;
  calc::DrumLearnIn in{0.1f, 0.0f, true, false, 0.0f, 0, false};
  l.start(in);
  int drives = 0, stops = 0, coasts = 0;
  for (int k = 0; k < 20000 && l.active(); k++) {
    const calc::DrumLearn::Cmd cmd = l.step(c, in);
    if (cmd == calc::DrumLearn::DRIVE) { drives++; in.running = true; in.target = 28.8f; in.still = false; in.kmh = 28.8f; }
    if (cmd == calc::DrumLearn::STOP)  { stops++;  in.running = false; in.target = 0.0f; }
    if (cmd == calc::DrumLearn::COAST) { coasts++; in.running = false; in.target = 0.0f; }
    if (in.running && l.phase == calc::DrumLearn::UP && k % 100 == 50) in.jFits++;   // a JFit now and then
    if (!in.running && !in.still) { in.kmh -= 0.5f; if (in.kmh < 1.0f) { in.kmh = 0.0f; in.still = true; } }
  }
  TEST_ASSERT_EQUAL_INT(calc::DrumLearn::DONE, l.phase);
  TEST_ASSERT_EQUAL_INT(3, drives); TEST_ASSERT_EQUAL_INT(2, stops); TEST_ASSERT_EQUAL_INT(1, coasts);
  // A STOP by hand while it runs up ends it.
  calc::DrumLearn m; calc::DrumLearnIn j{0.1f, 0.0f, true, false, 0.0f, 0, false};
  m.start(j);
  m.step(c, j); j.running = true; j.target = 28.8f; m.step(c, j);
  j.running = false; m.step(c, j);
  TEST_ASSERT_EQUAL_INT(calc::DrumLearn::ABORTED, m.phase);
  TEST_ASSERT_EQUAL_STRING("stopped", m.why);
  // One run-up (DRUMLEARN_RUNS 1): drive, then coast, no relay stop.
  const calc::DrumLearnCfg c1{28.8f, 16.0f, 0.1f, 400.0f, 1};
  calc::DrumLearn o; calc::DrumLearnIn i1{0.1f, 0.0f, true, false, 0.0f, 0, false};
  o.start(i1);
  drives = stops = coasts = 0;
  for (int k = 0; k < 20000 && o.active(); k++) {
    const calc::DrumLearn::Cmd cmd = o.step(c1, i1);
    if (cmd == calc::DrumLearn::DRIVE) { drives++; i1.running = true; i1.target = 28.8f; i1.still = false; i1.kmh = 28.8f; }
    if (cmd == calc::DrumLearn::STOP)  stops++;
    if (cmd == calc::DrumLearn::COAST) { coasts++; i1.running = false; i1.target = 0.0f; }
    if (i1.running && k % 100 == 50) i1.jFits++;
    if (!i1.running && !i1.still) { i1.kmh -= 0.5f; if (i1.kmh < 1.0f) { i1.kmh = 0.0f; i1.still = true; } }
  }
  TEST_ASSERT_EQUAL_INT(calc::DrumLearn::DONE, o.phase);
  TEST_ASSERT_EQUAL_INT(1, drives); TEST_ASSERT_EQUAL_INT(0, stops); TEST_ASSERT_EQUAL_INT(1, coasts);
}

// Wheel lift relays (calc/lift.h): never both, a pause between directions, done by the clock.
void test_lift() {
  const calc::LiftCfg c{3.0f, 300};
  calc::Lift l;
  uint32_t t = 1000;
  auto run = [&](uint32_t until) { for (; t < until; t += 10) { l.step(c, t); TEST_ASSERT_FALSE(l.relUp && l.relDown); } };
  l.command(calc::Lift::RAISE, t);
  TEST_ASSERT_EQUAL_INT(calc::Lift::RAISING, l.pos);
  run(1500); TEST_ASSERT_TRUE(l.relUp);
  run(5000); TEST_ASSERT_FALSE(l.relUp); TEST_ASSERT_EQUAL_INT(calc::Lift::UP, l.pos);   // 3 s after it pulled in
  TEST_ASSERT_UINT32_WITHIN(10, 3000, l.runMs(t));
  l.command(calc::Lift::RAISE, t); run(5500); TEST_ASSERT_FALSE(l.relUp);                // already up: nothing
  // Lowering, reversed half-way: the down relay drops, the up relay only after the pause.
  l.command(calc::Lift::LOWER, t); run(6000); TEST_ASSERT_TRUE(l.relDown);
  l.command(calc::Lift::RAISE, t); TEST_ASSERT_FALSE(l.relDown);
  const uint32_t rev = t;
  while (!l.relUp) { l.step(c, t); TEST_ASSERT_FALSE(l.relDown); t += 10; }
  TEST_ASSERT_TRUE(t - rev >= 300);
  // Stopped half-way: position unknown, relays released.
  l.command(calc::Lift::STOP, t); run(t + 100);
  TEST_ASSERT_EQUAL_INT(calc::Lift::HALTED, l.pos); TEST_ASSERT_FALSE(l.relUp || l.relDown);
}

void test_marks_from_motor() {
  TEST_ASSERT_EQUAL_UINT8(8, calc::marksPerRevFromMotor(160, 20.0, 0.02f, 2, 32));
  TEST_ASSERT_EQUAL_UINT8(6, calc::marksPerRevFromMotor(121, 20.1, 0.02f, 2, 32));
  TEST_ASSERT_EQUAL_UINT8(0, calc::marksPerRevFromMotor(150, 20.0, 0.02f, 2, 32));   // 7.5: pulses missing
  TEST_ASSERT_EQUAL_UINT8(0, calc::marksPerRevFromMotor(20, 20.0, 0.02f, 2, 32));    // 1: below the range
  TEST_ASSERT_EQUAL_UINT8(0, calc::marksPerRevFromMotor(10, 0.0, 0.02f, 2, 32));
}

void test_coast_fit() {
  const float J = 1.6f, R = 2.934f / (2.0f * 3.14159265f), dt = 0.02f;
  calc::CoastFit f;
  float w = 28.8f / 3.6f / R;
  while (w * R * 3.6f > 8.0f) {
    f.step(w, dt, J, 2.0f);
    w -= (0.0577f + 0.0039f * w + 0.00005f * w * w) * dt;
  }
  float a0 = NAN, b0 = NAN;
  TEST_ASSERT_TRUE(f.fit(a0, b0, 5, 40.0f));
  for (float kmh = 10.0f; kmh <= 28.8f; kmh += 6.0f) {
    const float wk = kmh / 3.6f / R, m = J * (0.0577f + 0.0039f * wk + 0.00005f * wk * wk);
    TEST_ASSERT_FLOAT_WITHIN(0.05f * m, m, a0 + b0 * wk * wk);
  }
  calc::CoastFit g;   // too short a coast-down: no fit
  for (int k = 0; k < 300; k++) g.step(10.0f - 0.01f * k, dt, J, 2.0f);
  TEST_ASSERT_FALSE(g.fit(a0, b0, 5, 40.0f));
}

void test_mark_span_count() {
  TEST_ASSERT_EQUAL_UINT8(8, calc::markSpanCount(370000.0f, 8, 1000000.0f));    // 28.8 km/h: whole revolution
  TEST_ASSERT_EQUAL_UINT8(8, calc::markSpanCount(1000000.0f, 8, 1000000.0f));
  TEST_ASSERT_EQUAL_UINT8(2, calc::markSpanCount(3500000.0f, 8, 1000000.0f));   // 3 km/h
  TEST_ASSERT_EQUAL_UINT8(1, calc::markSpanCount(20000000.0f, 8, 1000000.0f));
}

// Relay braking from 4 km/h, drum 2.0, marks of raw_2026-12-07-234225 (s): the speed as speed.cpp
// takes it, every 0.3 s, never rises by more than the spacing scatter (before: 3.8 2.9 3.4 2.2 3.1 ...).
void test_mark_speed_braking() {
  const double m[] = {106.192, 106.409, 106.626, 106.861, 107.107, 107.369, 107.648, 107.933, 108.239, 108.571, 108.916, 109.300,
                      109.719, 110.185, 110.706, 111.274, 111.930, 112.728, 113.695, 114.854, 116.170, 117.683, 119.438, 121.501};
  const int n = sizeof(m) / sizeof(m[0]);
  float last = 1e9f;
  for (double t = 108.3; t < 121.5; t += 0.3) {
    int c = 0;
    while (c < n && m[c] <= t) c++;            // marks so far
    const float span = static_cast<float>((m[c - 1] - m[c - 9]) * 1e6);
    const uint8_t k = calc::markSpanCount(span, 8, 1000000.0f);
    const float rev = static_cast<float>((m[c - 1] - m[c - 1 - k]) * 1e6) * 8 / k;
    const float r = calc::markRevOverdueUs(rev, static_cast<float>((t - m[c - 1]) * 1e6), 8, 0.05f);
    const float kmh = 2.934f / (r * 1e-6f) * 3.6f;
    char msg[48]; snprintf(msg, sizeof msg, "t %.1f: %.2f after %.2f", t, kmh, last);
    TEST_ASSERT_TRUE_MESSAGE(kmh <= last * 1.03f, msg);   // magnet spacing scatters -2.6 to +2.0 %
    last = kmh;
  }
}

void test_mark_rev_overdue() {
  // 2.2 km/h on U 2.842 m: one revolution 4.65 s, a mark every 581 ms
  const float rev = 4650000.0f;
  // next mark not yet due, or only a little late (uneven marks, within tol): unchanged
  TEST_ASSERT_FLOAT_WITHIN(1.0f, rev, calc::markRevOverdueUs(rev, 300000.0f, 8, 0.05f));
  TEST_ASSERT_FLOAT_WITHIN(1.0f, rev, calc::markRevOverdueUs(rev, 600000.0f, 8, 0.05f));
  // 1 s overdue: at most one spacing per 1 s -> revolution 8 s / 1.05, speed falls smoothly
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 8000000.0f / 1.05f, calc::markRevOverdueUs(rev, 1000000.0f, 8, 0.05f));
  // monotonic in the age
  TEST_ASSERT_TRUE(calc::markRevOverdueUs(rev, 1500000.0f, 8, 0.05f) > calc::markRevOverdueUs(rev, 1000000.0f, 8, 0.05f));
}

void test_mark_rev_missed_pulses() {
  // all 9 pulses: span = one revolution 355 ms, median regular 44.2 ms -> span kept
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 355000.0f, calc::markRevUs(355000.0f, 44200.0f, 8, 0.05f));
  // intermediate pulse missing: 9 spacings cover 1 rev + 1 sector (399 ms) -> median * 8
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 353600.0f, calc::markRevUs(399400.0f, 44200.0f, 8, 0.05f));
  // pattern not locked yet (8 of 9 pulses): span short by one spacing -> median * 8
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 353600.0f, calc::markRevUs(310800.0f, 44200.0f, 8, 0.05f));
  // no median yet: span as it is
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 310800.0f, calc::markRevUs(310800.0f, 0.0f, 8, 0.05f));
}
void test_mark_echo_ref_capped() {
  TEST_ASSERT_EQUAL_UINT32(44000, calc::markEchoRef(0, 44000, 150));
  // a 132 ms gap after 44 ms spacings: reference 66 ms, so the next real mark (45 ms > 35 % of 66) passes
  const uint32_t r = calc::markEchoRef(44000, 132000, 150);
  TEST_ASSERT_EQUAL_UINT32(66000, r);
  TEST_ASSERT_TRUE(45000 >= r / 100 * 35);
  TEST_ASSERT_EQUAL_UINT32(22000, calc::markEchoRef(44000, 22000, 150));   // shrinking: follows at once
}

// One-speed idle-loss pre-run (calc/loss.h): run schwalbe-sx-r-42-406-2026-11-29-1911, two points at 28.86 km/h.
void test_idle_one_speed() {
  const float v[] = {28.86f, 28.87f, NAN}, m[] = {0.13432f, 0.1360f, 0.5f};
  float a0 = NAN, kmh = NAN;
  TEST_ASSERT_TRUE(calc::idleOneSpeed(v, m, 3, 1.0f, a0, kmh));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.13516f, a0);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 28.865f, kmh);
  const float v2[] = {15.0f, 28.8f}, m2[] = {0.08f, 0.13f};
  TEST_ASSERT_FALSE(calc::idleOneSpeed(v2, m2, 2, 1.0f, a0, kmh));   // two speeds: the A0/B0 fit's job
  TEST_ASSERT_FALSE(calc::idleOneSpeed(v2, m2, 0, 1.0f, a0, kmh));
}

// Welch-Satterthwaite (calc/linfit.h nuEff, 2026-11-30): with only type A, nu_eff = nu (u/uA)^4;
// a remounting share with one degree of freedom pulls it down.
void test_nu_eff() {
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 2.0f, calc::nuEff(0.01f, 0.01f, 2));
  TEST_ASSERT_FLOAT_WITHIN(1e-2f, 32.0f, calc::nuEff(0.02f, 0.01f, 2));
  // u 2 %, uA 0.1 % (nu 2), uR 1.15 % (nu 1): (2/1.15)^4 = 9.15
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 9.15f, calc::nuEff(0.02f, 0.001f, 2, 0.0115f, 1));
  TEST_ASSERT_TRUE(std::isnan(calc::nuEff(0.02f, 0.0f, 0)));
}

// IMU pendulum (2026-12-02): a damped pendulum whose period grows with the amplitude
// (theta'' = -w0^2 sin theta - 2 zeta w0 theta'), sampled at the IMU rate with a gyro offset
// and noise; the detector plus fitT0 must give the small-amplitude period.
static void simPendulum(float biasRad, std::vector<calc::pend::Cycle>& out, calc::pend::Detector& d) {
  const double T0 = 2.4, w0 = 2 * M_PI / T0, zeta = 0.004, h = 1e-4, ts = 1.0 / PEND_ODR_HZ;
  double th = 30 * M_PI / 180, om = 0, t = 0, next = 0;
  unsigned seed = 1;
  auto f = [&](double a, double b) { return -w0 * w0 * std::sin(a) - 2 * zeta * w0 * b; };
  while (t < 240) {
    if (t >= next) {
      seed = seed * 1103515245u + 12345u;
      const float noise = (static_cast<int>((seed >> 16) % 2001) - 1000) * 1e-5f;   // +-0.01 rad/s
      calc::pend::Cycle c;
      if (d.feed(t + ((seed >> 8) % 100) * 1e-6, static_cast<float>(om) + biasRad + noise, c)) out.push_back(c);
      next += ts;
    }
    const double k1a = om, k1b = f(th, om), k2a = om + h / 2 * k1b, k2b = f(th + h / 2 * k1a, om + h / 2 * k1b);
    const double k3a = om + h / 2 * k2b, k3b = f(th + h / 2 * k2a, om + h / 2 * k2b), k4a = om + h * k3b, k4b = f(th + h * k3a, om + h * k3b);
    th += h / 6 * (k1a + 2 * k2a + 2 * k3a + k4a); om += h / 6 * (k1b + 2 * k2b + 2 * k3b + k4b); t += h;
  }
}
void test_pendulum_t0() {
  const double Td = 2.4 / std::sqrt(1 - 0.004 * 0.004);
  for (float bias : {0.0f, 0.02f}) {
    calc::pend::Detector d; d.setBias(0);   // the 0.02 rad/s offset is left in: the up/down mean copes
    std::vector<calc::pend::Cycle> cy;
    simPendulum(bias, cy, d);
    TEST_ASSERT_TRUE(cy.size() > 80);
    TEST_ASSERT_FLOAT_WITHIN(3.0f, 58.5f, cy[0].pp);               // starts near 60 deg end to end, decaying
    const auto r = calc::pend::fitT0(cy.data(), static_cast<int>(cy.size()));
    TEST_ASSERT_TRUE(r.extrap);
    TEST_ASSERT_FLOAT_WITHIN(Td * 5e-4, Td, r.T0);                 // within 0.05 %
    TEST_ASSERT_TRUE(cy[1].T > Td * 1.01f);                         // the wide swings are slower
  }
}
// Measurement from step 1 (2026-12-15): the simulated swings, clean, end in P_DONE with the right T0; a
// swaying swing in the middle throws the measurement away and it starts over.
void test_pendulum_auto() {
  const double Td = 2.4 / std::sqrt(1 - 0.004 * 0.004);
  calc::pend::Detector d; d.setBias(0);
  std::vector<calc::pend::Cycle> cy;
  simPendulum(0.0f, cy, d);
  for (auto& c : cy) c.sway = 0.05f;
  calc::pend::Auto a; a.start(0);
  int n = 0;
  while (n < static_cast<int>(cy.size()) && a.phase() != calc::pend::P_DONE && a.phase() != calc::pend::P_FAIL) a.feed(cy.data(), ++n);
  TEST_ASSERT_EQUAL(calc::pend::P_DONE, a.phase());
  TEST_ASSERT_TRUE(n < static_cast<int>(cy.size()));                  // stopped by itself before the swing died out
  TEST_ASSERT_TRUE(a.fit().u <= PEND_DONE_REL_U * a.fit().T0);
  TEST_ASSERT_FLOAT_WITHIN(Td * 1e-3, Td, a.fit().T0);
  // single unclean swings while measuring are only left out (a push by hand); PEND_BAD_RESTART in a row start over
  for (auto& c : cy) c.why = 0;
  calc::pend::Auto b; b.start(0);
  int k = 0;
  while (b.phase() != calc::pend::P_MEAS) b.feed(cy.data(), ++k);
  cy[k].sway = 1.0f;
  TEST_ASSERT_TRUE(b.feed(cy.data(), ++k) == calc::pend::Fault::Sway);
  TEST_ASSERT_EQUAL(calc::pend::P_MEAS, b.phase());
  cy[k].pp *= 1.5f;
  TEST_ASSERT_TRUE(b.feed(cy.data(), ++k) == calc::pend::Fault::Pushed);
  TEST_ASSERT_EQUAL(calc::pend::P_MEAS, b.phase());
  const int first = b.first();
  while (k < static_cast<int>(cy.size()) && b.phase() != calc::pend::P_DONE) b.feed(cy.data(), ++k);
  TEST_ASSERT_EQUAL(calc::pend::P_DONE, b.phase());
  TEST_ASSERT_EQUAL(first, b.first());                                 // kept going, not started over
  TEST_ASSERT_TRUE(b.ready());
  TEST_ASSERT_FLOAT_WITHIN(Td * 1e-3, Td, b.fit().T0);
  calc::pend::Auto r; r.start(0);
  for (auto& c : cy) c.why = 0;
  k = 0;
  while (r.phase() != calc::pend::P_MEAS) r.feed(cy.data(), ++k);
  for (int i = 0; i < PEND_BAD_RESTART; i++) { cy[k].sway = 1.0f; r.feed(cy.data(), ++k); }
  TEST_ASSERT_EQUAL(calc::pend::P_WAIT, r.phase());
}
// Arm pendulum (2026-12-16): a damped physical pendulum (theta'' = -w0^2 sin theta - 2 zeta w0 theta') whose magnet
// passes a Hall with hysteresis (on within 2.0 deg, off beyond 2.6 deg), 0.5 deg off the rest position, plus a few
// spikes; passes, swings and the shared measurement must give the small-amplitude period and about the Hall zone.
static void simArm(std::vector<calc::pend::Cycle>& out, calc::pend::Auto* a = nullptr) {
  const double T0 = 1.8, w0 = 2 * M_PI / T0, zeta = 0.004, h = 2e-5, off = 0.5 * M_PI / 180, aOn = 2.0 * M_PI / 180, aOff = 2.6 * M_PI / 180;
  double th = 25 * M_PI / 180, om = 0, t = 0;
  bool low = false;
  calc::arm::PassFinder pf; calc::arm::Swings sw;
  auto f = [&](double x, double v) { return -w0 * w0 * std::sin(x) - 2 * zeta * w0 * v; };
  auto onPass = [&](double tc, double tau) {
    calc::pend::Cycle c;
    if (!sw.feed(tc, tau, c)) return;
    out.push_back(c);
    if (a) a->feed(out.data(), static_cast<int>(out.size()));
  };
  double tc, tau;
  int spikes = 0;
  while (t < 120) {
    const double d = std::fabs(th - off);
    const bool now = low ? d < aOff : d < aOn;
    if (now != low) { low = now; if (pf.feed(t, low, tc, tau)) onPass(tc, tau); }
    if (std::fmod(t, 7.0) < h && t > 1) {   // a spike of 5 us every 7 s, at the sensor or away from it
      if (pf.feed(t + 1e-6, !low, tc, tau)) onPass(tc, tau);
      if (pf.feed(t + 6e-6, low, tc, tau)) onPass(tc, tau);
      spikes++;
    }
    if (pf.tick(t, tc, tau)) onPass(tc, tau);
    const double k1a = om, k1b = f(th, om), k2a = om + h / 2 * k1b, k2b = f(th + h / 2 * k1a, om + h / 2 * k1b);
    const double k3a = om + h / 2 * k2b, k3b = f(th + h / 2 * k2a, om + h / 2 * k2b), k4a = om + h * k3b, k4b = f(th + h * k3a, om + h * k3b);
    th += h / 6 * (k1a + 2 * k2a + 2 * k3a + k4a); om += h / 6 * (k1b + 2 * k2b + 2 * k3b + k4b); t += h;
  }
  TEST_ASSERT_TRUE(spikes > 10);
}
void test_armpend_t0() {
  const double Td = 1.8 / std::sqrt(1 - 0.004 * 0.004);
  std::vector<calc::pend::Cycle> cy;
  simArm(cy);
  TEST_ASSERT_TRUE(cy.size() > 50);
  TEST_ASSERT_TRUE(cy[1].T > Td * 1.005f);                           // the wide swings are slower
  for (size_t i = 1; i < cy.size(); i++) TEST_ASSERT_FLOAT_WITHIN(Td * 0.02, Td, cy[i].T);   // no spike split a pass
  const auto r = calc::pend::fitT0(cy.data(), static_cast<int>(cy.size()), calc::arm::LIMITS);
  TEST_ASSERT_TRUE(r.extrap);
  TEST_ASSERT_FLOAT_WITHIN(Td * 3e-4, Td, r.T0);                     // within 0.03 %
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 2.3f, calc::arm::alphaDeg(r));       // about half the Hall zone
  // the measurement stops by itself with the right T0
  std::vector<calc::pend::Cycle> c2; c2.reserve(400);
  calc::pend::Auto a(calc::arm::LIMITS); a.start(0);
  simArm(c2, &a);
  TEST_ASSERT_TRUE(a.ready());
  TEST_ASSERT_FLOAT_WITHIN(Td * 1e-3, Td, a.fit().T0);
}
// Amplitude from the time at the sensor: theta0 / alpha = 1 / sin(pi tau / T); J of arm and wheel; the wheel's
// imbalance (torque +-d in the two valve positions) cancels in the 1/T^2 mean.
void test_armpend_j() {
  TEST_ASSERT_FLOAT_WITHIN(1e-9, 2.0, calc::arm::Swings::ampRel(1.0 / 6.0 * 2.0, 2.0));   // sin(pi/6) = 1/2
  TEST_ASSERT_EQUAL_FLOAT(1.0f, static_cast<float>(calc::arm::Swings::ampRel(1.5, 2.0)));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f * 9.80665f * 0.1f, calc::arm::torqueNm(500.0f, 0.1f));
  TEST_ASSERT_TRUE(std::isnan(calc::arm::torqueNm(1.0f, 0.1f)));
  const float M = 1.0f, Jarm = calc::arm::inertia(M, 1.0f), Jw = 0.05f, d = 0.03f;
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f / (4 * M_PI * M_PI), Jarm);
  const float Ta = 2 * M_PI * std::sqrt((Jarm + Jw) / (M + d)), Tb = 2 * M_PI * std::sqrt((Jarm + Jw) / (M - d));
  const calc::arm::WheelJ w = calc::arm::wheelJ(M, 1.0f, 0.0005f, Ta, 0.0005f, Tb, 0.0005f);
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, Jw, w.J);
  TEST_ASSERT_TRUE(w.u > 0 && w.u < 0.001f);
  TEST_ASSERT_TRUE(std::isnan(calc::arm::wheelJ(M, 1.0f, 0.0f, Ta, 0.0f, NAN, 0.0f).J));
}
void test_pendulum_swingstats() {
  calc::pend::SwingStats s;
  const float a[3] = {0, 0, 9.81f};
  for (int i = 0; i < 130; i++) {
    const float wz = 0.3f * std::sin(2 * M_PI * i / 130.0), g[3] = {0.08f, -0.05f, wz + 0.04f};
    s.add(g, calc::pend::verticalRate(g, a));
  }
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, s.sway());
  TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.04f, s.meanVertical());
  calc::pend::SwingStats w;   // real sway: rate about x half the vertical one
  for (int i = 0; i < 130; i++) {
    const float wz = 0.3f * std::sin(2 * M_PI * i / 130.0), g[3] = {0.5f * wz, 0, wz};
    w.add(g, calc::pend::verticalRate(g, a));
  }
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, w.sway());
}
void test_pendulum_packet() {
  calc::pend::Raw in[3] = {{0, {1, -2, 3}, {-4, 5, -32768}}, {0, {7, 8, 9}, {10, 11, 32767}}, {0, {0, 0, 0}, {0, 0, 0}}};
  in[0].us = 4294967196u; in[1].us = in[0].us + 9615u; in[2].us = in[1].us + 9615u;   // across the micros() wrap
  uint8_t p[PEND_PKT_HDR + 3 * PEND_SAMPLE_BYTES];
  TEST_ASSERT_EQUAL(sizeof(p), calc::pend::encode(p, 513, in, 3));
  calc::pend::Raw out[4]; uint16_t seq = 0;
  TEST_ASSERT_EQUAL(3, calc::pend::decode(p, sizeof(p), seq, out, 4));
  TEST_ASSERT_EQUAL(513, seq);
  for (int i = 0; i < 3; i++) { TEST_ASSERT_EQUAL_UINT32(in[i].us, out[i].us); TEST_ASSERT_EQUAL(in[i].g[1], out[i].g[1]); TEST_ASSERT_EQUAL(in[i].a[2], out[i].a[2]); }
  TEST_ASSERT_EQUAL(-1, calc::pend::decode(p, sizeof(p) - 1, seq, out, 4));
  TEST_ASSERT_EQUAL(-1, calc::pend::decode(p, sizeof(p), seq, out, 2));
}
void test_pendulum_still() {
  calc::pend::StillTracker st; bool got = false;
  for (int i = 0; i < 400; i++) got |= st.feed(i * 0.01, 0.05f + ((i % 3) - 1) * 0.005f);
  TEST_ASSERT_TRUE(got); TEST_ASSERT_TRUE(st.still());
  TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.05f, st.mean());
  st.feed(4.01, 0.5f);
  TEST_ASSERT_FALSE(st.still());
}
void test_pendulum_vertical() {
  const float g[3] = {0.1f, 0.2f, 1.0f}, a1[3] = {0, 0, 9.8f}, a2[3] = {0, 0, -1};
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, calc::pend::verticalRate(g, a1));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, -1.0f, calc::pend::verticalRate(g, a2));
}

// Request lines of the firmware update over WLAN (ota.h).
static void test_accel() {
  // kt 0.389 Nm/A, arm 0.084 m: 5 A = 23.2 N + preload 9.8
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 33.0f, calc::accelForceN(25.0f, -5.0f, 0.389f, 0.084f, 9.8f));   // on the stop: motor wins
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 36.0f, calc::accelForceN(36.0f, 5.0f, 0.389f, 0.084f, 9.8f));    // normal: cell above kt·I
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 33.0f, calc::accelForceN(NAN, 5.0f, 0.389f, 0.084f, 9.8f));      // uncalibrated
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, calc::supplyHeadroom(35.0f, 35.0f, 33.0f));              // at the soft voltage
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, -1.0f, calc::supplyHeadroom(33.0f, 35.0f, 33.0f));             // at the hold voltage
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.5f, calc::supplyHeadroom(40.0f, 35.0f, 33.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, calc::accelHeadroom(20.0f, 40.0f, 2.5f));                // force nearer
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.25f, calc::accelHeadroom(20.0f, 40.0f, -0.25f));            // supply past soft
  calc::LimCtl l; l.reset(2.0f);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.0f, l.step(0.5f, false, 0.1f, 1.0f, 5.0f, 4.0f));            // not limiting: no windup
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.2f, l.step(0.5f, true, 0.1f, 1.0f, 5.0f, 4.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.0f, l.step(-0.1f, false, 0.1f, 1.0f, 5.0f, 4.0f));          // over: shrinks anyway
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, l.step(-5.0f, true, 1.0f, 1.0f, 5.0f, 4.0f));
  // Planner: 0 -> 30 km/h, limit 2 km/h/s, jerk 0.6: no overshoot, jerk kept, a = 0 at the end
  calc::Planner p; p.reset(0.0f);
  float aPrev = 0.0f, aMax = 0.0f, t = 0.0f; bool jerkOk = true;
  while (p.v < 30.0f && t < 100.0f) {
    p.step(30.0f, 0.05f, 2.0f, 0.6f); t += 0.05f;
    if (p.a - aPrev > 0.6f * 0.05f + 1e-5f) jerkOk = false;
    aPrev = p.a; if (p.a > aMax) aMax = p.a;
    TEST_ASSERT_TRUE(p.v <= 30.0f);
  }
  TEST_ASSERT_TRUE(jerkOk);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.0f, aMax);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, p.a);
  TEST_ASSERT_TRUE(t > 15.0f && t < 25.0f);                                                       // 15 s at 2 km/h/s plus the fades
  p.step(30.0f, 0.05f, 2.0f, 0.6f); TEST_ASSERT_FLOAT_WITHIN(1e-6f, 30.0f, p.v);                 // stays
  // Accelerating duty: 1 m/s2 on R 0.4523 m, J 1.82, R 0.2387 ohm, kt 0.389, 36 V
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.2387f * (1.82f / 0.4523f / 0.389f) / 36.0f, calc::accelDuty(1.0f, 1.82f, 0.4523f, 0.2387f, 0.389f, 36.0f));
}

static void test_start() {
  TEST_ASSERT_EQUAL_FLOAT(0.16f, calc::startClamp(0.10f, 0.0f, 40.0f, 3.0f, 0.16f));   // standing, meant to turn
  TEST_ASSERT_EQUAL_FLOAT(0.10f, calc::startClamp(0.10f, 3.1f, 40.0f, 3.0f, 0.16f));   // turns: normal clamp
  TEST_ASSERT_EQUAL_FLOAT(0.10f, calc::startClamp(0.10f, 0.0f, 0.0f, 3.0f, 0.16f));    // no target
  TEST_ASSERT_EQUAL_FLOAT(0.30f, calc::startClamp(0.30f, 0.0f, 40.0f, 3.0f, 0.16f));   // never lowered
  calc::StillTimer t;
  TEST_ASSERT_EQUAL_UINT32(0, t.step(0xFFFFFF00u, true, 0.0f, 3.0f));
  TEST_ASSERT_EQUAL_UINT32(512, t.step(0x100, true, 0.5f, 3.0f));                      // across the wrap
  TEST_ASSERT_EQUAL_UINT32(0, t.step(0x200, true, 4.0f, 3.0f));                        // turns
  TEST_ASSERT_EQUAL_UINT32(0, t.step(0x300, true, 0.0f, 3.0f));                        // counts anew
  TEST_ASSERT_EQUAL_UINT32(0, t.step(0x400, false, 0.0f, 3.0f));                       // not driven
}

static void test_lease() {
  const std::string a(calc::LEASE_TOKEN_LEN, 'a'), b(calc::LEASE_TOKEN_LEN, 'b');
  calc::Lease l;
  TEST_ASSERT_FALSE(l.owns(""));                                  // nobody holds it, no cookie is no key
  TEST_ASSERT_FALSE(l.take("short", 0, 100));
  TEST_ASSERT_TRUE(l.take(a.c_str(), 0xFFFFFFF0u, 100));
  TEST_ASSERT_FALSE(l.take(b.c_str(), 0x20, 100));                // 48 ms later, across the wrap
  l.seen(0x20);
  TEST_ASSERT_FALSE(l.isFree(0x20 + 100, 100));
  TEST_ASSERT_TRUE(l.isFree(0x20 + 101, 100));
  TEST_ASSERT_TRUE(l.owns(a.c_str()));                            // silent, but nobody took it
  TEST_ASSERT_TRUE(l.take(b.c_str(), 0x20 + 101, 100));
  TEST_ASSERT_FALSE(l.owns(a.c_str())); TEST_ASSERT_TRUE(l.owns(b.c_str()));
  TEST_ASSERT_FALSE(l.take(a.c_str(), 0x20 + 102, 100));
  TEST_ASSERT_TRUE(l.take(a.c_str(), 0x20 + 102, 100, true));     // override
  TEST_ASSERT_TRUE(l.owns(a.c_str())); TEST_ASSERT_FALSE(l.owns(b.c_str()));
  for (const char* c : {"C0", "Cm1.0", "Ca", "Y0.07", "An47.72", "W|a|b", "y1.4", "t", "e1", "e-1", "Kjerk=0.6"}) TEST_ASSERT_TRUE(calc::settingsCmd(c));
  for (const char* c : {"", "v20", "m1", "R", "Rx", "u", "x", "X3", "Z", "e", "ed", "c", "z", "Fs", "L1", "N0", ":faults", ">05", "q", "Gb", "j5"}) TEST_ASSERT_FALSE(calc::settingsCmd(c));
  char d[32];
  calc::deviceName("Mozilla/5.0 (iPad; CPU OS 12_5_7 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/12.1.2 Mobile/15E148 Safari/604.1", d, sizeof(d));
  TEST_ASSERT_EQUAL_STRING("iPad Safari", d);
  calc::deviceName("Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0 Safari/537.36", d, sizeof(d));
  TEST_ASSERT_EQUAL_STRING("Mac Chrome", d);
  calc::deviceName("curl/8", d, sizeof(d)); TEST_ASSERT_EQUAL_STRING("unknown device", d);
  l.seen(1000); l.leave(1000, 100, 20);                           // page closed
  TEST_ASSERT_FALSE(l.isFree(1020, 100)); TEST_ASSERT_TRUE(l.isFree(1021, 100));
  l.seen(1010); TEST_ASSERT_FALSE(l.isFree(1100, 100));           // it was a reload
  calc::LeaseKeep k; calc::Lease r; char who[48] = "";             // over a restart
  memset(&k, 0xA5, sizeof(k));
  TEST_ASSERT_FALSE(k.restore(r, who, sizeof(who), 5));           // power-up: noise
  memset(&k, 0, sizeof(k));
  TEST_ASSERT_FALSE(k.restore(r, who, sizeof(who), 5));
  k.save(l, "iPad Safari");
  TEST_ASSERT_TRUE(k.restore(r, who, sizeof(who), 5));
  TEST_ASSERT_TRUE(r.owns(a.c_str())); TEST_ASSERT_EQUAL_STRING("iPad Safari", who);
  TEST_ASSERT_FALSE(r.isFree(105, 100)); TEST_ASSERT_TRUE(r.isFree(106, 100));
  k.token[3] ^= 1; TEST_ASSERT_FALSE(k.restore(r, who, sizeof(who), 5));
  l.release();
  k.save(l, ""); TEST_ASSERT_FALSE(k.restore(r, who, sizeof(who), 5));   // released: nobody to restore
  TEST_ASSERT_TRUE(l.isFree(0, 100)); TEST_ASSERT_FALSE(l.owns(b.c_str())); TEST_ASSERT_FALSE(l.owns(""));
}

static void test_ota_line() {
  const std::string sha(64, 'a'), mac = "0123456789abcdef" + std::string(48, '0');
  calc::OtaCmd c;
  TEST_ASSERT_TRUE(calc::otaParse(("PUT 1567936 " + sha + " " + mac).c_str(), c));
  TEST_ASSERT_TRUE(c.put); TEST_ASSERT_EQUAL_UINT32(1567936, c.size);
  TEST_ASSERT_EQUAL_HEX8(0xaa, c.sha[31]); TEST_ASSERT_EQUAL_HEX8(0x01, c.mac[0]); TEST_ASSERT_EQUAL_HEX8(0xef, c.mac[7]);
  char m[160];
  calc::otaSigned(m, sizeof(m), "00ff", c);
  TEST_ASSERT_EQUAL_STRING(("00ff:PUT:1567936:" + sha).c_str(), m);
  calc::OtaCmd k;
  TEST_ASSERT_TRUE(calc::otaParse(("CONFIRM " + sha + " " + mac).c_str(), k));
  TEST_ASSERT_FALSE(k.put);
  calc::otaSigned(m, sizeof(m), "00ff", k);
  TEST_ASSERT_EQUAL_STRING(("00ff:CONFIRM:" + sha).c_str(), m);
  const std::string bad[] = { "", "PUT", "PUT 0 " + sha + " " + mac, "PUT 5 " + sha, "PUT 5 " + sha + " " + mac + "0", "PUT 5 " + sha + " " + mac + " x",
    "PUT 5 " + sha.substr(1) + " " + mac, "PUT 5 " + std::string(64, 'g') + " " + mac, "GET 5 " + sha + " " + mac };
  for (const std::string& b : bad) { calc::OtaCmd x; TEST_ASSERT_FALSE_MESSAGE(calc::otaParse(b.c_str(), x), b.c_str()); }
  uint8_t x[2] = {1, 2}, y[2] = {1, 3};
  TEST_ASSERT_TRUE(calc::otaSame(x, x, 2)); TEST_ASSERT_FALSE(calc::otaSame(x, y, 2));
}

// ---- Pressure model of the dose (calc/bleed.h, 2026-12-07)
void test_bleed_etrto_volume() {
  float w, d;
  TEST_ASSERT_TRUE(calc::etrtoParse("40-622", w, d));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.040f, w); TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.622f, d);
  TEST_ASSERT_TRUE(calc::etrtoParse(" 32-406 ", w, d));
  const char* bad[] = {"", "abc", "40", "40-", "-622", "40-622x", "40 - 622", "0-622", "622-40", "40-622-1", "4o-622", "40.5-622"};
  for (const char* b : bad) { TEST_ASSERT_FALSE_MESSAGE(calc::etrtoParse(b, w, d), b); TEST_ASSERT_TRUE(std::isnan(calc::bleedVolumeM3(b))); }
  TEST_ASSERT_FALSE(calc::etrtoParse(nullptr, w, d));
  TEST_ASSERT_TRUE(std::isnan(calc::bleedVolumeM3(nullptr)));
  // 40-622: r = 0.020 m, R = 0.331 m, 2 pi^2 R r^2 = 2.6133e-3 m³ (by hand)
  TEST_ASSERT_FLOAT_WITHIN(2e-6f, 2.6133e-3f, calc::bleedVolumeM3("40-622"));
  // 32-406: r = 0.016, R = 0.219 -> 1.1066e-3 m³
  TEST_ASSERT_FLOAT_WITHIN(2e-6f, 1.1066e-3f, calc::bleedVolumeM3("32-406"));
  TEST_ASSERT_TRUE(std::isnan(calc::bleedVolumeM3("2-30")));       // far below the plausible volume
  TEST_ASSERT_TRUE(std::isnan(calc::bleedVolumeM3("900-990")));    // far above
  TEST_ASSERT_FLOAT_WITHIN(1e-12f, 2e-6f, calc::bleedLearn(NAN, 2e-6f, 0.3f));
  TEST_ASSERT_FLOAT_WITHIN(1e-12f, 2.3e-6f, calc::bleedLearn(2e-6f, 3e-6f, 0.3f));
  TEST_ASSERT_FLOAT_WITHIN(1e-12f, 2e-6f, calc::bleedLearn(2e-6f, NAN, 0.3f));
}
// Feed a steady reading until the decision; t advances.
static calc::BleedOut bleedSettle(calc::Bleed& b, uint32_t& t, float bar) {
  for (int i = 0; i < 1000; i++) {
    t += 500;
    const calc::BleedOut o = calc::bleedStep(b, BCFG, t, bar);
    if (o != calc::BLEED_WAIT) return o;
  }
  return calc::BLEED_WAIT;
}
void test_bleed_model_dose() {
  const double V = 2.6e-3, c = 6e-6, atm = ATM_BAR;
  calc::Bleed b; uint32_t t = 1000;
  calc::bleedArm(b, 5.0f, 0.1f, t, static_cast<float>(V), static_cast<float>(c));
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 6.0f));
  // first dose straight from the series' c (a later stage): 80 %, aim 5.2 bar -> capped at turnsMax
  const double n = std::floor(V / c * std::log((6.0 + atm) / (6.0 + atm - BLEED_GAIN_SECOND * 1.0)));
  TEST_ASSERT_EQUAL(std::min<double>(n, BCFG.turnsMax), b.turns);
  calc::bleedArm(b, 5.0f, 0.1f, t, static_cast<float>(V), static_cast<float>(4 * c));   // a leakier valve: no cap
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 6.0f));
  TEST_ASSERT_EQUAL(static_cast<int>(std::floor(V / (4 * c) * std::log((6.0 + atm) / (6.0 + atm - BLEED_GAIN_SECOND * 1.0)))), b.turns);
  TEST_ASSERT_TRUE(b.turns > 1);
  calc::bleedArm(b, 5.0f, 0.1f, t, static_cast<float>(V), 1e-3f);    // huge c: at least one turn
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 6.0f));
  TEST_ASSERT_EQUAL(1, b.turns);
}
void test_bleed_learns_c() {
  const double V = 2.6e-3, atm = ATM_BAR;
  calc::Bleed b; uint32_t t = 1000;
  calc::bleedArm(b, 4.0f, 0.1f, t, static_cast<float>(V), NAN);     // nothing learned yet: the probe
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 6.0f));
  TEST_ASSERT_EQUAL(BLEED_PROBE_TURNS, b.turns);
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 5.9f));
  const double cd = V / BLEED_PROBE_TURNS * std::log((6.0 + atm) / (5.9 + atm));   // m³ per turn
  TEST_ASSERT_FLOAT_WITHIN(cd * 1e-3, cd, b.cDose);
  TEST_ASSERT_FLOAT_WITHIN(cd * 1e-3, cd, b.c);
  // next dose from it, 50 % of the way, at most BLEED_RAMP x the probe (2026-12-11)
  TEST_ASSERT_EQUAL(static_cast<int>(std::min<double>(BLEED_PROBE_TURNS * BCFG.ramp, std::min<double>(BCFG.turnsMax, std::floor(V / cd * std::log((5.9 + atm) / (5.9 + atm - BLEED_GAIN_FIRST * 1.9)))))), b.turns);
  const uint16_t planned = b.turns;
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 5.89f));     // below the smallest drop: none, no c
  TEST_ASSERT_TRUE(std::isnan(b.cDose));
  TEST_ASSERT_FLOAT_WITHIN(cd * 1e-3, cd, b.c);                      // the last one stays
  TEST_ASSERT_EQUAL(static_cast<int>(std::min<float>(BCFG.turnsMax, planned * BCFG.grow)), b.turns);   // dry: grow x
  const uint16_t dryTurns = b.turns;
  calc::bleedReleased(b, t);
  const double cd2 = V / dryTurns * std::log((5.89 + atm) / (5.0 + atm));   // a second measured dose: blended in
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 5.0f));
  TEST_ASSERT_FLOAT_WITHIN(cd2 * 1e-3, cd2, b.cDose);
  TEST_ASSERT_FLOAT_WITHIN(cd * 1e-3, cd + BLEED_C_LEARN_W * (cd2 - cd), b.c);
  calc::bleedArm(b, 4.0f, 0.1f, t, static_cast<float>(V), NAN);     // the probe 6 -> 1 bar: c 1e-3, implausible
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 6.0f));
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_TOO_MUCH, bleedSettle(b, t, 1.0f));
  TEST_ASSERT_TRUE(std::isnan(b.cDose)); TEST_ASSERT_TRUE(std::isnan(b.c));
}
// Without a volume: first the probe, then the drop per turn of the last dose, scaled with
// p_abs_now / p_abs_before; 50 %, 80 % of the rest, the rest.
void test_bleed_fallback() {
  calc::Bleed b; uint32_t t = 1000;
  calc::bleedArm(b, 5.0f, 0.1f, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 6.0f));
  TEST_ASSERT_EQUAL(BLEED_PROBE_TURNS, b.turns);
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 5.97f));     // 0.03 bar per probe
  double per = 0.03 / BLEED_PROBE_TURNS;
  TEST_ASSERT_EQUAL(static_cast<int>(std::min<double>(BLEED_PROBE_TURNS * BLEED_RAMP, std::floor(BLEED_GAIN_FIRST * 0.97 / per))), b.turns);   // 50 %, ramped
  TEST_ASSERT_TRUE(std::isnan(b.cDose));
  const uint16_t first = b.turns;
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 5.45f));
  per = 0.52 / first * (5.45 + ATM_BAR) / (5.97 + ATM_BAR);   // bar per turn now
  TEST_ASSERT_EQUAL(static_cast<int>(std::min<double>(first * BLEED_RAMP, std::floor(BLEED_GAIN_SECOND * 0.45 / per))), b.turns);   // 80 % of the rest
  const uint16_t second = b.turns;
  calc::bleedReleased(b, t);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(b, t, 5.2f));
  per = 0.25 / second * (5.2 + ATM_BAR) / (5.45 + ATM_BAR);
  TEST_ASSERT_EQUAL(static_cast<int>(std::max(1.0, std::min<double>(second * BLEED_RAMP, std::floor(BLEED_GAIN * 0.2 / per)))), b.turns);   // the rest
  calc::Bleed s; t = 1000;                                            // a learned c alone is no model without V
  calc::bleedArm(s, 5.0f, 0.1f, t, NAN, 6e-6f);
  TEST_ASSERT_EQUAL(calc::BLEED_PRESS, bleedSettle(s, t, 6.0f));
  TEST_ASSERT_EQUAL(BLEED_PROBE_TURNS, s.turns);
}
// A tire following the exponential law, AirSpy with 8 s time constant: with the series' c (a later
// stage, starting at 80 %) the window is reached in fewer doses than with the probe dose; a c three times
// too large still gets there, one 1.2 times too small too. One three times too small overshoots on
// the first dose: the series' c is a blend over its doses for that reason (BLEED_C_LEARN_W), and
// a c from another series is never used (the slider is re-adjusted at every attempt).
static calc::BleedOut bleedRunExp(calc::Bleed& b, float vol, float cLearned, float cTrue, float target) {
  uint32_t t = 1000; double real = 6.0; float seen = 6.0f;
  calc::bleedArm(b, target, 0.1f, t, vol, cLearned);
  for (int i = 0; i < 100000; i++) {
    t += 500; seen += (static_cast<float>(real) - seen) * 0.5f / 8.0f;
    const calc::BleedOut o = calc::bleedStep(b, BCFG, t, seen);
    if (o == calc::BLEED_WAIT) continue;
    if (o != calc::BLEED_PRESS) return o;
    real = (real + ATM_BAR) * std::exp(-b.turns * static_cast<double>(cTrue) / vol) - ATM_BAR;
    t += b.turns * 500;
    calc::bleedReleased(b, t);
  }
  return calc::BLEED_WAIT;
}
void test_bleed_model_run() {
  const float V = 2.6e-3f, c = 2e-5f;   // about 0.05 bar per turn at 6 bar
  calc::Bleed cold, warm, off, small;
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, bleedRunExp(cold, V, NAN, c, 5.0f));
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, bleedRunExp(warm, V, c, c, 5.0f));
  TEST_ASSERT_TRUE(warm.tries < cold.tries);
  TEST_ASSERT_FLOAT_WITHIN(c * 0.1f, c, cold.c);                      // learned on the way
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, bleedRunExp(off, V, 3.0f * c, c, 5.0f));
  TEST_ASSERT_EQUAL(calc::BLEED_DONE, bleedRunExp(small, V, c / 1.2f, c, 5.0f));
  TEST_ASSERT_EQUAL(calc::BLEED_TOO_MUCH, bleedRunExp(small, V, c / 3.0f, c, 5.0f));
}

// Servo commands V<us>, Vz<us>, Vp<us> (2026-12-07): range, and only V0 while turning or in a run.
void test_bleed_servo_cmd() {
  calc::BleedServoCmd o;
  TEST_ASSERT_NULL(calc::bleedServoParse("1500", o)); TEST_ASSERT_EQUAL('m', o.kind); TEST_ASSERT_EQUAL(1500, o.us);
  TEST_ASSERT_NULL(calc::bleedServoParse("0", o));    TEST_ASSERT_EQUAL(0, o.us);     // off
  TEST_ASSERT_NULL(calc::bleedServoParse("z1200", o)); TEST_ASSERT_EQUAL('z', o.kind); TEST_ASSERT_EQUAL(1200, o.us);
  TEST_ASSERT_NULL(calc::bleedServoParse("p0", o));  TEST_ASSERT_EQUAL('p', o.kind);  // forget
  TEST_ASSERT_NULL(calc::bleedServoParse("800", o));
  TEST_ASSERT_NULL(calc::bleedServoParse("2200", o));
  const char* bad[] = {"", "z", "799", "2201", "-5", "15x", "x1500", "1500 ", "q1500"};
  for (const char* b : bad) TEST_ASSERT_NOT_NULL_MESSAGE(calc::bleedServoParse(b, o), b);
  TEST_ASSERT_NOT_NULL(calc::bleedServoParse(nullptr, o));
}


// ---- Drum magnet check (calc/markcheck.h) ----
// Drives the check revolution by revolution with missMod/extraEvery: a missing mark every revolution,
// or two short intervals (one extra edge) every extraEvery revolutions. Returns the revolution it
// tripped in, 0 if never.
static uint32_t markRun(uint32_t revs, uint32_t missPerRev, uint32_t extraEvery, calc::MarkTrip* how) {
  calc::MarkCheck w;
  uint32_t miss = 0, extra = 0;
  *how = calc::MARK_OK;
  calc::markStep(w, true, 0, 0, 0, MARK_FAULT_REVS, MARK_FAULT_MAX);
  for (uint32_t r = 1; r <= revs; r++) {
    miss += missPerRev;
    if (extraEvery && r % extraEvery == 0) extra += 2;
    const calc::MarkTrip t = calc::markStep(w, true, r, miss, extra, MARK_FAULT_REVS, MARK_FAULT_MAX);
    if (t != calc::MARK_OK) { *how = t; return r; }
  }
  return 0;
}

void test_markcheck_clean_never_trips() {
  calc::MarkTrip how;
  TEST_ASSERT_EQUAL_UINT32(0, markRun(1000, 0, 0, &how));
}

void test_markcheck_wrong_magnet_trips_fast() {
  calc::MarkTrip how;
  TEST_ASSERT_EQUAL_UINT32(MARK_FAULT_MAX + 1, markRun(100, 1, 0, &how));
  TEST_ASSERT_EQUAL(calc::MARK_MISSING, how);
}

void test_markcheck_single_spark_does_not_trip() {
  calc::MarkTrip how;
  TEST_ASSERT_EQUAL_UINT32(0, markRun(1000, 0, MARK_FAULT_REVS + 1, &how));
}

void test_markcheck_repeated_extra_trips() {
  calc::MarkTrip how;   // run 2026-12-07-1937: an extra edge every 9 to 10 revolutions
  TEST_ASSERT_EQUAL_UINT32(18, markRun(100, 0, 9, &how));
  TEST_ASSERT_EQUAL(calc::MARK_EXTRA, how);
}

void test_markcheck_not_steady_resets() {
  calc::MarkCheck w;
  calc::markStep(w, true, 0, 0, 0, MARK_FAULT_REVS, MARK_FAULT_MAX);
  calc::markStep(w, true, 1, 2, 0, MARK_FAULT_REVS, MARK_FAULT_MAX);
  calc::markStep(w, false, 2, 4, 0, MARK_FAULT_REVS, MARK_FAULT_MAX);   // ramp: counted faults forgotten
  calc::markStep(w, true, 3, 6, 0, MARK_FAULT_REVS, MARK_FAULT_MAX);    // re-arms at the counters as they are
  TEST_ASSERT_EQUAL(calc::MARK_OK, calc::markStep(w, true, 4, 6, 0, MARK_FAULT_REVS, MARK_FAULT_MAX));
}

// Marks against the motor (calc/tachoslip.h): 8 marks, 90 steps per revolution, packets every 200 ms.
void test_tacho_slip() {
  using namespace calc;
  TachoSlip s;
  // Drum and motor at 1 rev/s: 18 steps and 1.6 marks per packet; windows of 90 steps are good.
  int bad = 0, ok = 0;
  for (int k = 0; k < 40; k++) {
    const SlipVerdict r = tachoSlipStep(s, true, k * 200u, k * 18, k * 1.6, 8, 90, 1.0f, 90, 5000, 600, 0.05f, 2);
    if (r == SLIP_BAD) bad++;
    if (r == SLIP_OK) ok++;
  }
  TEST_ASSERT_EQUAL(0, bad);
  TEST_ASSERT_TRUE(ok >= 7);
  TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.0f, s.lastRatio);
  // The drum 10 % short: one bad window is no verdict, the second is.
  TachoSlip b;
  SlipVerdict last = SLIP_NONE; int firstBad = -1;
  for (int k = 0; k < 40; k++) {
    last = tachoSlipStep(b, true, k * 200u, k * 18, k * 1.44, 8, 90, 1.0f, 90, 5000, 600, 0.05f, 2);
    if (last == SLIP_BAD && firstBad < 0) firstBad = k;
  }
  TEST_ASSERT_EQUAL(10, firstBad);   // windows close at k = 5 and 10
  // Not driven (coasting): never a verdict, and the window starts again.
  TachoSlip c;
  for (int k = 0; k < 40; k++) TEST_ASSERT_EQUAL(SLIP_NONE, tachoSlipStep(c, false, k * 200u, k * 50, k * 0.1, 8, 90, 1.0f, 90, 5000, 600, 0.05f, 2));
  TEST_ASSERT_FALSE(c.open);
  // A packet gap restarts the window.
  TachoSlip g;
  tachoSlipStep(g, true, 0, 0, 0.0, 8, 90, 1.0f, 90, 5000, 600, 0.05f, 2);
  TEST_ASSERT_EQUAL(SLIP_NONE, tachoSlipStep(g, true, 1000, 90, 4.0, 8, 90, 1.0f, 90, 5000, 600, 0.05f, 2));
  TEST_ASSERT_EQUAL(1000u, g.t0Ms);
  // Position: half an interval after the last mark; capped when the next mark is overdue.
  TEST_ASSERT_FLOAT_WITHIN(1e-9, 10.5, drumMarkPos(10, 0, 1000, 100, 1050, 4.0f));
  TEST_ASSERT_FLOAT_WITHIN(1e-9, 15.0, drumMarkPos(10, 1, 1000, 100, 9000, 4.0f));
}

// Missed wheel pulses: whole multiples of the last interval split, a slowing-down does not.
void test_missed_marks() {
  TEST_ASSERT_EQUAL_UINT32(1, calc::missedMarks(0.50, 0.48, 0.15));   // slowing down 4 %
  TEST_ASSERT_EQUAL_UINT32(2, calc::missedMarks(0.98, 0.48, 0.15));   // one missed
  TEST_ASSERT_EQUAL_UINT32(3, calc::missedMarks(1.50, 0.48, 0.15));   // two missed
  TEST_ASSERT_EQUAL_UINT32(1, calc::missedMarks(0.75, 0.48, 0.15));   // 1.56: neither
  TEST_ASSERT_EQUAL_UINT32(1, calc::missedMarks(3.19, 2.18, 0.15));   // the last slow turns of run 1543 (1.46)
  TEST_ASSERT_EQUAL_UINT32(1, calc::missedMarks(0.98, 0.0, 0.15));    // no interval before
}

// Drum at rest (calc/reststill.h): marks quiet AND the cell settled; a relaxing cell keeps it waiting.
void test_rest_still() {
  const calc::RestStillCfg c{4000, 1000, 0.004f, 2};
  calc::RestStill r; r.reset();
  uint32_t t = 0;
  // marks still coming: never at rest
  for (; t < 3000; t += 12) r.sample(c, t, -0.05f, 500);
  TEST_ASSERT_FALSE(r.atRest(c));
  // marks quiet, but the cell relaxes by 0.01 Nm/s (coast-down 2026-12-24 after the last mark)
  uint32_t q = 4000;
  for (int k = 0; k < 400; k++, t += 12, q += 12) r.sample(c, t, -0.20f + 0.01f * (k * 12) / 1000.0f, q);
  TEST_ASSERT_FALSE(r.atRest(c));
  // steady: at rest after two steady window pairs (3 windows)
  for (int k = 0; k < 200; k++, t += 12, q += 12) r.sample(c, t, -0.05f, q);
  for (int k = 0; k < 150; k++, t += 12, q += 12) r.sample(c, t, -0.05f, q);
  TEST_ASSERT_TRUE(r.atRest(c));
  // a mark starts it over
  r.sample(c, t, -0.05f, 10);
  TEST_ASSERT_FALSE(r.atRest(c));
  // without a calibration only the marks count
  calc::RestStill u; u.reset();
  u.sample(c, 0, NAN, 4000);
  TEST_ASSERT_TRUE(u.atRest(c));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_crc32_catalog_value);
  RUN_TEST(test_zip_stored_archive);
  RUN_TEST(test_zip_streamed_entry);
  RUN_TEST(test_rawcsv_records);
  RUN_TEST(test_rawcsv_meta);
  RUN_TEST(test_linfit_exact_line);
  RUN_TEST(test_linfit_too_few_points);
  RUN_TEST(test_linfit_degenerate_x);
  RUN_TEST(test_linfit_min_den_guard);
  RUN_TEST(test_linfit_calibration);
  RUN_TEST(test_sd_from_sums);
  RUN_TEST(test_loss_idle_only);
  RUN_TEST(test_loss_wheel_via_power_balance);
  RUN_TEST(test_loss_wheel_needs_circumference);
  RUN_TEST(test_spindown_recovers_a1_b1);
  RUN_TEST(test_spindown_singular);
  RUN_TEST(test_spindown_negative_a_constrained);
  RUN_TEST(test_fmt_time);
  RUN_TEST(test_json_str_escapes);
  RUN_TEST(test_json_str_truncates_safely);
  RUN_TEST(test_warmup_settled);
  RUN_TEST(test_warmup_minute_mean);
  RUN_TEST(test_runstats_plateau);
  RUN_TEST(test_runstats_drift);
  RUN_TEST(test_runstats_anchor_and_references);
  RUN_TEST(test_runstats_fit_ab);
  RUN_TEST(test_run_id);
  RUN_TEST(test_settle_ramp_following_is_not_steady);
  RUN_TEST(test_settle_creeping_is_not_steady);
  RUN_TEST(test_settle_creeping_forever_ends_unsteady);
  RUN_TEST(test_bifilar_j);
  RUN_TEST(test_settle_normal_plateau);
  RUN_TEST(test_point_valid_by_residual);
  RUN_TEST(test_settle_unreachable_target_gives_up);
  RUN_TEST(test_settle_oscillation_ends_after_max);
  RUN_TEST(test_settle_off_ramp_respins);
  RUN_TEST(test_settle_slow_climb_gives_up);
  RUN_TEST(test_settle_millis_wrap);
  RUN_TEST(test_wheel_model_stale);
  RUN_TEST(test_wheel_j_pick);
  RUN_TEST(test_wheel_loss_delta_run_1709);
  RUN_TEST(test_wheel_circ_storable);
  RUN_TEST(test_drift_factor_interpolates);
  RUN_TEST(test_drift_factor_brackets_and_fallbacks);
  RUN_TEST(test_runtime_window_keeps_last_three);
  RUN_TEST(test_runtime_commit_splits_transitions);
  RUN_TEST(test_runtime_sequence_remaining);
  RUN_TEST(test_markcheck_clean_never_trips);
  RUN_TEST(test_markcheck_wrong_magnet_trips_fast);
  RUN_TEST(test_markcheck_single_spark_does_not_trip);
  RUN_TEST(test_markcheck_repeated_extra_trips);
  RUN_TEST(test_markcheck_not_steady_resets);
  RUN_TEST(test_tire_normal_run_no_trip);
  RUN_TEST(test_tire_pressure_drop_trips);
  RUN_TEST(test_tire_flat_circumference_trips);
  RUN_TEST(test_tire_reference_only_when_steady);
  RUN_TEST(test_tire_wheel_still_trips);
  RUN_TEST(test_run_id_length);
  RUN_TEST(test_series_stage_id);
  RUN_TEST(test_pdf_plateau_without_result);
  RUN_TEST(test_pdf_all_nan_does_not_crash);
  RUN_TEST(test_arm_ratio_free_and_on_stop);
  RUN_TEST(test_arm_ratio_low_current_not_judged);
  RUN_TEST(test_ratewatch);
  RUN_TEST(test_airspybook);
  RUN_TEST(test_mark_rev_overdue);
  RUN_TEST(test_mark_span_count);
  RUN_TEST(test_coast_fit);
  RUN_TEST(test_marks_from_motor);
  RUN_TEST(test_drum_learn);
  RUN_TEST(test_lift);
  RUN_TEST(test_mark_speed_braking);
  RUN_TEST(test_mark_rev_missed_pulses);
  RUN_TEST(test_mark_echo_ref_capped);
  RUN_TEST(test_idle_one_speed);
  RUN_TEST(test_nu_eff);
  RUN_TEST(test_pendulum_t0);
  RUN_TEST(test_pendulum_auto);
  RUN_TEST(test_pendulum_swingstats);
  RUN_TEST(test_armpend_t0);
  RUN_TEST(test_sealant_j);
  RUN_TEST(test_armpend_j);
  RUN_TEST(test_pendulum_vertical);
  RUN_TEST(test_pendulum_packet);
  RUN_TEST(test_pendulum_still);
  RUN_TEST(test_start);
  RUN_TEST(test_accel);
  RUN_TEST(test_lease);
  RUN_TEST(test_ota_line);
  RUN_TEST(test_stop_test);
  RUN_TEST(test_bleed_pass_win);
  RUN_TEST(test_bleed_firmware_doses);
  RUN_TEST(test_bleed_under);
  RUN_TEST(test_bleed_settle);
  RUN_TEST(test_bleed_plan);
  RUN_TEST(test_bleed_reaches_window);
  RUN_TEST(test_bleed_gives_up);
  RUN_TEST(test_bleed_etrto_volume);
  RUN_TEST(test_bleed_model_dose);
  RUN_TEST(test_bleed_learns_c);
  RUN_TEST(test_bleed_fallback);
  RUN_TEST(test_bleed_model_run);
  RUN_TEST(test_bleed_servo_cmd);
  RUN_TEST(test_refruns);
  RUN_TEST(test_anchor_for);
  RUN_TEST(test_ota_pull);
  RUN_TEST(test_ui_pull);
  RUN_TEST(test_tacho_slip);
  RUN_TEST(test_missed_marks);
  RUN_TEST(test_rest_still);
  return UNITY_END();
}
