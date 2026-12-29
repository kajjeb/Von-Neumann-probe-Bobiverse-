#pragma once
// The probe's side of the radio: finds BobNet, hears each TICK, and sends its report until
// BobNet answers. No Arduino code; time comes in as milliseconds.
//
// Searching: ESP-NOW only works when both boards are on the same WiFi channel, and the probe does
// not know BobNet's. It broadcasts its report on one channel, waits, and moves to the next; after all
// 13 it rests a while. Any TICK from BobNet ends the search.
#include <stdint.h>

#include "BobMessages.h"

namespace boblink {

class ProbeLink {
public:
    static constexpr uint32_t kRetryMs = 300;
    static constexpr uint8_t kMaxTries = 5;
    static constexpr uint32_t kSearchStepMs = 400;
    static constexpr uint32_t kSearchRestMs = 10000;
    static constexpr uint8_t kChannels = 13;

    explicit ProbeLink(Radio& radio) : radio_(radio) {}

    // The report's contents (name, position...). Set it before poll() sends.
    void setReport(const Report& r) { report_ = r; }

    bool connected() const { return connected_; }
    const Mac& gateway() const { return gateway_; }
    uint8_t slot() const { return slot_; }
    bool reporting() const { return pending_; }

    // True once when the search wants the radio moved to the next channel.
    bool takeChannelStep() {
        const bool s = channelStep_;
        channelStep_ = false;
        return s;
    }

    // A received packet. True if it is a TICK from BobNet, copied into `out`: the caller lives
    // up to it (Life::advance) and calls report() if it lived anything.
    bool onReceive(const Mac& from, const uint8_t* buf, size_t len, uint32_t nowMs, Tick& out) {
        Tick t;
        if (!decode(buf, len, Type::Tick, t)) return false;
        if (connected_ && from != gateway_) return false;
        if (!connected_) {
            connected_ = true;
            gateway_ = from;
            radio_.addPeer(from);
            channelStep_ = false;
            nextSendMs_ = nowMs;   // the hello still waiting goes straight to BobNet
        }
        heardMs_ = nowMs;
        intervalS_ = t.intervalS;
        if (t.reply) {
            slot_ = t.slot;
            if (pending_ && t.ack == seq_) pending_ = false;
        }
        out = t;
        return true;
    }

    // Queues a report. It goes out after the probe's own slot, so five probes do not answer a
    // broadcast TICK at the same moment (jitterMs: a small random number).
    void report(uint32_t nowMs, uint32_t jitterMs) {
        pending_ = true;
        tries_ = 0;
        seq_++;
        nextSendMs_ = nowMs + 450 + 60u * slot_ + jitterMs;
    }

    void poll(uint32_t nowMs) {
        // Nothing for two TICKs: BobNet is gone or moved channel.
        if (connected_ && nowMs - heardMs_ > intervalS_ * 2000u + 30000u) lose(nowMs);
        if (!connected_) {
            search(nowMs);
            return;
        }
        if (!pending_ || (int32_t)(nowMs - nextSendMs_) < 0) return;
        if (tries_ >= kMaxTries) {
            lose(nowMs);
            return;
        }
        tries_++;
        send(gateway_);
        nextSendMs_ = nowMs + kRetryMs;
    }

    // Call after moving the channel: sends the search broadcast queued by poll().
    void sendSearch() {
        if (!sendPendingSearch_ || connected_) return;
        sendPendingSearch_ = false;
        send(Mac::broadcast());
    }

private:
    void lose(uint32_t nowMs) {
        connected_ = false;
        pending_ = false;
        searched_ = 0;
        nextSendMs_ = nowMs;
    }

    void search(uint32_t nowMs) {
        if ((int32_t)(nowMs - nextSendMs_) < 0) return;
        if (searched_ >= kChannels) {
            searched_ = 0;
            nextSendMs_ = nowMs + kSearchRestMs;
            return;
        }
        if (searched_ > 0 || sentOnce_) channelStep_ = true;   // the very first try uses the current channel
        seq_++;
        pending_ = true;
        tries_ = 0;
        sendPendingSearch_ = true;
        searched_++;
        sentOnce_ = true;
        nextSendMs_ = nowMs + kSearchStepMs;
    }

    void send(const Mac& to) {
        stamp(report_, Type::Report, seq_);
        radio_.send(to, reinterpret_cast<const uint8_t*>(&report_), sizeof report_);
    }

    Radio& radio_;
    Report report_ = {};
    Mac gateway_ = Mac::broadcast();
    bool connected_ = false, pending_ = false, channelStep_ = false, sendPendingSearch_ = false, sentOnce_ = false;
    uint8_t slot_ = 0, tries_ = 0, searched_ = 0;
    uint16_t seq_ = 0;
    uint32_t nextSendMs_ = 0, heardMs_ = 0, intervalS_ = 3600;
};

}  // namespace boblink
