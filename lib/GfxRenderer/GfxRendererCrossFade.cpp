// CrossFade additions to GfxRenderer, kept in their own file so upstream changes to
// GfxRenderer.cpp never conflict with them. Declared in GfxRenderer.h.
#include <Logging.h>

#include <algorithm>
#include <cstdlib>

#include "FontCacheManager.h"
#include "GfxRenderer.h"

// See the header comment: ported from CrossInk's GfxRenderer, adapted to this file's own
// malloc/free row-buffer pattern (drawBitmap, above) instead of CrossInk's pooled scratch
// allocator, which this fork doesn't have.
void GfxRenderer::drawPerspectiveBitmap(const Bitmap& bitmap, const int x, const int y, const int w, const int hL,
                                        const int hR) const {
  if (fontCacheManager_ && fontCacheManager_->isScanning()) return;
  if (w <= 0 || hL <= 0 || hR <= 0) return;

  const int srcW = bitmap.getWidth();
  const int srcH = bitmap.getHeight();
  if (srcW <= 0 || srcH <= 0) return;

  const int hMax = std::max(hL, hR);
  const int screenW = getScreenWidth();
  const int screenH = getScreenHeight();
  const bool topDown = bitmap.isTopDown();

  const int outputRowSize = (srcW + 3) / 4;
  auto* outputRow = static_cast<uint8_t*>(malloc(outputRowSize));
  auto* rowBytes = static_cast<uint8_t*>(malloc(bitmap.getRowBytes()));
  if (!outputRow || !rowBytes) {
    LOG_ERR("GFX", "!! Failed to allocate BMP row buffers (perspective)");
    free(outputRow);
    free(rowBytes);
    return;
  }

  for (int srcY = 0; srcY < srcH; srcY++) {
    if (bitmap.readNextRow(outputRow, rowBytes) != BmpReaderError::Ok) {
      LOG_ERR("GFX", "Failed to read row %d from bitmap (perspective)", srcY);
      free(outputRow);
      free(rowBytes);
      return;
    }
    const int srcRowIndex = topDown ? srcY : (srcH - 1 - srcY);

    for (int dx = 0; dx < w; dx++) {
      const int colH = (w == 1) ? hL : (hL + (hR - hL) * dx / (w - 1));
      if (colH <= 0) continue;
      const int colTop = (hMax - colH) / 2;
      const int screenX = x + dx;
      if (screenX < 0 || screenX >= screenW) continue;

      const int srcX = (dx * srcW) / w;
      const uint8_t val = (outputRow[srcX / 4] >> (6 - ((srcX * 2) % 8))) & 0x3;

      const int dstYStart = (srcRowIndex * colH) / srcH;
      const int dstYEnd = ((srcRowIndex + 1) * colH) / srcH;
      for (int dy = dstYStart; dy < dstYEnd; ++dy) {
        const int screenY = y + colTop + dy;
        if (screenY < 0 || screenY >= screenH) continue;

        if (renderMode == BW && val < 3) {
          drawPixel(screenX, screenY);
        } else if (renderMode == GRAYSCALE_MSB && (val == 1 || val == 2)) {
          drawPixel(screenX, screenY, false);
        } else if (renderMode == GRAYSCALE_LSB && val == 1) {
          drawPixel(screenX, screenY, false);
        }
      }
    }
  }

  free(outputRow);
  free(rowBytes);
}
