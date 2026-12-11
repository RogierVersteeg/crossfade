#pragma once

#include <HalStorage.h>

#include <cstdint>
#include <string>

// CrossFade: read-only view of an EPUB's progress.bin for list/grid subtitles ("page/pages").
namespace CrossFadeProgress {

// Reads spine index, page number and (when stored) the chapter page count. Returns false when no
// progress is cached; pageCount stays 0 for the old 4-byte format.
inline bool loadProgress(const std::string& cachePath, int& spineIndex, int& pageNumber, int& pageCount) {
  HalFile f;
  if (!Storage.openFileForRead("CFP", cachePath + "/progress.bin", f)) return false;
  uint8_t data[10];
  const int dataSize = f.read(data, sizeof(data));
  if (dataSize != 4 && dataSize != 6 && dataSize != 10) return false;

  spineIndex = data[0] + (data[1] << 8);
  pageNumber = data[2] + (data[3] << 8);
  if (pageNumber == UINT16_MAX) pageNumber = 0;  // in-memory navigation sentinel, never a real page
  pageCount = dataSize >= 6 ? data[4] + (data[5] << 8) : 0;
  return true;
}

}  // namespace CrossFadeProgress
