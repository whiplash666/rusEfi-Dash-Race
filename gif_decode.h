#pragma once

// Minimal GIF reader for a GIF kept in memory (flash). Decodes single frames to RGB565.
//
// Supports what the start-up logo needs: frames drawn on a transparent canvas (shown here as black), global or
// local palettes, transparency, LZW. Not supported: interlaced frames. Every frame is decoded on its own (as with
// disposal "restore to background"), so frames can be decoded in any order and skipped.

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#endif

class GifReader {
 public:
  static constexpr int kMaxFrames = 64;

  ~GifReader() { free(lzw_); }

  bool open(const uint8_t* data, size_t size) {
    data_ = data;
    size_ = size;
    count_ = 0;
    if (size < 13 || memcmp(data, "GIF8", 4) != 0) return false;
    w_ = rd16(data + 6);
    h_ = rd16(data + 8);
    const uint8_t flags = data[10];
    size_t pos = 13;
    gct_ = nullptr;
    gsize_ = 0;
    if (flags & 0x80) {
      gsize_ = 2 << (flags & 7);
      gct_ = data + pos;
      pos += 3 * gsize_;
    }

    bool tflag = false;
    uint8_t tidx = 0;
    uint16_t delay = 0;
    while (pos < size) {
      const uint8_t b = data[pos];
      if (b == 0x21) {  // extension
        if (pos + 2 >= size) return false;
        if (data[pos + 1] == 0xF9 && pos + 7 < size) {  // graphic control: flags, delay (1/100 s), transparent index
          tflag = data[pos + 3] & 1;
          delay = rd16(data + pos + 4);
          tidx = data[pos + 6];
        }
        pos = skipBlocks(pos + 2);
      } else if (b == 0x2C) {  // image
        if (count_ >= kMaxFrames || pos + 10 >= size) return false;
        Frame& f = frame_[count_++];
        f.offset = (uint32_t)pos;
        f.transparent = tflag;
        f.tidx = tidx;
        f.delayMs = delay * 10;
        const uint8_t fl = data[pos + 9];
        pos += 10;
        if (fl & 0x80) pos += 3 * (2 << (fl & 7));
        pos = skipBlocks(pos + 1);  // LZW minimum code size, then the data blocks
        tflag = false;
      } else if (b == 0x3B) {
        break;
      } else {
        return false;
      }
      if (pos == (size_t)-1) return false;
    }
    if (count_ == 0 || w_ == 0 || h_ == 0) return false;
    if (!lzw_) lzw_ = (uint8_t*)allocInternal(kLzwBytes);
    return lzw_ != nullptr;
  }

  int width() const { return w_; }
  int height() const { return h_; }
  int frames() const { return count_; }
  uint32_t delayMs(int k) const { return frame_[k].delayMs; }

  // Decodes frame k into dst (width * height pixels, RGB565 in native order, transparent = 0).
  // minX / maxX (optional) return the first and last column that holds a non-black pixel, -1 when there is none.
  bool decode(int k, uint16_t* dst, int* minX = nullptr, int* maxX = nullptr) {
    if (k < 0 || k >= count_ || !lzw_) return false;
    const Frame& fr = frame_[k];
    const uint8_t* p = data_ + fr.offset;
    const uint8_t* end = data_ + size_;
    const int fx = rd16(p + 1), fy = rd16(p + 3), fw = rd16(p + 5), fh = rd16(p + 7);
    const uint8_t fl = p[9];
    p += 10;
    if (fl & 0x40) return false;  // interlaced

    const uint8_t* table = gct_;
    int tsize = gsize_;
    if (fl & 0x80) {
      tsize = 2 << (fl & 7);
      table = p;
      p += 3 * tsize;
    }
    if (!table) return false;
    uint16_t pal[256] = {0};
    for (int i = 0; i < tsize; i++) pal[i] = (uint16_t)(((table[3 * i] >> 3) << 11) | ((table[3 * i + 1] >> 2) << 5) | (table[3 * i + 2] >> 3));
    if (fr.transparent) pal[fr.tidx] = 0;

    const int minCode = *p++;
    if (minCode < 2 || minCode > 11) return false;
    memset(dst, 0, (size_t)w_ * h_ * sizeof(uint16_t));

    uint16_t* prefix = (uint16_t*)lzw_;
    uint8_t* suffix = lzw_ + 4096 * sizeof(uint16_t);
    uint8_t* stk = suffix + 4096;

    const int clear = 1 << minCode, eoi = clear + 1;
    int next = eoi + 1, size = minCode + 1, mask = (1 << size) - 1;
    int prev = -1;
    uint8_t first = 0;

    int blockLeft = 0;
    uint32_t bitBuf = 0;
    int bitCnt = 0;
    int px = 0, py = 0, written = 0;
    const int total = fw * fh;
    int lo = w_, hi = -1;
    bool ended = false;

    auto emit = [&](uint8_t idx) {
      const int x = fx + px, y = fy + py;
      if (x < w_ && y < h_) {
        const uint16_t v = pal[idx];
        dst[y * w_ + x] = v;
        if (v) {
          if (x < lo) lo = x;
          if (x > hi) hi = x;
        }
      }
      written++;
      if (++px == fw) {
        px = 0;
        py++;
      }
    };

    while (written < total && !ended) {
      while (bitCnt < size) {  // next data byte, hopping over the sub-block lengths
        while (blockLeft == 0) {
          if (p >= end) { ended = true; break; }
          blockLeft = *p++;
          if (blockLeft == 0) { ended = true; break; }
        }
        if (ended || p >= end) { ended = true; break; }
        bitBuf |= (uint32_t)(*p++) << bitCnt;
        blockLeft--;
        bitCnt += 8;
      }
      if (ended) break;
      int code = bitBuf & mask;
      bitBuf >>= size;
      bitCnt -= size;

      if (code == clear) {
        size = minCode + 1;
        mask = (1 << size) - 1;
        next = eoi + 1;
        prev = -1;
        continue;
      }
      if (code == eoi) break;
      if (prev < 0) {
        if (code >= clear) break;
        first = (uint8_t)code;
        emit(first);
        prev = code;
        continue;
      }

      const int in = code;
      int sp = 0;
      if (code >= next) {
        if (code > next) break;  // corrupt
        stk[sp++] = first;
        code = prev;
      }
      while (code >= clear && sp < 4095) {
        stk[sp++] = suffix[code];
        code = prefix[code];
      }
      first = (uint8_t)code;
      stk[sp++] = first;
      while (sp) emit(stk[--sp]);

      if (next < 4096) {
        prefix[next] = (uint16_t)prev;
        suffix[next] = first;
        next++;
        if (next == (1 << size) && size < 12) {
          size++;
          mask = (1 << size) - 1;
        }
      }
      prev = in;
    }

    if (minX) *minX = hi < 0 ? -1 : lo;
    if (maxX) *maxX = hi;
    return true;
  }

 private:
  struct Frame {
    uint32_t offset;
    uint32_t delayMs;
    bool transparent;
    uint8_t tidx;
  };
  static constexpr size_t kLzwBytes = 4096 * 2 + 4096 + 4096;

  static int rd16(const uint8_t* p) { return p[0] | p[1] << 8; }

  // pos points at a sub-block length byte; returns the position after the terminating zero block
  size_t skipBlocks(size_t pos) const {
    while (pos < size_) {
      const uint8_t n = data_[pos];
      pos += 1 + n;
      if (n == 0) return pos;
    }
    return (size_t)-1;
  }

  static void* allocInternal(size_t bytes) {
#if defined(ESP_PLATFORM)
    return heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    return malloc(bytes);
#endif
  }

  const uint8_t* data_ = nullptr;
  size_t size_ = 0;
  const uint8_t* gct_ = nullptr;
  int gsize_ = 0;
  int w_ = 0, h_ = 0, count_ = 0;
  uint8_t* lzw_ = nullptr;
  Frame frame_[kMaxFrames];
};
