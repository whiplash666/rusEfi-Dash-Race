// Decodes every frame of the embedded logo and writes it as raw RGB565, tools/check_gif.py compares them with PIL.
#include <cstdio>
#include <vector>
#include "../gif_decode.h"
#include "../logo_gif.h"

int main(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : ".";
  GifReader gif;
  if (!gif.open(kLogoGif, kLogoGifSize)) { puts("open failed"); return 1; }
  printf("%dx%d, %d frames\n", gif.width(), gif.height(), gif.frames());
  std::vector<uint16_t> buf((size_t)gif.width() * gif.height());
  for (int k = 0; k < gif.frames(); k++) {
    int lo, hi;
    if (!gif.decode(k, buf.data(), &lo, &hi)) { printf("decode %d failed\n", k); return 1; }
    char path[256];
    snprintf(path, sizeof path, "%s/frame_%02d.raw", dir, k);
    FILE* f = fopen(path, "wb");
    fwrite(buf.data(), 2, buf.size(), f);
    fclose(f);
    printf("%d:%d..%d delay %u  ", k, lo, hi, (unsigned)gif.delayMs(k));
  }
  puts("");
  return 0;
}
