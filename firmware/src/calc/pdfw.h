#pragma once
// Minimal PDF writer (2026-11-28): A4 pages, the standard fonts Helvetica, Helvetica-Bold
// and Symbol (not embedded, every reader has them), lines, rectangles, circles, paths,
// filled squares for a QR code, and baseline JPEG photos passed through as they are
// (DCTDecode, 2026-12-02; only the host tool adds them). No compression: a two-page report
// without photos is about 40 KB. Arduino-free, so the same code writes report.pdf on the stand and in the host
// tool tools/report_pdf (docs/10-firmware.md §12).
//
// Output goes through a sink callback in pieces; only the content of the current page is
// held in memory (std::string, a few 10 KB, PSRAM on the ESP32-S3).
// Coordinates in points (1/72 inch), origin bottom left, as PDF has it.
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "pdffont.h"

namespace calc { namespace pdf {

using Sink = bool (*)(void* ctx, const char* p, size_t n);

struct Color { float r, g, b; };
inline Color rgb(uint32_t c) {
  return {((c >> 16) & 0xFF) / 255.0f, ((c >> 8) & 0xFF) / 255.0f, (c & 0xFF) / 255.0f};
}

constexpr float A4_W = 595.28f, A4_H = 841.89f;

// One glyph after mapping: font 0 Helvetica (regular or bold by the caller), 2 Symbol.
struct Glyph { uint8_t font; uint8_t code; };

// UTF-8 -> WinAnsi byte, or a Symbol glyph for the few signs WinAnsi lacks.
inline Glyph mapCp(uint32_t cp) {
  if (cp >= 0x20 && cp < 0x7F) return {0, static_cast<uint8_t>(cp)};
  if (cp >= 0xA0 && cp <= 0xFF) return {0, static_cast<uint8_t>(cp)};
  switch (cp) {
    case 0x20AC: return {0, 0x80};   // euro
    case 0x2026: return {0, 0x85};   // ellipsis
    case 0x2018: return {0, 0x91}; case 0x2019: return {0, 0x92};
    case 0x201C: return {0, 0x93}; case 0x201D: return {0, 0x94};
    case 0x2022: return {0, 0x95};   // bullet
    case 0x2013: return {0, 0x96};   // en dash
    case 0x2014: return {0, 0x97};   // em dash
    case 0x2212: return {0, 0x96};   // minus sign: en dash
    case 0x03C3: return {2, 0x73};   // sigma
    case 0x0394: case 0x2206: return {2, 0x44};   // Delta
    case 0x03C9: return {2, 0x77};   // omega
    case 0x03BD: return {2, 0x6E};   // nu
    case 0x2264: return {2, 0xA3};   // <=
    case 0x2265: return {2, 0xB3};   // >=
    case 0x2192: return {2, 0xAE};   // arrow right
    default: return {0, '?'};
  }
}

// Next code point of a UTF-8 string; advances p. Invalid bytes come back as '?'.
inline uint32_t nextCp(const char*& p) {
  const uint8_t c = static_cast<uint8_t>(*p++);
  if (c < 0x80) return c;
  int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : -1;
  if (n < 0) return '?';
  uint32_t cp = c & (0x3F >> n);
  while (n-- > 0) {
    const uint8_t d = static_cast<uint8_t>(*p);
    if ((d & 0xC0) != 0x80) return '?';
    cp = (cp << 6) | (d & 0x3F); p++;
  }
  return cp;
}

inline float glyphW(Glyph g, bool bold) {
  if (g.font == 2) {
    for (size_t i = 0; i < sizeof(pdffont::SYM_CODE); i++) if (pdffont::SYM_CODE[i] == g.code) return pdffont::SYM_W[i];
    return 600;
  }
  if (g.code < 32) return 0;
  return (bold ? pdffont::HELV_BOLD : pdffont::HELV)[g.code - 32];
}

class Doc {
 public:
  Doc(Sink sink, void* ctx) : sink_(sink), ctx_(ctx) {}

  // Header and the reserved objects: 1 catalog, 2 page tree, 3-5 fonts, 6 info.
  void begin(const char* title, const char* subject) {
    title_ = title ? title : ""; subject_ = subject ? subject : "";
    off_.assign(6, 0);
    put("%PDF-1.4\n%\xE2\xE3\xCF\xD3\n");
  }
  void newPage() { c_.clear(); c_.reserve(48 * 1024); pageImgs_.clear(); }
  void endPage() {
    const int content = obj();
    char h[48]; snprintf(h, sizeof(h), "<< /Length %u >>\nstream\n", static_cast<unsigned>(c_.size()));
    put(h); put(c_.data(), c_.size()); put("\nendstream\nendobj\n");
    const int page = obj();
    std::string xo;
    for (size_t i = 0; i < pageImgs_.size(); i++)
      xo += "/Im" + std::to_string(pageImgs_[i]) + " " + std::to_string(imgObj_[pageImgs_[i]]) + " 0 R ";
    if (!xo.empty()) xo = " /XObject << " + xo + ">>";
    char p[256];
    snprintf(p, sizeof(p), "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.2f %.2f] "
             "/Resources << /Font << /F1 3 0 R /F2 4 0 R /F3 5 0 R >>", A4_W, A4_H);
    put(p); put(xo.c_str());
    snprintf(p, sizeof(p), " >> /Contents %d 0 R >>\nendobj\n", content);
    put(p);
    pages_.push_back(page);
    c_.clear();
  }
  // Fonts, page tree, catalog, info, cross-reference table. true if the sink took everything.
  bool finish() {
    const char* names[3] = {"Helvetica", "Helvetica-Bold", "Symbol"};
    for (int i = 0; i < 3; i++) {
      at(3 + i);
      char f[160];
      snprintf(f, sizeof(f), "<< /Type /Font /Subtype /Type1 /BaseFont /%s%s >>\nendobj\n", names[i],
               i < 2 ? " /Encoding /WinAnsiEncoding" : "");
      put(f);
    }
    at(2);
    std::string k = "<< /Type /Pages /Count " + std::to_string(pages_.size()) + " /Kids [";
    for (int p : pages_) k += std::to_string(p) + " 0 R ";
    k += "] >>\nendobj\n";
    put(k.c_str());
    at(1); put("<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
    at(6); put("<< /Producer (vmrr stand firmware) /Title "); putStr(title_.c_str());
    put(" /Subject "); putStr(subject_.c_str()); put(" >>\nendobj\n");
    const uint32_t xref = pos_;
    char t[64]; snprintf(t, sizeof(t), "xref\n0 %u\n0000000000 65535 f \n", static_cast<unsigned>(off_.size() + 1));
    put(t);
    for (uint32_t o : off_) { snprintf(t, sizeof(t), "%010u 00000 n \n", static_cast<unsigned>(o)); put(t); }
    snprintf(t, sizeof(t), "trailer\n<< /Size %u /Root 1 0 R /Info 6 0 R >>\nstartxref\n%u\n%%%%EOF\n",
             static_cast<unsigned>(off_.size() + 1), static_cast<unsigned>(xref));
    put(t);
    return ok_;
  }

  // ---- graphics state
  void fillColor(Color c)   { op("%.3f %.3f %.3f rg\n", c.r, c.g, c.b); }
  void strokeColor(Color c) { op("%.3f %.3f %.3f RG\n", c.r, c.g, c.b); }
  void lineWidth(float w)   { op("%.2f w\n", w); }
  void roundCaps()          { c_ += "1 J 1 j\n"; }
  void buttCaps()           { c_ += "0 J 0 j\n"; }
  void dash(float on, float off) { if (on > 0) op("[%.1f %.1f] 0 d\n", on, off); else c_ += "[] 0 d\n"; }

  // ---- shapes
  void line(float x1, float y1, float x2, float y2) { op("%.2f %.2f m %.2f %.2f l S\n", x1, y1, x2, y2); }
  void rect(float x, float y, float w, float h, bool fill, bool stroke) {
    op("%.2f %.2f %.2f %.2f re %s\n", x, y, w, h, fill && stroke ? "B" : fill ? "f" : "S");
  }
  void circle(float x, float y, float r, bool fill, bool stroke) {
    const float k = 0.5523f * r;
    op("%.2f %.2f m ", x + r, y);
    op("%.2f %.2f %.2f %.2f %.2f %.2f c ", x + r, y + k, x + k, y + r, x, y + r);
    op("%.2f %.2f %.2f %.2f %.2f %.2f c ", x - k, y + r, x - r, y + k, x - r, y);
    op("%.2f %.2f %.2f %.2f %.2f %.2f c ", x - r, y - k, x - k, y - r, x, y - r);
    op("%.2f %.2f %.2f %.2f %.2f %.2f c ", x + k, y - r, x + r, y - k, x + r, y);
    c_ += fill && stroke ? "B\n" : fill ? "f\n" : "S\n";
  }
  void moveTo(float x, float y) { op("%.2f %.2f m ", x, y); }
  void lineTo(float x, float y) { op("%.2f %.2f l ", x, y); }
  void strokePath() { c_ += "S\n"; }
  void fillPath()   { c_ += "h f\n"; }

  // ---- images
  // Writes a baseline JPEG as an image object right away (the page content is still being
  // buffered) and returns its handle for drawImage, -1 if it is not a JPEG this reader handles.
  int jpeg(const uint8_t* p, size_t n) {
    int w = 0, h = 0, comp = 0;
    if (!jpegSize(p, n, w, h, comp) || (comp != 1 && comp != 3)) return -1;
    const int o = obj();
    char d[200];
    snprintf(d, sizeof(d), "<< /Type /XObject /Subtype /Image /Width %d /Height %d /ColorSpace /%s "
             "/BitsPerComponent 8 /Filter /DCTDecode /Length %u >>\nstream\n", w, h,
             comp == 1 ? "DeviceGray" : "DeviceRGB", static_cast<unsigned>(n));
    put(d); put(reinterpret_cast<const char*>(p), n); put("\nendstream\nendobj\n");
    imgObj_.push_back(o); imgW_.push_back(w); imgH_.push_back(h);
    return static_cast<int>(imgObj_.size()) - 1;
  }
  float imageAspect(int im) const { return static_cast<float>(imgW_[im]) / static_cast<float>(imgH_[im]); }
  // Draws image im into the box x, y (bottom left), w x h.
  void drawImage(int im, float x, float y, float w, float h) {
    if (im < 0 || im >= static_cast<int>(imgObj_.size())) return;
    op("q %.2f 0 0 %.2f %.2f %.2f cm /Im%d Do Q\n", w, h, x, y, im);
    for (int k : pageImgs_) if (k == im) return;
    pageImgs_.push_back(im);
  }
  // Size and number of components from the SOF marker of a JPEG.
  static bool jpegSize(const uint8_t* p, size_t n, int& w, int& h, int& comp) {
    if (n < 4 || p[0] != 0xFF || p[1] != 0xD8) return false;
    size_t i = 2;
    while (i + 9 < n) {
      if (p[i] != 0xFF) return false;
      const uint8_t m = p[i + 1];
      const size_t len = (static_cast<size_t>(p[i + 2]) << 8) | p[i + 3];
      if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
        h = (p[i + 5] << 8) | p[i + 6]; w = (p[i + 7] << 8) | p[i + 8]; comp = p[i + 9];
        return w > 0 && h > 0;
      }
      i += 2 + len;
    }
    return false;
  }

  // ---- text
  float width(const char* s, float size, bool bold) const {
    float w = 0;
    for (const char* p = s; *p;) w += glyphW(mapCp(nextCp(p)), bold);
    return w * size / 1000.0f;
  }
  // align 'l', 'c' or 'r' at x; y is the baseline.
  void text(float x, float y, const char* s, float size, bool bold, Color col, char align = 'l') {
    const float w = width(s, size, bold);
    if (align == 'r') x -= w; else if (align == 'c') x -= w / 2;
    fillColor(col);
    // Runs of the same font, each its own BT/ET at its own x.
    const char* p = s;
    std::string run; int runFont = -1; float runX = x, cx = x;
    auto flush = [&]() {
      if (run.empty()) return;
      const int f = runFont == 2 ? 3 : (bold ? 2 : 1);
      op("BT /F%d %.2f Tf %.2f %.2f Td (", f, size, runX, y);
      c_ += run; c_ += ") Tj ET\n";
      run.clear();
    };
    while (*p) {
      const Glyph g = mapCp(nextCp(p));
      if (static_cast<int>(g.font) != runFont) { flush(); runFont = g.font; runX = cx; }
      appendEsc(run, g.code);
      cx += glyphW(g, bold) * size / 1000.0f;
    }
    flush();
  }

 private:
  Sink sink_; void* ctx_;
  bool ok_ = true;
  uint32_t pos_ = 0;
  std::vector<uint32_t> off_;
  std::vector<int> pages_;
  std::vector<int> imgObj_, imgW_, imgH_, pageImgs_;
  std::string c_, title_, subject_;

  void put(const char* s) { put(s, strlen(s)); }
  void put(const char* s, size_t n) { if (ok_ && n) ok_ = sink_(ctx_, s, n); pos_ += n; }
  void at(int num) { off_[num - 1] = pos_; char h[24]; snprintf(h, sizeof(h), "%d 0 obj\n", num); put(h); }
  int obj() { off_.push_back(0); const int n = static_cast<int>(off_.size()); at(n); return n; }
  void op(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[160]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof(b), fmt, a); va_end(a);
    // A NaN or inf coordinate would make the page unreadable from here on; drop the operator.
    if (strstr(b, "nan") || strstr(b, "inf")) return;
    c_ += b;
  }
  static void appendEsc(std::string& s, uint8_t c) {
    if (c == '(' || c == ')' || c == '\\') { s += '\\'; s += static_cast<char>(c); }
    else if (c < 0x20 || c >= 0x80) { char o[6]; snprintf(o, sizeof(o), "\\%03o", c); s += o; }
    else s += static_cast<char>(c);
  }
  void putStr(const char* utf8) {
    std::string s = "(";
    for (const char* p = utf8; *p;) appendEsc(s, mapCp(nextCp(p)).code);
    s += ")"; put(s.c_str());
  }
};

}  }  // namespace calc::pdf
