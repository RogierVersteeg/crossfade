# CrossFade

A personal fork of [CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader) for the Xteink
X3 / X4 / X4 Pro, focused on covers and the library. It continues
[RogierVersteeg/crossfade](https://github.com/RogierVersteeg/crossfade) (itself based on
[Chuckthe5th/crossfade](https://github.com/Chuckthe5th/crossfade)), re-applied on a newer CrossPoint.

The upstream release this tree is based on is recorded in [`.crossfade-base`](.crossfade-base).
The stock [README](README.md) is upstream's and is left untouched on purpose.

> Flashing custom firmware is at your own risk. Back up the device first and read upstream's README.

## What CrossFade adds

| Feature | Where | Notes |
| --- | --- | --- |
| CrossFade branding | boot screen, settings header, hotspot/host name, User-Agent | The sleep screen keeps the CrossPoint logo and name. |
| 10pt reader font | Reader > Text settings | Noto Sans only: upstream 2.x no longer ships a built-in Noto Serif. |
| Browse Books views | Settings > Library > File Browser View | Files (stock), Covers (paginated cover grid), Titles (title + author list). |
| Library as covers | Settings > Library > Library View | Home's Library entry opens upstream's list or a cover grid of recent books. |
| Cover grid direction | Settings > Library > Cover Grid Direction | Vertical (side buttons) or horizontal (front buttons) paging. |
| Series grouping | Settings > Library > Group by Series | Plus "Open Last-Read Series Directly" and a "Rebuild Library Index" action. |
| Book context menu | long-press Confirm in Covers / Titles | Mark as finished / unfinished, Pin to Home. |
| Pin a book to Home | Settings > Library > Pin Book to Home | Extra Home row, only shown when it fits the theme's layout. |
| Lyra Carousel theme | Settings > Display > UI Theme | Center cover with side covers and an icon menu; touch navigation on the X4 Pro. |
| Completion indicator | Settings > Library > Show Completion Indicator | Switch for upstream's Home progress, plus a side line (Classic) and bar (RoundedRaff). |
| Hide Button Hints | Settings > Controls | Frees the hint row, as touch devices already do. |
| Device Name | Settings > General | Sent as the device name to a KOReader sync server. |
| Reading stats | Settings > Library > Track Reading Stats | Opt-in. Adds "Reading Stats" to the reader menu and time labels on the Lyra Carousel. |
| Mark as finished in the reader | reader menu | Same store as the book context menu. |
| OPDS picker fix | OPDS | Backing out of a catalog returns to the server list instead of Home. |
| Updates from this fork | Settings > General > Check for updates | OTA looks at this fork's releases, never upstream's. |

### Dropped because CrossPoint 2.x now does it itself

| Old CrossFade feature | Upstream replacement |
| --- | --- |
| Automatic KOReader sync on sleep | KOReader Sync > **Sync On Sleep** |
| Transfer & Sync home row | File Transfer already offers the OPDS browser when its home slot is taken |
| Tabbed reader menu (Main / Bookmarks / Text) | Upstream's own reader menu styles, Bookmarks and Text Settings entries |
| Series metadata parsing, bounded `content.opf` parsing | Upstream's `ContentOpfParser` |
| Fork marker on `book.bin` | Dropped: the book cache is upstream's format again. CrossFade's own `library_index.bin` keeps its marker. |
| Pinned pioarduino core pre-script | Follow upstream's [toolchain setup](docs/contributing/getting-started.md#first-time-toolchain-setup) |

Not carried over: pull-on-open KOReader sync (upstream has no equivalent; use Sync Progress in the reader menu).

## Moving to a newer CrossPoint release

CrossFade is a short, linear series of commits on top of an upstream **tag**. Updating means
replaying that series onto the new tag:

```powershell
./scripts/crossfade-update.ps1 2.1.0
```

The script fetches upstream, keeps the old state on a `backup/crossfade-on-<old tag>` branch, runs
`git rebase --onto <new tag> <old tag>`, and records the new base in `.crossfade-base`. If the rebase
stops on a conflict, resolve it, `git add`, `git rebase --continue`, and finish with
`./scripts/crossfade-update.ps1 -Continue`. `git rerere` is enabled, so a resolution is remembered.

Afterwards: build (`pio run -e default`, and `-e x4pro` / `-e x4c` if you use them), test on the
device, then `git push --force-with-lease` (the history is rewritten by design).

### How the fork is laid out to keep that cheap

1. **Most of CrossFade is new files.** They never conflict; they only break when an upstream API
   they call changes, and the compiler points at the exact line.
2. **Hooks into upstream files are small, contiguous and marked `CrossFade`.** Search for them with
   `git grep -n "CrossFade" -- src lib`.
3. **Settings and strings live in one block each** (see below), instead of being spread through
   upstream's lists.
4. **Additions to upstream classes go in their own file** where C++ allows it (`EpubCrossFade.cpp`).
5. **Other languages are not touched** apart from the product name; new strings fall back to English.

### Where CrossFade touches upstream files

| Upstream file | What the hook does |
| --- | --- |
| `platformio.ini` | `[crosspoint] version` is CrossFade's own version number. |
| `lib/I18n/translations/english.yaml` | `STR_CROSSPOINT`, plus one block of CrossFade strings at the end of the file. |
| `lib/I18n/translations/*.yaml` | `STR_CROSSPOINT: "CrossFade"` only. If one conflicts, take upstream's file and re-apply that one line. |
| `src/CrossPointSettings.h/.cpp` | One "CrossFade settings" block; `UI_THEME` gains `LYRA_CAROUSEL`; device-name helpers; 10pt in `getReaderFontId()`. |
| `src/SettingsList.cpp`, `SettingsList.h` | One "CrossFade settings" block of `emit(...)` rows; theme name list. |
| `src/activities/settings/SettingsActivity.*` | Section mapping for the CrossFade rows, the index-rebuild action, the device-name editor. |
| `src/activities/settings/SettingsListActivity.cpp` | "CrossFade <version>" in the settings header. |
| `src/activities/home/HomeActivity.*` | Pinned row, Lyra Carousel navigation and thumbnails, routing of Browse Books / Library to the CrossFade views. |
| `src/activities/ActivityManager.*`, `ActivityResult.h` | `goTo…` entry points for the CrossFade screens, `HomeMenuItem::PINNED`, `BookActionResult`. |
| `src/components/UITheme.*`, `themes/BaseTheme.*`, `themes/lyra/LyraTheme.*`, `themes/roundedraff/*` | Carousel theme registration, hide-hints metric, `getMenuBottomEdge`, pin icon, exact-size thumbnail path, page indicator, progress bars. |
| `src/activities/reader/EpubReaderActivity.*`, `EpubReaderMenuActivity.*` | Reading-stats session hooks; "Mark as finished" and "Reading Stats" menu rows. |
| `src/activities/browser/OpdsBookBrowserActivity.*`, `settings/OpdsServerListActivity.cpp` | `hasParentActivity` back-navigation fix. |
| `src/MappedInputManager.*` | `frontLeftRightAreHorizontal()` for button-hint text on the X4C. |
| `src/main.cpp`, `src/fontIds.h`, `src/ReaderFontSizes.h`, `lib/EpdFont/builtinFonts/all.h`, `lib/EpdFont/scripts/build-font-ids.sh` | 10pt Noto Sans registration; loading the CrossFade stores at boot. |
| `src/sync/SyncEngine.cpp`, `lib/KOReaderSync/KOReaderSyncClient.cpp` | Device name in pushed progress. |
| `lib/Epub/Epub.h` (+ new `EpubCrossFade.cpp`), `lib/Xtc/Xtc.*`, `lib/JpegToBmpConverter`, `lib/PngToBmpConverter` | Exact-size, letterboxed thumbnails (`crop` parameter). |
| `lib/GfxRenderer/GfxRenderer.h` (+ new `GfxRendererCrossFade.cpp`) | `drawPerspectiveBitmap()` for the carousel's side covers. |
| `lib/hal/HalStorage.*` | `HalFile::getModifyTime()` for the library index. |
| `src/network/OtaUpdater.cpp` | Release URL of this fork. |
| branding one-liners | `lib/hal/HalSystem.cpp`, `src/network/HttpDownloader.cpp`, `src/activities/network/*`, `src/activities/boot_sleep/SleepActivity.cpp`, `src/images/Logo120.h` |

### If an update goes wrong

- A hook conflicts in a file upstream rewrote: take upstream's version of the file
  (`git checkout --theirs <file>` during a rebase means the CrossFade commit's side, `--ours` is
  upstream), then re-add the hook from the table above.
- An upstream release ships a feature CrossFade also has: prefer upstream's, delete CrossFade's, and
  add a row to the "Dropped" table.
- To undo an update completely: `git reset --hard backup/crossfade-on-<old tag>`.
