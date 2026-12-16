#pragma once
// LINK: the meeting point of all copies of the plugin inside one song.
// Every copy signs in when it loads. They share the ending settings, see each other's names and roles,
// and can read each other's recorded audio (the "tape"), so tracks can be fused.
// No JUCE in here. Locks are only used by the message thread; the audio thread gets atomics and a tape pointer.
#include "Dsp.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>

namespace gz
{

// The last ~10 seconds of one track, stored by song position, so every track uses the same addresses.
struct TrackTape
{
    History l, r;
    std::atomic<int64_t> from { 0 }, to { 0 };

    explicit TrackTape (float sr) { l.prepare ((int) (sr * 10.0f)); r.prepare ((int) (sr * 10.0f)); }
    int capacity() const { return l.size() - 64; }

    void write (int64_t songSample, const float* L, const float* R, int n)
    {
        const int64_t gap = songSample - to.load (std::memory_order_relaxed);
        if (gap > 2 || gap < -2) from.store (songSample);   // jumped: start a new recording
        for (int i = 0; i < n; ++i) { l.write (songSample + i, L[i]); r.write (songSample + i, R[i]); }
        const int64_t end = songSample + n;
        if (end - from.load (std::memory_order_relaxed) > capacity()) from.store (end - capacity());
        to.store (end, std::memory_order_release);
    }
    bool holds (double a, double b) const
    {
        return a >= (double) from.load() + 2.0 && b <= (double) to.load (std::memory_order_acquire) - 4.0;
    }
};

struct LinkMember
{
    std::atomic<uint32_t> uid { 0 };
    std::atomic<int> role { 0 }, askRole { -1 };       // askRole: another window wants this track to change its role
    std::atomic<float> level { 0.0f };
    std::atomic<int> order { 0 };

    std::string getName() const { const std::lock_guard<std::mutex> g (m); return name; }
    void setName (const std::string& s) { const std::lock_guard<std::mutex> g (m); name = s; }
    std::shared_ptr<TrackTape> getTape() const { const std::lock_guard<std::mutex> g (m); return tape; }
    void setTape (std::shared_ptr<TrackTape> t) { const std::lock_guard<std::mutex> g (m); tape = std::move (t); }

private:
    mutable std::mutex m;
    std::string name;
    std::shared_ptr<TrackTape> tape;
};

struct LinkGroup
{
    static constexpr int maxShared = 16;
    uint64_t id = 0;
    std::atomic<float> shared[maxShared];
    std::atomic<bool> filled { false };
    std::atomic<int> liveBar { 0 };      // EXPLODE pressed: the bar it lands on, 0 = use the typed bar

    LinkGroup() { for (auto& s : shared) s.store (0.0f); }

    std::vector<std::shared_ptr<LinkMember>> members() const { const std::lock_guard<std::mutex> g (m); return list; }
    std::shared_ptr<LinkMember> find (uint32_t uid) const
    {
        const std::lock_guard<std::mutex> g (m);
        for (auto& x : list) if (x->uid.load() == uid) return x;
        return nullptr;
    }
    // signs in. Two copies can arrive with the same number (a plugin that was copied to another track): the new one gets its own.
    void add (const std::shared_ptr<LinkMember>& me)
    {
        const std::lock_guard<std::mutex> g (m);
        uint32_t u = me->uid.load();
        bool clash = u == 0;
        for (auto& x : list) if (x != me && x->uid.load() == u) clash = true;
        while (clash)
        {
            u = hash2 (u + 1u, ++salt);
            clash = false;
            for (auto& x : list) if (x != me && x->uid.load() == u) clash = true;
        }
        me->uid.store (u);
        for (auto& x : list) if (x == me) return;
        me->order.store (++counter);
        list.push_back (me);
    }
    void remove (const std::shared_ptr<LinkMember>& me)
    {
        const std::lock_guard<std::mutex> g (m);
        list.erase (std::remove (list.begin(), list.end(), me), list.end());
    }
    bool empty() const { const std::lock_guard<std::mutex> g (m); return list.empty(); }

private:
    mutable std::mutex m;
    std::vector<std::shared_ptr<LinkMember>> list;
    int counter = 0;
    uint32_t salt = 1420u;
};

class LinkHub
{
public:
    static LinkHub& get() { static LinkHub h; return h; }

    // id 0: a fresh copy joins the song that is open. A known id: back to its own song.
    std::shared_ptr<LinkGroup> join (uint64_t id, const std::shared_ptr<LinkMember>& me, uint64_t newId)
    {
        const std::lock_guard<std::mutex> g (m);
        std::shared_ptr<LinkGroup> found;
        groups.erase (std::remove_if (groups.begin(), groups.end(), [] (const std::shared_ptr<LinkGroup>& x) { return x->empty(); }), groups.end());
        if (id == 0) { if (! groups.empty()) found = groups.back(); }
        else for (auto& x : groups) if (x->id == id) found = x;
        if (found == nullptr)
        {
            found = std::make_shared<LinkGroup>();
            found->id = id != 0 ? id : newId;
            groups.push_back (found);
        }
        found->add (me);
        return found;
    }

private:
    std::mutex m;
    std::vector<std::shared_ptr<LinkGroup>> groups;
};

} // namespace gz
