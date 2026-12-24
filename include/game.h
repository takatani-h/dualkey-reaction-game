#pragma once
#include <stdint.h>

// 早押しゲームの判定。ハードウェアに依存しないので PC 上でもテストできる。
enum class State : uint8_t { Idle, Waiting, Go, Result };
enum class Winner : uint8_t { None, Key1, Key2, Draw };

class Game {
 public:
  static constexpr uint32_t kDebounceMs = 20;
  static constexpr uint32_t kResultHoldMs = 1000;  // 結果を最低限表示する時間

  // delayMs: 試合を開始する場合に使う、点灯までの待ち時間。
  // 状態が変わったら true を返す。
  bool update(uint32_t now, bool down1, bool down2, uint32_t delayMs) {
    const bool hit1 = key1_.update(now, down1);
    const bool hit2 = key2_.update(now, down2);
    if (!key1_.stableDown && !key2_.stableDown) released_ = true;

    switch (state_) {
      case State::Idle:
      case State::Result:
        // 早押しで押したキーがそのまま次の試合を始めないよう、
        // 両方をいったん離してからの同時押しだけを受け付ける。
        if (state_ == State::Result && now - since_ < kResultHoldMs) {
          released_ = false;
          return false;
        }
        if (released_ && key1_.stableDown && key2_.stableDown) {
          delay_ = delayMs;
          enter(State::Waiting, now);
          return true;
        }
        return false;

      case State::Waiting:
        // 両方のキーを離すまでは、待ち時間を数え始めない。
        if (!released_) {
          since_ = now;
          return false;
        }
        // 点灯前に押したらお手つき。相手の勝ちにする。
        if (hit1 || hit2) {
          foul_ = true;
          winner_ = hit1 && hit2 ? Winner::Draw : hit1 ? Winner::Key2 : Winner::Key1;
          reaction_ = 0;
          enter(State::Result, now);
          return true;
        }
        if (now - since_ >= delay_) {
          enter(State::Go, now);
          return true;
        }
        return false;

      case State::Go:
        if (!hit1 && !hit2) return false;
        winner_ = hit1 && hit2 ? Winner::Draw : hit1 ? Winner::Key1 : Winner::Key2;
        reaction_ = now - since_;
        enter(State::Result, now);
        return true;
    }
    return false;
  }

  State state() const { return state_; }
  Winner winner() const { return winner_; }
  bool foul() const { return foul_; }
  uint32_t reactionMs() const { return reaction_; }

 private:
  struct Key {
    bool raw = false;
    bool stableDown = false;
    uint32_t changed = 0;

    // 離した状態が安定していたキーが押された瞬間だけ true（遅延なし）。
    bool update(uint32_t now, bool down) {
      bool hit = false;
      if (down != raw) {
        hit = down && !stableDown && now - changed >= kDebounceMs;
        raw = down;
        changed = now;
      }
      if (now - changed >= kDebounceMs) stableDown = raw;
      return hit;
    }
  };

  void enter(State s, uint32_t now) {
    state_ = s;
    since_ = now;
    released_ = false;
    if (s == State::Waiting) {
      winner_ = Winner::None;
      foul_ = false;
    }
  }

  Key key1_, key2_;
  State state_ = State::Idle;
  Winner winner_ = Winner::None;
  bool released_ = false;
  bool foul_ = false;
  uint32_t since_ = 0, delay_ = 0, reaction_ = 0;
};
