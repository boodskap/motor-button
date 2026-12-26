// What the motor button decides, without any Arduino code, so that it is tested on a computer:
// tests/run.sh
//
// It never shows what was ordered as if it had happened. A light burns steadily only when the
// receiver has proof from the motor unit, no older than 3 seconds and from after the order.
#pragma once
#include "order_link.h"

// Makes presses out of what a pin says.
class Key {
 public:
  explicit Key(bool downBefore) : down_(downBefore) {}
  // latched: the pin was low at some time since the last look. low: it is low now.
  void look(bool latched, bool low, uint32_t now) {
    pressed = !down_ && (latched || low);
    if (low && !down_) since_ = now;
    down_ = low;
    if (!low) stuck = false;
    else if (now - since_ > STUCK_MS) stuck = true;
  }
  bool down() const { return down_; }

  bool pressed = false;  // since the look before
  bool stuck = false;
  static constexpr uint32_t STUCK_MS = 30000;

 private:
  bool down_;
  uint32_t since_ = 0;
};

enum Light : uint8_t { kRuns = 1, kOff = 2, kCheck = 4, kSound = 8 };

class Remote {
 public:
  static constexpr uint32_t HOLD_MS = 2000;         // START has to be held for so long, and then let go
  static constexpr uint32_t HOLD_MOST_MS = 5000;    // held longer, it is no start: a jammed cap or a pinched wire
  static constexpr uint32_t STALE_MS = 3000;        // what was heard longer ago is no proof at the end
  static constexpr uint32_t START_SEND_MS = 5000;   // a start that the receiver has not taken by then is dropped
  static constexpr uint32_t LOOK_LIMIT_MS = 10000;  // then nobody knows how the motor is
  static constexpr uint32_t START_LIMIT_MS = 45000;
  static constexpr uint32_t STOP_LIMIT_MS = 75000;  // the receiver itself tries for 60 s
  static constexpr uint32_t STOP_WARN_MS = 5000;    // by then somebody should walk to the motor
  static constexpr uint32_t SHOW_MS = 5000, SHOW_FAILED_MS = 8000;

  enum Wish : uint8_t { kLook, kStart, kStop };
  enum End : uint8_t { kTrying, kProved, kFailed };

  // ---------- The two buttons ----------

  void keys(const Key& stop, const Key& start, uint32_t now) {
    // STOP goes before everything else, and nothing takes it back
    if (stop.pressed) {
      if (!busy() || wish_ != kStop) return want(kStop, now);
      // Pressed again while it tries: at once once more. The warning does not wait longer for that.
      if (!asking_) {
        asking_ = true;
        nonce_ = 0;
        wishNumber_++;
      }
      nextAt_ = now;
      return;
    }
    if (stop.down()) {
      holding_ = false;
      return;
    }
    if (start.pressed && !busy()) {
      want(kLook, now);
      holding_ = start.down();
      holdSince_ = now;
    }
    if (!holding_) return;
    const uint32_t held = now - holdSince_;
    if (held > HOLD_MOST_MS) holding_ = false;
    else if (!start.down()) {
      holding_ = false;
      if (held >= HOLD_MS) want(kStart, now);
    }
  }

  // The radio can't be used, or orders don't go this way
  void cannotSend(uint32_t now) {
    if (end_ == kTrying && !idle_) finish(kFailed, now);
  }

  // ---------- Messages to the receiver ----------

  // True: send this now, then call heard() or missed() with the same message.
  bool due(uint32_t now, uint32_t random, sensorlink::UnitOrder& out) {
    if (idle_ || end_ != kTrying || static_cast<int32_t>(now - nextAt_) < 0) return false;
    // It was not taken in time. A reply may have got lost, so look what became of it
    if (asking_ && wish_ == kStart && now - wishAt_ >= START_SEND_MS) {
      asking_ = false;
      nonce_ = 0;
    }
    if (!asking_ || nonce_ == 0) nonce_ = random ? random : 1;  // a repeat of an order keeps its number
    out.ticket = ticket_;
    out.nonce = nonce_;
    out.asker = sensorlink::kByButton;
    out.action = !asking_ ? sensorlink::kTell : wish_ == kStart ? sensorlink::kStart : sensorlink::kStop;
    wishSent_ = wishNumber_;
    return true;
  }

  void missed(uint32_t now, uint32_t random) {
    if (wishSent_ != wishNumber_) return;
    if (tries_ < 255) tries_++;
    if (asking_) taken_ = true;  // perhaps it was: only the reply may have got lost
    nextAt_ = now + (tries_ < 8 ? 150 : 700) + random % 300;
  }

  void heard(const sensorlink::UnitReply& r, uint32_t now) {
    ticket_ = r.ticket;
    if (wishSent_ != wishNumber_ || end_ != kTrying) return;  // it answers an earlier wish
    tries_ = 0;
    why = r.why;
    waitS = r.waitS;
    if (asking_) {
      if (r.result == sensorlink::kUseNewTicket) {
        nonce_ = 0;
        nextAt_ = now;
      } else if (r.result == sensorlink::kOrderTaken) {
        asking_ = false;
        taken_ = true;
        nextAt_ = now + 1200;  // the receiver now talks with the motor unit
      } else {
        learn(r.state, now);
        finish(kFailed, now);
      }
      return;
    }
    learn(r.state, now);
    nextAt_ = now + (wish_ == kLook ? 1200 : 1800);
    if (state_ & sensorlink::kStateOnItsWay) return;
    const bool notObeyed = state_ & sensorlink::kStateNotObeyed;
    switch (wish_) {
      case kLook:
        if (r.why == sensorlink::kNoMotorChosen) finish(kFailed, now);
        else if (proved()) finish(kProved, now);
        break;
      case kStart:
        // Somebody else stopped it. It may still turn for a moment, and that is no success
        if (r.why == sensorlink::kStillStopping) finish(kFailed, now);
        else if (proved() && running()) finish(kProved, now);
        else if (r.why || notObeyed || (proved() && !taken_)) finish(kFailed, now);
        break;
      case kStop:
        if (proved() && !running()) finish(kProved, now);
        else if (r.why || notObeyed) finish(kFailed, now);
        break;
    }
  }

  // ---------- Time, lights and sound ----------

  void tick(uint32_t now) {
    if (idle_) return;
    if (end_ == kTrying) {
      const uint32_t most = wish_ == kLook ? LOOK_LIMIT_MS : wish_ == kStart ? START_LIMIT_MS : STOP_LIMIT_MS;
      if (now - wishAt_ >= most) finish(kFailed, now);
    } else if (now - endAt_ >= (end_ == kProved ? SHOW_MS : SHOW_FAILED_MS) && !holding_) {
      idle_ = true;
    }
  }

  // The lights and the sound of this moment. quiet: only a stop that fails may beep.
  uint8_t show(uint32_t now, bool batteryLow, bool quiet) const {
    if (idle_) return 0;
    // Held long enough: let go now, and it starts
    if (holding_ && now - holdSince_ >= HOLD_MS) {
      const uint32_t ready = now - holdSince_ - HOLD_MS;
      return (ready % 160 < 80 ? kRuns : 0) | (ready < 80 && !quiet ? kSound : 0);
    }
    const uint32_t since = now - (end_ == kTrying ? wishAt_ : endAt_);
    const bool blink = since % 500 < 250;
    uint8_t out = 0;
    bool sound = false;
    if (end_ == kTrying) {
      if (wish_ == kLook) out = blink ? kRuns : kOff;
      else if (blink) out = wish_ == kStart ? kRuns : kOff;
      sound = wish_ == kStop && since < 80;
      if (wish_ == kStop && since >= STOP_WARN_MS) {
        out |= kCheck;
        sound = since % 2000 < 400;
      }
    } else {
      if (proved()) out = running() ? kRuns : kOff;
      if (end_ == kFailed) {
        out |= kCheck;
        sound = since < (wish_ == kLook ? 400 : wish_ == kStart ? 1600 : 6000) && since % 600 < 400;
      } else {
        sound = wish_ != kLook && since < 300 && since % 200 < 100;
        if (batteryLow && since % 1000 >= 900) out |= kCheck;
      }
    }
    const bool stopFails = wish_ == kStop && (end_ == kFailed || (end_ == kTrying && since >= STOP_WARN_MS));
    if (sound && (!quiet || stopFails)) out |= kSound;
    return out;
  }

  bool idle() const { return idle_; }
  Wish wish() const { return wish_; }
  End end() const { return end_; }
  uint32_t asked() const { return asked_; }  // starts and stops since power-up
  uint8_t why = 0;       // of the last reply, see whyText()
  uint16_t waitS = 0;

 private:
  void want(Wish wish, uint32_t now) {
    wish_ = wish;
    wishAt_ = nextAt_ = now;
    wishNumber_++;
    end_ = kTrying;
    idle_ = holding_ = taken_ = false;
    asking_ = wish != kLook;
    asked_ += asking_;
    nonce_ = 0;
    tries_ = state_ = why = 0;
    waitS = 0;
  }
  void learn(uint8_t state, uint32_t now) {
    state_ = state;
    stateAt_ = now;
  }
  void finish(End end, uint32_t now) {
    if (now - stateAt_ > STALE_MS) state_ = 0;
    // A start that failed without a refusal may still come true, so don't call the motor off then
    const bool refused = why != sensorlink::kNoReason && why != sensorlink::kMotorNoAnswer && why != sensorlink::kStillStopping;
    if (wish_ == kStart && end == kFailed && !refused) state_ = 0;
    end_ = end;
    endAt_ = now;
  }
  // A start or a stop is under way
  bool busy() const { return !idle_ && end_ == kTrying && wish_ != kLook; }
  // The motor unit itself has spoken, not long ago and after the last order
  bool proved() const {
    constexpr uint8_t both = sensorlink::kStateKnown | sensorlink::kStateHeard;
    return (state_ & both) == both && !(state_ & sensorlink::kStateOnItsWay);
  }
  bool running() const { return state_ & sensorlink::kStateRunning; }

  Wish wish_ = kLook;
  End end_ = kProved;
  bool idle_ = true;     // nothing to do or to show
  bool holding_ = false; // START is held, and may still become a start
  bool asking_ = false;  // the receiver has not taken the order yet
  bool taken_ = false;   // the receiver has it, or may have it
  uint8_t state_ = 0, tries_ = 0;
  uint32_t holdSince_ = 0, wishAt_ = 0, endAt_ = 0, nextAt_ = 0, stateAt_ = 0;
  uint32_t wishNumber_ = 0, wishSent_ = 0, asked_ = 0;
  uint32_t ticket_ = 0, nonce_ = 0;
};
