#include <unity.h>

#include "../../include/game.h"

struct Sim {
  Game g;
  uint32_t t = 0;
  void run(uint32_t ms, bool a, bool b) {
    while (ms--) g.update(++t, a, b, 3000);
  }
  void startMatch() {
    run(50, false, false);
    run(50, true, true);
    run(50, false, false);
  }
  void toGo() {
    startMatch();
    run(3000, false, false);
  }
};

#define STATE(s, x) TEST_ASSERT_EQUAL(int(State::x), int((s).g.state()))
#define WINNER(s, x) TEST_ASSERT_EQUAL(int(Winner::x), int((s).g.winner()))

void setUp() {}
void tearDown() {}

void single_key_does_not_start() {
  Sim s;
  s.run(50, false, false);
  s.run(500, true, false);
  STATE(s, Idle);
}
void both_keys_start_then_go_after_delay() {
  Sim s;
  s.startMatch();
  STATE(s, Waiting);
  s.run(2900, false, false);
  STATE(s, Waiting);
  s.run(100, false, false);
  STATE(s, Go);
}
void delay_does_not_begin_until_released() {
  Sim s;
  s.run(50, false, false);
  s.run(10000, true, true);
  STATE(s, Waiting);
}
void first_key_wins() {
  Sim a, b;
  a.toGo();
  a.run(1, true, false);
  a.run(50, true, true);
  STATE(a, Result);
  WINNER(a, Key1);
  b.toGo();
  b.run(1, false, true);
  b.run(50, true, true);
  WINNER(b, Key2);
}
void same_sample_is_draw() {
  Sim s;
  s.toGo();
  s.run(1, true, true);
  WINNER(s, Draw);
}
void early_press_loses() {
  Sim a, b;
  a.startMatch();
  a.run(1, true, false);
  STATE(a, Result);
  WINNER(a, Key2);
  TEST_ASSERT_TRUE(a.g.foul());
  a.run(5000, false, true);  // 後から相手が押しても結果は変わらない
  STATE(a, Result);
  WINNER(a, Key2);
  b.startMatch();
  b.run(1, false, true);
  WINNER(b, Key1);
}
void simultaneous_early_press_is_draw() {
  Sim s;
  s.startMatch();
  s.run(1, true, true);
  WINNER(s, Draw);
  TEST_ASSERT_TRUE(s.g.foul());
}
void start_press_and_release_bounce_is_not_foul() {
  Sim s;
  s.run(50, false, false);
  s.run(50, true, true);
  s.run(200, true, false);  // 片方だけ先に離す
  s.run(5, false, false);
  s.run(2, true, false);  // 離したときのチャタリング
  s.run(50, false, false);
  STATE(s, Waiting);
}
void foul_is_cleared_in_next_match() {
  Sim s;
  s.startMatch();
  s.run(1, true, false);
  s.run(1100, false, false);
  s.toGo();
  STATE(s, Go);
  TEST_ASSERT_FALSE(s.g.foul());
  s.run(1, true, false);
  WINNER(s, Key1);
  TEST_ASSERT_FALSE(s.g.foul());
}
void result_needs_release_before_next_match() {
  Sim s;
  s.toGo();
  s.run(1, true, false);
  s.run(3000, true, true);
  STATE(s, Result);
  s.run(50, false, false);
  s.run(50, true, true);
  STATE(s, Waiting);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(single_key_does_not_start);
  RUN_TEST(both_keys_start_then_go_after_delay);
  RUN_TEST(delay_does_not_begin_until_released);
  RUN_TEST(first_key_wins);
  RUN_TEST(same_sample_is_draw);
  RUN_TEST(early_press_loses);
  RUN_TEST(simultaneous_early_press_is_draw);
  RUN_TEST(start_press_and_release_bounce_is_not_foul);
  RUN_TEST(foul_is_cleared_in_next_match);
  RUN_TEST(result_needs_release_before_next_match);
  return UNITY_END();
}
