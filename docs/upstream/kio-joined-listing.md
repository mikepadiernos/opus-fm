# KIO report draft: a joining KCoreDirLister receives items twice

This is a draft of a report for the KDE bug tracker. It tracks
[#1236](https://github.com/mikepadiernos/opus-fm/issues/1236) and the
[Folders listed twice at once](../CAVEATS.md#folders-listed-twice-at-once)
caveat. A maintainer files it at <https://bugs.kde.org> with their own KDE
account, then links the upstream bug from #1236 and the caveat.

- **Product:** frameworks-kio
- **Component:** KCoreDirLister
- **Version:** 6.33.0 (Fedora 44); the same code is in KIO `master` as of
  2026-12-29
- **Platform:** Linux

## Summary

KCoreDirLister: a lister that opens a folder another lister is still listing
receives some items twice.

## Description

When a second `KCoreDirLister` opens a URL that another lister is still
listing, it can receive some items in two `itemsAdded` signals. Views built on
`KDirModel` then show those files twice until the folder is listed again.

Applications hit this when two views open the same large or remote folder at
about the same time, for example two tabs or panes, or a view that is created
while the folder is still loading.

## Steps to reproduce

The reproduction in `kio-joined-listing/` uses only KIO and QtTest. Attach
`CMakeLists.txt` and `joinedlisting.cpp` to the report.

1. Create a folder with 1500 empty files, so that the file worker sends the
   entries in several batches.
2. Open it with lister A.
3. In lister A's first `itemsAdded` signal, open the same URL with lister B.
4. Wait until both listers finish, and count the items that lister B receives
   through `itemsAdded`.

From `docs/upstream`, run:

```sh
cmake -S kio-joined-listing -B build-joined -G Ninja
cmake --build build-joined
QT_QPA_PLATFORM=offscreen ./build-joined/joinedlisting
```

## Expected result

Lister B receives each of the 1500 items once.

## Actual result

Lister B receives 1701 items: 1500 distinct items, and the 201 items of the
second batch twice. It fails on every run, because lister B joins at a fixed
point in lister A's listing.

```text
FAIL!  : JoinedListingTest::joiningListerGetsEachItemOnce() Compared values are not the same
   Actual   (received.size()): 1701
   Expected (files)          : 1500
```

## Cause

In `KCoreDirListerCache::listDir()`, the "entry currently being listed" branch
does two things for the joining lister:

1. It adds the lister to the listers that are listing the URL, so
   `KCoreDirListerCache::slotEntries()` sends it each new batch as it arrives.
2. It creates a `CachedItemsJob` for the items listed so far. The job runs
   later, from the event loop, and `KCoreDirListerCache::emitItemsFromCache()`
   emits `itemU->lstItems` as they are when the job runs, not as they were when
   the lister joined.

A batch that arrives between the join and the cached job therefore reaches the
joining lister twice: live from `slotEntries()`, and again from
`emitItemsFromCache()`. The duplicate check in `slotEntries()` only stops one
job from repeating its own entries, so it doesn't catch this.

## Suggested fix

Either of these would send each item once:

- Snapshot the items when the lister joins: store the `lstItems` known at that
  point in the `CachedItemsJob`, and emit only those in `emitItemsFromCache()`.
- Don't send live batches to a joining lister until its `CachedItemsJob` has
  run, so that the job emits everything listed up to that point and later
  batches arrive live.

## Workaround in Plasma Opus

Folder views, the folder tree and the Yazi parent column check for items they
show twice once their listing finishes, and for a few seconds afterwards while
the cached items can still arrive. They then list the folder again from KIO's
cache. See `src/app/listingduplicates.h` and `tests/duplicatelistingtest.cpp`.
