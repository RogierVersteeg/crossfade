// CrossFade additions to Epub, kept in their own file so upstream changes to Epub.cpp never
// conflict with them. Declared in the "CrossFade additions" block at the end of Epub.h.
#include <FsHelpers.h>
#include <HalStorage.h>
#include <JpegToBmpConverter.h>
#include <Logging.h>
#include <Memory.h>
#include <PngToBmpConverter.h>
#include <Txt.h>
#include <ZipFile.h>

#include "Epub.h"

std::string Epub::getThumbBmpPath(const int width, const int height) const {
  return cachePath + "/thumb_" + std::to_string(width) + "x" + std::to_string(height) + ".bmp";
}

bool Epub::generateThumbBmp(const int width, const int height) {
  const std::string outputPath = getThumbBmpPath(width, height);
  if (Storage.exists(outputPath.c_str())) return true;
  if (Txt::isTxtOrMd(filepath)) return false;

  // Use the loaded cache when there is one; otherwise locate the cover straight from the OPF,
  // without building spine/TOC caches (same approach as generateThumbBmpFromSource).
  std::string coverImageHref;
  if (bookMetadataCache && bookMetadataCache->isLoaded()) {
    coverImageHref = bookMetadataCache->coreMetadata.coverItemHref;
  } else {
    // Parser input and metadata outlive parsing but exceed the small task stack budget.
    auto metadata = makeUniqueNoThrow<BookMetadataCache::BookMetadata>();
    auto zip = makeUniqueNoThrow<ZipFile>(filepath);
    if (!metadata || !zip) {
      LOG_ERR("EBP", "OOM: cover metadata");
      return false;
    }
    if (!zip->open()) {
      LOG_ERR("EBP", "Could not open EPUB for cover metadata");
      return false;
    }
    if (!parseContentOpf(*metadata, /*writeSpineEntries=*/false, /*metadataOnly=*/false, zip.get())) return false;
    zip.reset();
    coverImageHref = std::move(metadata->coverItemHref);
  }
  setupCacheDir();

  const bool isJpg = FsHelpers::hasJpgExtension(coverImageHref);
  const bool isPng = FsHelpers::hasPngExtension(coverImageHref);
  bool success = false;
  if (!coverImageHref.empty() && (isJpg || isPng)) {
    const std::string tempPath = getCachePath() + (isJpg ? "/.cover.jpg" : "/.cover.png");
    if (!extractItemToFile(coverImageHref, tempPath)) return false;

    HalFile source;
    HalFile thumbBmp;
    if (Storage.openFileForRead("EBP", tempPath, source) && Storage.openFileForWrite("EBP", outputPath, thumbBmp)) {
      // crop=false: letterbox-contained, so neither output dimension exceeds the target box.
      success = isJpg ? JpegToBmpConverter::jpegFileTo1BitBmpStreamWithSize(source, thumbBmp, width, height, false)
                      : PngToBmpConverter::pngFileTo1BitBmpStreamWithSize(source, thumbBmp, width, height, false);
    }
    // Explicitly close() files before calling Storage.remove()
    source.close();
    thumbBmp.close();
    Storage.remove(tempPath.c_str());
    if (success) return true;
    Storage.remove(outputPath.c_str());
    LOG_ERR("EBP", "Failed to generate %dx%d thumb BMP", width, height);
  }

  // Write an empty bmp file to avoid generation attempts in the future
  HalFile placeholder;
  Storage.openFileForWrite("EBP", outputPath, placeholder);
  return false;
}
