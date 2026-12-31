// Fixed size log history and the paging arithmetic. No Arduino dependencies.
#ifndef DISPLAY_LOG_RING_H
#define DISPLAY_LOG_RING_H

#include <stdint.h>
#include <string.h>

#define LOG_ENTRY_TEXT_LEN   151

typedef struct {
  uint32_t epoch;                      // GMT seconds
  uint32_t millis;                     // Since boot, shown until the clock is set
  uint8_t  severity;                   // sev_t
  char     text[LOG_ENTRY_TEXT_LEN];
} logEntry_t;

// Entries are numbered from 0 for ever; the oldest are overwritten
typedef struct {
  logEntry_t *entry;
  uint32_t    capacity;
  uint32_t    next;                    // Number the next entry will get
} logRing_t;

inline uint32_t log_ring_oldest(const logRing_t &r) {
  return (r.next > r.capacity) ? (r.next - r.capacity) : 0;
}

inline void log_ring_add(logRing_t &r, const uint32_t epoch, const uint32_t ms, const uint8_t severity, const char *text) {
  if (!r.entry) {
    return;
  }
  logEntry_t &e = r.entry[r.next % r.capacity];
  e.epoch    = epoch;
  e.millis   = ms;
  e.severity = severity;
  strncpy(e.text, text, sizeof(e.text) - 1);
  e.text[sizeof(e.text) - 1] = 0;
  r.next++;
}

inline bool log_ring_get(const logRing_t &r, const uint32_t number, logEntry_t &out) {
  if (!r.entry || (number >= r.next) || (number < log_ring_oldest(r))) {
    return false;
  }
  out = r.entry[number % r.capacity];
  return true;
}


// ---- paging. rows(number) says how many screen rows that entry needs ----

typedef struct {
  bool     follow;                     // Show the newest, scrolling as entries arrive
  uint32_t end;                        // When not following: one past the last entry shown
} logView_t;

typedef struct {
  uint32_t start;                      // First entry shown
  uint32_t end;                        // One past the last
} logRange_t;

template <class Rows>
logRange_t log_view_range(const logView_t &view, const uint32_t oldest, const uint32_t next,
                          const uint32_t screenRows, Rows rows) {

  if (next == oldest) {
    return { oldest, oldest };
  }

  uint32_t end = (view.follow || (view.end > next)) ? next : view.end;
  if (end <= oldest) {
    end = oldest + 1;                  // What was being read has been overwritten
  }

  uint32_t start = end;
  uint32_t used  = 0;
  while (start > oldest) {
    uint32_t need = rows(start - 1);
    if (used && ((used + need) > screenRows)) {
      break;
    }
    used += need;
    start--;
  }

  // Paged back to the beginning: fill the screen downwards from the oldest entry
  if (!view.follow && (start == oldest)) {
    end  = start;
    used = 0;
    while (end < next) {
      uint32_t need = rows(end);
      if (used && ((used + need) > screenRows)) {
        break;
      }
      used += need;
      end++;
    }
  }

  return { start, end };

}

template <class Rows>
void log_view_older(logView_t &view, const uint32_t oldest, const uint32_t next, const uint32_t screenRows, Rows rows) {
  logRange_t shown = log_view_range(view, oldest, next, screenRows, rows);
  if (shown.start > oldest) {
    view.follow = false;
    view.end    = shown.start;
  }
}

template <class Rows>
void log_view_newer(logView_t &view, const uint32_t oldest, const uint32_t next, const uint32_t screenRows, Rows rows) {
  if (view.follow) {
    return;
  }
  uint32_t end  = log_view_range(view, oldest, next, screenRows, rows).end;
  uint32_t used = 0;
  while (end < next) {
    uint32_t need = rows(end);
    if (used && ((used + need) > screenRows)) {
      break;
    }
    used += need;
    end++;
  }
  view.end    = end;
  view.follow = (end >= next);
}

#endif
