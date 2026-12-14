#pragma once
// ============================================================================
// EventLog.h - Module M12: the message log ("You hit the goblin for 5.")
//
// DSA: Queue (first in, first out), see ds/Queue.h.
//      New messages are enqueued at the back; when there are more than 8 the
//      OLDEST one is dequeued from the front. That is exactly the behaviour of
//      a queue, so the log needs nothing else.
// Used by: World::log, written by Combat.h and Actions.h, drawn by the HUD.
// ============================================================================
#include <string>
#include "../ds/Queue.h"

// The kind is only used to choose a text colour in the window version.
enum LogKind { LOG_INFO, LOG_GOOD, LOG_BAD, LOG_LOOT, LOG_SPECIAL };

class EventLog {
    struct Line { std::string text; LogKind kind; };
    Queue<Line> q;                       // oldest message at the front
public:
    static const int MAX_LINES = 8;

    // O(1). Adds a message and throws the oldest one away if the log is full.
    void add(const std::string& msg, LogKind kind = LOG_INFO) {
        q.enqueue({ msg, kind });
        if (q.size() > MAX_LINES) q.dequeue();
    }
    int size() const { return q.size(); }
    const std::string& at(int i) const { return q.at(i).text; }   // 0 = oldest
    LogKind kindAt(int i) const { return q.at(i).kind; }
    void clear() { q.clear(); }
};
