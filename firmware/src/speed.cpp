#include <esp_timer.h>
#include "speed.h"
#include "config.h"
#include "calc/markspeed.h"
#include "calc/missedmark.h"
#include "settings.h"
#include "calc/tachoslip.h"
#include "vesc/vesc.h"
#include "driver/pcnt.h"
#include "soc/pcnt_struct.h"

namespace speed {
namespace {

// ---------------------------------------------------------------- Drum
// The ISR ONLY stores timestamps (CLAUDE.md: ISRs short). Everything that turns them
// into a revolution, a mark number or the pattern of the intermediate magnet is
// computed by service() in the main loop from the ring.
// >= pulses per revolution + 2 for every mark count that can be learned (MARKS_PER_REV_MAX plus the
// intermediate magnet); a power of two, so that n % BUF stays right across the counter wrap.
constexpr uint8_t BUF = 64;
static_assert(BUF >= MARKS_PER_REV_MAX + 2 && (BUF & (BUF - 1)) == 0, "mark ring too small");

volatile uint32_t g_markUs[BUF] = {0};
volatile uint32_t g_markCount = 0;      // pulse n is at g_markUs[n % BUF]
volatile uint32_t g_lastMarkUs = 0;
volatile uint32_t g_markDtUs = 0;     // last accepted mark interval (echo filter)
volatile uint32_t g_markEchoes = 0;   // rejected double pulses since start
// Crosstalk from the wheel Hall (config.h MARK_WHEEL_COUPLE_US): what the last accepted mark
// replaced, so that a wheel edge right after it can withdraw it.
volatile uint32_t g_prevLastMarkUs = 0, g_prevMarkDtUs = 0;
volatile bool     g_lastMarkShort = false;   // the last accepted mark split an interval
volatile uint32_t g_lastMarkEdge = 0;        // its sequence number in the raw edge ring
volatile uint32_t g_markCoupled = 0;         // withdrawn drum edges since start
volatile uint32_t g_wheelAnyUs = 0;          // last wheel edge of any kind, phantom ones included

volatile uint32_t g_revCount = 0;
volatile bool     g_revFlag = false;    // set with every counted revolution

// Evaluation (service() only):
uint32_t g_seen = 0;                    // pulses processed so far
uint8_t  g_markInRev = 0;               // last seen REGULAR mark, 0..g_marks-1
uint8_t  g_pulseInRev = 0;              // pulses since mark 0, incl. intermediate pulse
uint8_t  g_marks = MARKS_PER_REV;          // marks per revolution: start value, then learned (setMarksPerRev)
uint8_t  g_pulsesPerRev = MARKS_PER_REV;
bool     g_pattern = false;             // intermediate magnet confirmed
bool     g_synced = false;              // mark 0 already set once from the pattern
uint8_t  g_patternHits = 0;
uint16_t g_sinceIndex = 0xFFFF;         // pulses since the last intermediate pulse
float    g_refUs = 0.0f;                // running mean of the regular intervals
bool     g_prevShort = false;
uint32_t g_resyncs = 0, g_missed = 0, g_glitches = 0, g_extra = 0;
uint32_t g_patternSeen = 0, g_patternResets = 0;   // diagnostics: pattern seen, state reset

volatile uint32_t g_motorLastUs = 0;
calc::TachoSlip g_slip;
bool g_slipBad = false;
uint32_t g_slipPkt = 0;

// Wheel: ring buffer as on the drum.
constexpr uint8_t WBUF = WHEEL_MARKS_PER_REV + 1;
volatile uint32_t g_wheelUs[WBUF] = {0};
volatile uint8_t  g_wheelHead = 0;
volatile uint32_t g_wheelCount = 0;

// Wiring test: separate counter per channel (resettable) and the last timestamp.
// Counted is what the measurement sees too -- i.e. after the noise filter.
volatile uint32_t g_chCount[CH_N]  = {0};
volatile uint32_t g_chLastUs[CH_N] = {0};
// Last pulse per channel in millis(), kept on the main loop from the counters (2026-11-29):
// micros() in the ISR wraps every 71.6 min, so "pulse 0 s ago" could be a pulse from an hour
// before. millis() wraps only after 49 days. The ISR stays as it is.
uint32_t g_chSeenCount[CH_N] = {0}, g_chSeenMs[CH_N] = {0};
bool     g_chSeen[CH_N] = {false};
volatile uint32_t g_wheelLastUs = 0;
volatile uint32_t g_wheelDtUs = 0;      // last accepted wheel interval (echo filter)
volatile uint32_t g_wheelPrevDtUs = 0;  // the one before (missed pulses, calc/missedmark.h)
volatile uint32_t g_wheelEchoes = 0;
// Arm pendulum (armCapture): both wheel edges with the level after them, ISR -> main loop.
static_assert((ARM_RING & (ARM_RING - 1)) == 0, "ARM_RING: power of two");
volatile bool     g_armOn = false;
volatile uint32_t g_armUs[ARM_RING];
volatile bool     g_armLow[ARM_RING];
volatile uint32_t g_armHead = 0;
uint32_t g_armTail = 0;   // main loop
constexpr uint8_t CH_PIN[CH_N] = {PIN_MARK, PIN_WHEEL, PIN_MOTOR_HALL};
const char* const CH_NAME[CH_N] = {"Marks", "Wheel", "Motor"};

// One spinlock for all pairs (counter + timestamp). Until 2026-11-25 noInterrupts()
// only locked its own core -- the web task reads on core 0, the ISRs run on core 1,
// it protected nothing there. portENTER_CRITICAL locks across cores;
// the ISRs take the same lock (…_ISR), a few dozen cycles each.
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;

// Raw data (rawlog.h): EVERY accepted edge with timestamp and channel, plus those
// rejected as echo (bit 7). Only store; collected in the main loop.
static_assert((RAWLOG_EDGE_RING & (RAWLOG_EDGE_RING - 1)) == 0, "RAWLOG_EDGE_RING: power of two");
volatile uint32_t g_edgeUs[RAWLOG_EDGE_RING];
volatile uint8_t  g_edgeCh[RAWLOG_EDGE_RING];
volatile uint32_t g_edgeHead = 0;
volatile uint32_t g_edgeFetched = 0;   // rawEdges() has delivered up to here

inline void IRAM_ATTR edge(uint8_t ch, uint32_t nowUs) {
  const uint32_t h = g_edgeHead;
  g_edgeUs[h & (RAWLOG_EDGE_RING - 1)] = nowUs;
  g_edgeCh[h & (RAWLOG_EDGE_RING - 1)] = ch;
  g_edgeHead = h + 1;
}

void IRAM_ATTR tick(Channel ch, uint32_t nowUs) {
  g_chCount[ch]++;
  g_chLastUs[ch] = nowUs;
  edge(ch, nowUs);
}

// A wheel edge right after a short drum edge (config.h MARK_WHEEL_COUPLE_US): the drum edge was
// crosstalk, take it back. Under g_mux. The raw log line is marked in place when the main loop
// has not fetched it yet (nearly always: both ISRs run back to back), else a withdrawal line follows.
inline void IRAM_ATTR withdrawCoupledMark(uint32_t nowUs) {
  if (!g_lastMarkShort || g_markCount == 0 || nowUs - g_lastMarkUs > MARK_WHEEL_COUPLE_US) return;
  const uint32_t t = g_lastMarkUs;
  g_markCount--;
  g_lastMarkUs = g_prevLastMarkUs; g_markDtUs = g_prevMarkDtUs; g_lastMarkShort = false;
  g_chCount[CH_MARK]--; g_chLastUs[CH_MARK] = g_prevLastMarkUs;
  g_markCoupled++;
  if (static_cast<int32_t>(g_lastMarkEdge - g_edgeFetched) >= 0 && g_edgeHead - g_lastMarkEdge <= RAWLOG_EDGE_RING)
    g_edgeCh[g_lastMarkEdge & (RAWLOG_EDGE_RING - 1)] = CH_MARK | 0x40;
  else edge(CH_MARK | 0x40, t);
}

// Edges come from the GPIO interrupt, or with the glitch filter on (config.h HALL_PCNT_FILTER_US)
// from the pulse counter's interrupt: the same evaluation either way.
volatile bool g_pcntOn = false;
constexpr pcnt_unit_t PCNT_MARK = PCNT_UNIT_0, PCNT_WHEEL = PCNT_UNIT_1;

void IRAM_ATTR markEdge(uint32_t now) {
  // Filter out glitches and bounce. The shortest real interval is at the
  // intermediate magnet (22.5°): 10.6 ms at 60 km/h, 6.4 ms at 100 km/h.
  const uint32_t dt = now - g_lastMarkUs;
  if (dt < MIN_PULSE_US) return;
  // Double pulse of the same mark (config.h MARK_ECHO_PCT): reject and count.
  if (g_markDtUs != 0 && g_markDtUs < STALL_TIMEOUT_MS * 1000UL &&
      dt < g_markDtUs / 100UL * MARK_ECHO_PCT) {
    portENTER_CRITICAL_ISR(&g_mux);
    g_markEchoes++;
    edge(CH_MARK | 0x80, now);
    portEXIT_CRITICAL_ISR(&g_mux);
    return;
  }
  // Splits a mark interval (8 marks only; the intermediate magnet is short by design).
  const bool coupleDt = !MARK_PATTERN_INDEX && g_markDtUs != 0 && g_markDtUs < STALL_TIMEOUT_MS * 1000UL &&
                        dt < g_markDtUs / 100UL * MARK_WHEEL_COUPLE_PCT;
  portENTER_CRITICAL_ISR(&g_mux);
  // Crosstalk right after a wheel edge (config.h MARK_WHEEL_COUPLE_US): rejected.
  if (coupleDt && g_wheelAnyUs != 0 && now - g_wheelAnyUs <= MARK_WHEEL_COUPLE_US) {
    g_markCoupled++;
    edge(CH_MARK | 0x40, now);
    portEXIT_CRITICAL_ISR(&g_mux);
    return;
  }
  g_prevLastMarkUs = g_lastMarkUs; g_prevMarkDtUs = g_markDtUs; g_lastMarkShort = coupleDt;
  g_markDtUs = calc::markEchoRef(g_markDtUs < STALL_TIMEOUT_MS * 1000UL ? g_markDtUs : 0, dt, MARK_ECHO_GROWTH_PCT);
  g_lastMarkUs = now;
  g_lastMarkEdge = g_edgeHead;
  g_markUs[g_markCount % BUF] = now;
  g_markCount++;
  tick(CH_MARK, now);
  portEXIT_CRITICAL_ISR(&g_mux);
}

void IRAM_ATTR onMotorHall() {
  const uint32_t now = micros();
  const uint32_t dt = now - g_motorLastUs;
  if (dt < MOTOR_HALL_MIN_US) return;  // noise filter (config.h)
  portENTER_CRITICAL_ISR(&g_mux);
  g_motorLastUs = now;
  tick(CH_MOTOR, now);
  portEXIT_CRITICAL_ISR(&g_mux);
}

void IRAM_ATTR wheelEdge(uint32_t now) {
  // Every wheel edge counts for the crosstalk check, the phantom ones too: the same spike hits both
  // inputs (run -1219: the coupled drum edges sit at wheel echoes as well as at real wheel edges).
  portENTER_CRITICAL_ISR(&g_mux);
  g_wheelAnyUs = now;
  withdrawCoupledMark(now);
  portEXIT_CRITICAL_ISR(&g_mux);
  const uint32_t dt = now - g_wheelLastUs;
  if (dt < MIN_PULSE_US) return;
  // Phantom pulse (config.h WHEEL_ECHO_PCT): a few ms after a real one, e.g. when the
  // brake relays switch. Rejected and recorded with bit 7 like the mark echoes.
  if (g_wheelDtUs != 0 && g_wheelDtUs < STALL_TIMEOUT_MS * 1000UL &&
      dt < g_wheelDtUs / 100UL * WHEEL_ECHO_PCT) {
    portENTER_CRITICAL_ISR(&g_mux);
    g_wheelEchoes++;
    edge(CH_WHEEL | 0x80, now);
    portEXIT_CRITICAL_ISR(&g_mux);
    return;
  }
  portENTER_CRITICAL_ISR(&g_mux);
  g_wheelPrevDtUs = g_wheelDtUs;
  g_wheelDtUs = dt;
  g_wheelLastUs = now;
  g_wheelHead = (g_wheelHead + 1) % WBUF;
  g_wheelUs[g_wheelHead] = now;
  g_wheelCount++;
  tick(CH_WHEEL, now);
  portEXIT_CRITICAL_ISR(&g_mux);
}

void IRAM_ATTR onMark()  { if (!g_pcntOn) markEdge(micros()); }
void IRAM_ATTR onWheel() { if (!g_pcntOn && !g_armOn) wheelEdge(micros()); }
// Arm pendulum: both edges, attached with CHANGE in place of onWheel. The wiring test counts the arrivals.
void IRAM_ATTR onArmEdge() {
  const uint32_t now = micros();
  const bool low = digitalRead(PIN_WHEEL) == LOW;
  portENTER_CRITICAL_ISR(&g_mux);
  const uint32_t h = g_armHead;
  g_armUs[h & (ARM_RING - 1)] = now; g_armLow[h & (ARM_RING - 1)] = low;
  g_armHead = h + 1;
  if (low) { g_chCount[CH_WHEEL]++; g_chLastUs[CH_WHEEL] = now; }
  edge(CH_WHEEL | 0x20 | (low ? 0 : 0x10), now);
  portEXIT_CRITICAL_ISR(&g_mux);
}

// One interrupt for all counter units: each counts falling edges up to 1 and fires (high limit,
// the unit resets itself to 0). Drum before wheel, as the crosstalk check expects.
// Registered with ESP_INTR_FLAG_IRAM, so it also runs while the flash is being written (cache off):
// everything it calls must be in IRAM. Arduino's micros() is NOT (in flash, as CONFIG_ARDUINO_ISR_IRAM
// is off); calling it here crashed the stand whenever a pulse came during an NVS write, e.g. the learned
// drum inertia at a run-up (four panics on 2026-12-10, core dump: task ipc1). esp_timer_get_time is IRAM.
// The GPIO path (onMark/onWheel) is not IRAM-flagged and is held off during flash writes, so micros() is fine there.
void IRAM_ATTR onPcnt(void*) {
  const uint32_t now = static_cast<uint32_t>(esp_timer_get_time());
  const uint32_t st = PCNT.int_st.val;
  PCNT.int_clr.val = st;
  if (!g_pcntOn) return;
  if (st & BIT(PCNT_MARK))  markEdge(now);
  if ((st & BIT(PCNT_WHEEL)) && !g_armOn) wheelEdge(now);
}

void pcntUnit(pcnt_unit_t u, int pin) {
  pcnt_config_t c = {};
  c.pulse_gpio_num = pin; c.ctrl_gpio_num = PCNT_PIN_NOT_USED; c.channel = PCNT_CHANNEL_0; c.unit = u;
  c.pos_mode = PCNT_COUNT_DIS; c.neg_mode = PCNT_COUNT_INC;        // FALLING, as the GPIO interrupt
  c.lctrl_mode = PCNT_MODE_KEEP; c.hctrl_mode = PCNT_MODE_KEEP;
  c.counter_h_lim = 1; c.counter_l_lim = -1;
  pcnt_unit_config(&c);
  pcnt_set_filter_value(u, static_cast<uint16_t>(HALL_PCNT_FILTER_US * (HALL_PCNT_APB_HZ / 1000000)));
  pcnt_filter_enable(u);
  pcnt_event_enable(u, PCNT_EVT_H_LIM);
  pcnt_counter_pause(u); pcnt_counter_clear(u);
  pcnt_intr_enable(u);
  pcnt_counter_resume(u);
}

void resetPattern() {
  g_patternResets++;
  g_pattern = false; g_synced = false; g_patternHits = 0; g_sinceIndex = 0xFFFF;
  g_pulsesPerRev = g_marks; g_refUs = 0.0f; g_prevShort = false; g_pulseInRev = 0;
}

// Median of the MARK_REF_N intervals ending with pulse `last`.
float medianIntervalUs(uint32_t last) {
  uint32_t v[MARK_REF_N];
  for (uint8_t k = 0; k < MARK_REF_N; k++) v[k] = g_markUs[(last - k) % BUF] - g_markUs[(last - k - 1) % BUF];
  for (uint8_t i = 1; i < MARK_REF_N; i++) { const uint32_t x = v[i]; int8_t j = i - 1; while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; j--; } v[j + 1] = x; }
  return static_cast<float>(v[MARK_REF_N / 2]);
}

// Regular mark interval at MARK_PATTERN_MIN_KMH on the drum as set: a reference above it is too
// slow to classify.
float refMaxUs() { return settings::drumCircumferenceM() / (MARK_PATTERN_MIN_KMH * KMH_TO_MS) / g_marks * 1e6f; }

inline void newRev() { g_revCount++; g_revFlag = true; g_pulseInRev = 0; }

}  // namespace

void begin() {
  pinMode(PIN_MARK, INPUT_PULLUP);
  pinMode(PIN_WHEEL, INPUT_PULLUP);
  pinMode(PIN_MOTOR_HALL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_MARK), onMark, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_WHEEL), onWheel, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_MOTOR_HALL), onMotorHall, FALLING);
  // The pulse counters listen on the same pins through the GPIO matrix; which path delivers is g_pcntOn.
  pcntUnit(PCNT_MARK, PIN_MARK);
  pcntUnit(PCNT_WHEEL, PIN_WHEEL);
  pcnt_isr_register(onPcnt, nullptr, ESP_INTR_FLAG_IRAM, nullptr);
  setGlitchFilter(settings::hallPcnt());
}

void setGlitchFilter(bool on) {
  if (on) { pcnt_counter_clear(PCNT_MARK); pcnt_counter_clear(PCNT_WHEEL); }
  g_pcntOn = on;
}
bool glitchFilter() { return g_pcntOn; }

void armCapture(bool on) {
  if (on == g_armOn) return;
  detachInterrupt(digitalPinToInterrupt(PIN_WHEEL));
  if (on) {
    portENTER_CRITICAL(&g_mux); g_armTail = g_armHead; portEXIT_CRITICAL(&g_mux);
    g_armOn = true;
    attachInterrupt(digitalPinToInterrupt(PIN_WHEEL), onArmEdge, CHANGE);
  } else {
    g_armOn = false;
    attachInterrupt(digitalPinToInterrupt(PIN_WHEEL), onWheel, FALLING);
  }
}
bool armCapturing() { return g_armOn; }
int armEdges(uint32_t* us, bool* low, int max, uint32_t* lost) {
  portENTER_CRITICAL(&g_mux);
  const uint32_t head = g_armHead;
  *lost = 0;
  if (head - g_armTail > ARM_RING) { *lost = head - g_armTail - ARM_RING; g_armTail = head - ARM_RING; }
  int n = 0;
  while (g_armTail != head && n < max) { us[n] = g_armUs[g_armTail & (ARM_RING - 1)]; low[n] = g_armLow[g_armTail & (ARM_RING - 1)]; g_armTail++; n++; }
  portEXIT_CRITICAL(&g_mux);
  return n;
}

// Revolutions and mark number from the timestamps. Two cases:
//   intermediate magnet     two short intervals (~22.5° each) -- the pulse in between
//   detected:               is the intermediate pulse, the one after it mark 0. 9 pulses
//                           per revolution, 8 regular marks; the pattern re-locks the
//                           count every revolution (lost or extra pulses are counted
//                           and corrected).
//   8 marks only:           every g_marks-th edge is a revolution, mark 0 is
//                           the first one seen.
// The pattern is only confirmed once it came MARK_PATTERN_CONFIRM times at a spacing of
// exactly g_marks + 1 pulses -- a single glitch also produces two short
// intervals, but not periodically.
void service() {
  portENTER_CRITICAL(&g_mux);
  const uint32_t cnt = g_markCount;
  uint32_t chc[CH_N]; for (uint8_t i = 0; i < CH_N; i++) chc[i] = g_chCount[i];
  portEXIT_CRITICAL(&g_mux);
  for (uint8_t i = 0; i < CH_N; i++)
    if (chc[i] != g_chSeenCount[i]) { g_chSeenCount[i] = chc[i]; g_chSeenMs[i] = millis(); g_chSeen[i] = chc[i] != 0; }
  if (stalled()) { if (g_pattern || g_refUs > 0) resetPattern(); }
  if (g_seen + BUF <= cnt) g_seen = cnt - 1;   // too far behind: catch up, discard the rest
  if (cnt < g_seen) { g_seen = cnt; g_glitches++; }   // a mark withdrawn after it was evaluated (crosstalk, rare)
  while (g_seen < cnt) {
    const uint32_t n = g_seen;
    const uint32_t t = g_markUs[n % BUF];
    const bool havePrev = n >= 1 && (n - 1) + BUF > cnt;
    const uint32_t dt = havePrev ? t - g_markUs[(n - 1) % BUF] : 0;
    g_seen++;

    // Reference: median of the preceding MARK_REF_N intervals. It is always a regular
    // interval (at most 2 of 9 are halves) and follows the speed. Until 2026-11-25 it was
    // a moving average of the regular intervals only: if it started with a slow interval
    // on start-up (817 ms), EVERY interval counted as short afterwards, the average was
    // never updated again, and the intermediate magnet was never detected.
    // Classification only from MARK_PATTERN_MIN_KMH: below that the speed changes so much
    // within one revolution that a regular interval looks "short".
    const bool haveRef  = havePrev && n >= MARK_REF_N + 1 && (n - 1 - MARK_REF_N) + BUF > cnt;
    g_refUs = haveRef ? medianIntervalUs(n - 1) : 0.0f;
    const bool fast     = g_refUs > 0.0f && g_refUs < refMaxUs();
    const bool classify = havePrev && fast && dt < MARK_CLASSIFY_MAX_US;
    const bool shortDt  = classify && dt < MARK_SHORT_RATIO * g_refUs;
    const bool longDt   = classify && dt > MARK_MISSED_RATIO * g_refUs;
    if (longDt) g_missed++;
    if (shortDt && !MARK_PATTERN_INDEX) g_extra++;   // 8 marks only: a short interval is an extra edge
    if (g_sinceIndex < 0xFFFF) g_sinceIndex++;

    // Two short intervals in a row: pulse n-1 was the intermediate pulse, n is mark 0.
    if (MARK_PATTERN_INDEX && shortDt && g_prevShort) {
      g_prevShort = false;
      g_patternSeen++;
      if (!g_pattern) {
        g_patternHits = (g_sinceIndex == g_marks + 1) ? g_patternHits + 1 : 1;
        g_sinceIndex = 0;
        if (g_patternHits >= MARK_PATTERN_CONFIRM) { g_pattern = true; g_pulsesPerRev = g_marks + 1; }
        else { g_markInRev = (g_markInRev + 1) % g_marks; if (g_markInRev == 0) newRev(); continue; }
      } else {
        // Near the expected position? Otherwise a glitch that makes two halves --
        // unless the pattern came exactly g_marks + 1 pulses after the previous one:
        // then it is real and the count was off. Without this exception the count locked
        // wrongly once on 2026-11-25 and afterwards took the real pattern for a glitch
        // every revolution (131 glitches, 129 swallowed in 30 s).
        const bool periodic = g_sinceIndex == g_marks + 1;
        g_sinceIndex = 0;
        if (g_synced && !periodic && g_pulseInRev < g_marks - 1) { g_glitches++; g_markInRev = (g_markInRev + 1) % g_marks; g_pulseInRev++; continue; }
        if (g_synced && (g_markInRev != g_marks - 1 || g_pulseInRev != g_marks)) g_resyncs++;
      }
      g_synced = true;
      g_markInRev = 0;
      newRev();
      continue;
    }
    g_prevShort = shortDt;

    if (g_pattern) {
      g_pulseInRev++;
      if (shortDt) continue;                       // first short one: intermediate pulse, not a mark
      g_markInRev = (g_markInRev + 1) % g_marks;
      if (g_markInRev == 0) { g_missed++; newRev(); }   // pattern missing: go by count
    } else {
      g_markInRev = (g_markInRev + 1) % g_marks;
      if (g_markInRev == 0) newRev();
    }
  }
}

float revPerSec() {
  portENTER_CRITICAL(&g_mux);
  const uint32_t cnt = g_markCount;
  const uint32_t lastUs = g_lastMarkUs;
  portEXIT_CRITICAL(&g_mux);
  const uint8_t ppr = g_pulsesPerRev;
  if (cnt <= ppr) return 0.0f;
  const uint32_t tNew = g_markUs[(cnt - 1) % BUF];
  const uint32_t tOld = g_markUs[(cnt - 1 - ppr) % BUF];

  const uint32_t span = tNew - tOld;   // one full revolution, independent of the spacing
  if (span == 0) return 0.0f;

  // Standing: no mark for SPEED_STOP_US. Before that, an overdue mark caps the speed at one mark
  // spacing over its age (calc::markRevOverdueUs), so a roll-out falls smoothly to 0. Until
  // 2026-12-06 the speed dropped to 0 after two mark intervals plus a grace and came back with the
  // next mark (0 / 2.2 km/h below 3 km/h); until 2026-11-25 the deadline was two revolutions
  // and the display hung at 1.7 km/h for 12 s after the drum had stopped.
  const uint32_t ageUs = micros() - lastUs;
  if (ageUs > SPEED_STOP_US) return 0.0f;

  // Slow: the last spacings that fit into MARK_SPAN_MAX_US instead of the whole revolution, which
  // lags seconds behind (calc::markSpanCount). No median check there: the median lags as much, and
  // a missed pulse at that speed is a short dip (the magnet check trips on it at speed).
  const uint8_t k = calc::markSpanCount(static_cast<float>(span), ppr, static_cast<float>(MARK_SPAN_MAX_US));
  float rev;
  if (k < ppr) {
    rev = static_cast<float>(tNew - g_markUs[(cnt - 1 - k) % BUF]) * ppr / k;
  } else {
    // Missed pulses (calc/markspeed.h): the median of the recent spacings gives the revolution.
    const bool haveMed = cnt > MARK_REF_N + 1u && (cnt - 1u - MARK_REF_N) + BUF > cnt;
    rev = calc::markRevUs(static_cast<float>(span), haveMed ? medianIntervalUs(cnt - 1) : 0.0f,
                          g_marks, MARK_SPAN_TOL_REL);
  }
  return 1000000.0f / calc::markRevOverdueUs(rev, static_cast<float>(ageUs), g_marks, MARK_SPAN_TOL_REL);
}

float kmh() { return kmhFromRevPerSec(revPerSec()); }
float omega() { return omegaFromRevPerSec(revPerSec()); }

uint32_t markCount() { return g_markCount; }
uint32_t revCount() { return g_revCount; }

bool consumeRevFlag() {
  // Read and clear in one under the lock, as the counters.
  portENTER_CRITICAL(&g_mux);
  const bool was = g_revFlag;
  g_revFlag = false;
  portEXIT_CRITICAL(&g_mux);
  return was;
}

uint8_t  markIndexInRev() { return g_markInRev; }
uint8_t  pulsesPerRev()   { return g_pulsesPerRev; }
uint8_t  marksPerRev()    { return g_marks; }
void setMarksPerRev(uint8_t n) {
  if (n < MARKS_PER_REV_MIN || n > MARKS_PER_REV_MAX || n == g_marks) return;
  g_marks = n;
  g_markInRev = 0;
  resetPattern();
}
RevSource revSource() {
  if (g_pattern)   return REV_PATTERN;
  return REV_COUNT;
}
uint32_t patternResyncs() { return g_resyncs; }
uint32_t missedPulses()   { return g_missed; }
uint32_t glitchPulses()   { return g_glitches; }
uint32_t extraPulses()    { return g_extra; }

void wheelPulses(uint32_t& count, uint32_t& lastUs) {
  portENTER_CRITICAL(&g_mux);
  count = g_wheelCount;
  lastUs = g_wheelLastUs;
  portEXIT_CRITICAL(&g_mux);
}

float wheelRevPerSec() {
  if (g_wheelCount <= WHEEL_MARKS_PER_REV) return 0.0f;

  portENTER_CRITICAL(&g_mux);
  const uint8_t head = g_wheelHead;
  const uint32_t tNew = g_wheelUs[head];
  const uint32_t tOld = g_wheelUs[(head + WBUF - WHEEL_MARKS_PER_REV) % WBUF];
  const uint32_t lastUs = g_wheelLastUs, dt = g_wheelDtUs, prevDt = g_wheelPrevDtUs;
  portEXIT_CRITICAL(&g_mux);

  uint32_t span = tNew - tOld;   // one full wheel revolution
  // The last interval spanning k marks (pulses missed, lifted wheel): counted as one (calc/missedmark.h).
  const uint32_t k = calc::missedMarks(dt, prevDt, WHEEL_MISS_TOL);
  if (k > 1 && dt <= span) span -= dt - dt / k;
  if (span == 0) return 0.0f;
  if (micros() - lastUs > (span / WHEEL_MARKS_PER_REV) * SPEED_STALE_INTERVALS + SPEED_STALE_GRACE_US) return 0.0f;   // standing (mark interval, see above)
  return 1000000.0f / static_cast<float>(span);
}

bool slipDetected(bool driven) {
  const vesc::Values& v = vesc::values();
  if (v.count != g_slipPkt) {   // one step per controller packet (calc/tachoslip.h)
    g_slipPkt = v.count;
    portENTER_CRITICAL(&g_mux);
    const uint32_t marks = g_markCount, last = g_lastMarkUs, dt = g_markDtUs;
    portEXIT_CRITICAL(&g_mux);
    const double pos = calc::drumMarkPos(marks, g_missed, last, dt, v.rxUs, SLIP_EXTRAP_MARKS);
    const bool valid = driven && revPerSec() >= SLIP_MIN_RPS;
    const calc::SlipVerdict r = calc::tachoSlipStep(g_slip, valid, millis(), v.tacho, pos, g_marks, VESC_TACHO_PER_REV,
                                                    BELT_RATIO, SLIP_TACHO_STEPS, SLIP_WINDOW_MAX_MS, SLIP_PACKET_GAP_MS,
                                                    SLIP_TOLERANCE, SLIP_BAD_WINDOWS);
    if (r != calc::SLIP_NONE) g_slipBad = r == calc::SLIP_BAD;
    else if (!g_slip.open) g_slipBad = false;   // no verdict
  }
  return g_slipBad;
}
float slipRatio() { return g_slip.lastRatio; }

bool stalled() {
  portENTER_CRITICAL(&g_mux);
  const uint32_t last = g_lastMarkUs;
  portEXIT_CRITICAL(&g_mux);
  return (micros() - last) > STALL_TIMEOUT_MS * 1000UL;
}

const char* channelName(Channel ch) { return CH_NAME[ch]; }
uint32_t markEchoes() { return g_markEchoes; }
uint32_t markCoupled() { return g_markCoupled; }
uint32_t wheelEchoes() { return g_wheelEchoes; }
void patternDiag(float& refUs, uint8_t& hits, uint16_t& since, uint32_t& seen, uint32_t& resets) {
  refUs = g_refUs; hits = g_patternHits; since = g_sinceIndex; seen = g_patternSeen; resets = g_patternResets;
}

// The last n mark intervals in degrees, normalised to the sum of the last pulsesPerRev
// intervals = 360 degrees (intermediate magnet diagnostics). n <= BUF - 1. Newest last.
uint8_t recentIntervalsDeg(float* out, uint8_t n, uint8_t perRev) {
  portENTER_CRITICAL(&g_mux);
  const uint32_t cnt = g_markCount;
  uint32_t ts[BUF];
  for (uint8_t i = 0; i < BUF; i++) ts[i] = g_markUs[i];
  portEXIT_CRITICAL(&g_mux);
  if (n > BUF - 1) n = BUF - 1;
  if (perRev > n) perRev = n;
  if (cnt < static_cast<uint32_t>(n) + 1) return 0;
  float rev = 0.0f;
  for (uint8_t k = 0; k < perRev; k++) rev += static_cast<float>(ts[(cnt - 1 - k) % BUF] - ts[(cnt - 2 - k) % BUF]);
  if (!(rev > 0.0f)) return 0;
  for (uint8_t k = 0; k < n; k++) {
    const uint32_t i = cnt - n + k;
    out[k] = static_cast<float>(ts[i % BUF] - ts[(i - 1) % BUF]) / rev * 360.0f;
  }
  return n;
}

ChannelState channel(Channel ch) {
  portENTER_CRITICAL(&g_mux);
  const uint32_t count = g_chCount[ch];
  const uint32_t last  = g_chLastUs[ch];
  portEXIT_CRITICAL(&g_mux);
  ChannelState s;
  s.count   = count;
  (void)last;
  s.sinceMs = (count && g_chSeen[ch]) ? millis() - g_chSeenMs[ch] : 0xFFFFFFFFUL;
  s.low     = digitalRead(CH_PIN[ch]) == LOW;
  return s;
}

void resetCounters() {
  portENTER_CRITICAL(&g_mux);
  for (uint8_t i = 0; i < CH_N; i++) { g_chCount[i] = 0; g_chLastUs[i] = 0; }
  portEXIT_CRITICAL(&g_mux);
  for (uint8_t i = 0; i < CH_N; i++) { g_chSeenCount[i] = 0; g_chSeen[i] = false; }
  g_resyncs = g_missed = g_glitches = g_extra = 0;
  g_markEchoes = 0; g_markCoupled = 0;
}

uint32_t rawEdges(uint32_t from, uint32_t* us, uint8_t* ch, uint32_t max, uint32_t* lost) {
  portENTER_CRITICAL(&g_mux);
  const uint32_t head = g_edgeHead;
  *lost = 0;
  if (head - from > RAWLOG_EDGE_RING) { *lost = head - from - RAWLOG_EDGE_RING; from = head - RAWLOG_EDGE_RING; }
  uint32_t n = 0;
  while (from != head && n < max) {
    us[n] = g_edgeUs[from & (RAWLOG_EDGE_RING - 1)];
    ch[n] = g_edgeCh[from & (RAWLOG_EDGE_RING - 1)];
    from++; n++;
  }
  g_edgeFetched = from;
  portEXIT_CRITICAL(&g_mux);
  return from;
}

}  // namespace speed
