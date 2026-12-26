#include <array>
#include <cstdint>

#include "wasm4.h"

#include "farkle.hpp"
#include "utils.hpp"

using namespace farkle;

struct State
{
    Farkle farkle;
    uint8_t gamepad1_rising;
    uint32_t num_frames;
};

const uint8_t smiley[] = {
    0b11000011, 0b10000001, 0b00100100, 0b00100100,
    0b00000000, 0b00100100, 0b10011001, 0b11000011,
};

void
draw_header()
{
    *DRAW_COLORS = 3;
    text("Farkle", 55, 5);
}

void
draw_current_player(const State& state, int32_t xpos, int32_t ypos)
{
    *DRAW_COLORS = 3U;
    char buf[8U] = {};
    text("Player", xpos, ypos);
    uint8_t player_num = state.farkle.current_player();
    num2str(buf, 2U, player_num + 1U);
    text(buf, xpos + 55, ypos);
}

void
draw_bank(State& state)
{
    *DRAW_COLORS = 3U;
    uint8_t y_pos = 90U;
    text("Bank", 5U, y_pos);
    const uint8_t num_players = state.farkle.num_players();
    char buf[16U] = {};
    Score score = 0U;
    for (uint8_t i = 0U; i < num_players; i++) {
        y_pos += 10U;
        text("Player", 5U, y_pos);
        num2str(buf, 2U, i + 1U);
        text(buf, 60U, y_pos);
        text(":", 70U, y_pos);
        state.farkle.player_score(i, score);
        const uint32_t len = num2str(buf, 15U, score);
        const int32_t right_pos = static_cast<int32_t>(70U + (len * 10U));
        text(buf, right_pos, y_pos);
    }
}

void
update_initial(State& state)
{
    *DRAW_COLORS = 3;
    text("Start Game", 5, 20);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.seed_rng(state.num_frames);
        state.farkle.add_player();
        state.farkle.add_player();
        state.farkle.set_score_cap(3000);
        state.farkle.prepare_turn();
    }
}

void
update_turn_start(State& state)
{
    *DRAW_COLORS = 3;
    draw_current_player(state, 5, 20);
    text("'s Turn", 70, 20);
    draw_bank(state);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.take_action(Farkle::Action::Roll);
    }
}

void
update_turn_rolling(State& state)
{
    *DRAW_COLORS = 3;
    text("Rolling", 5, 20);
    draw_bank(state);
    text("Roll Score:", 5, 50);
    char buf[32] = {};
    num2str(buf, 32, state.farkle.roll_score());
    text(buf, 100, 50);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.take_action(Farkle::Action::Roll);
    }
}

void
update_turn_over(State& state)
{
    *DRAW_COLORS = 3;
    text("Turn Over", 5, 20);
    (void)state;
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.prepare_turn();
    }
}

void
update_finished(State& state)
{
    *DRAW_COLORS = 3;
    text("Game Over", 5, 20);
    (void)state;
    if (state.gamepad1_rising & BUTTON_1) {
        text("btn1", 5, 30);
    }
}

void
update()
{
    static State state{};

    state.gamepad1_rising = gamepad_rising(GAMEPAD1, true);
    state.num_frames++;

    draw_header();

    switch (state.farkle.game_state()) {
        case Farkle::GameSM::Initial: {
            update_initial(state);
            break;
        }
        case Farkle::GameSM::TurnStart: {
            update_turn_start(state);
            break;
        }
        case Farkle::GameSM::TurnRolling: {
            update_turn_rolling(state);
            break;
        }
        case Farkle::GameSM::TurnOver: {
            update_turn_over(state);
            break;
        }
        case Farkle::GameSM::Finished: {
            update_finished(state);
            break;
        }
    }
}
