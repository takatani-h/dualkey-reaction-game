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
void held_key_does_not_win() {
  Sim s;
  s.startMatch();
  s.run(3100, true, false);
  STATE(s, Go);
  s.run(1, true, true);
  WINNER(s, Key2);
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
  RUN_TEST(held_key_does_not_win);
  RUN_TEST(result_needs_release_before_next_match);
  return UNITY_END();
}
