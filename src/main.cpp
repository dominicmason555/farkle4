#include <array>
#include <cstdint>

#include "wasm4.h"

#include "farkle.hpp"
#include "utils.hpp"

using namespace farkle;

struct State
{
    Farkle farkle;
    uint32_t num_frames;
    Score score_cap;
    uint8_t gamepad1_rising;
};

const uint8_t smiley[] = {
    0b11000011, 0b10000001, 0b00100100, 0b00100100,
    0b00000000, 0b00100100, 0b10011001, 0b11000011,
};

constexpr Score SCORE_CAP_MAX = 50000;
constexpr Score SCORE_CAP_MIN = 1000;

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
draw_dice(const State& state)
{
    *DRAW_COLORS = 3U;
    char buf[8U] = {};
    const auto dice = state.farkle.dice();
    const auto scoring = state.farkle.score_kinds();
    const auto num_dice = state.farkle.last_num_dice();
    int32_t xpos = 30;
    for (uint8_t die = 0; die < num_dice; die++) {
        buf[0] = '0' + dice[die];
        text(buf, xpos, 40);
        if (scoring[die] != Farkle::ScoreKind::Nothing) {
            text("^", xpos, 50);
        }
        xpos += 20;
    }
}

void
draw_bank(State& state)
{
    *DRAW_COLORS = 3U;
    uint8_t y_pos = 90U;
    // text("Bank", 5U, y_pos);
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
        const int32_t right_pos =
          static_cast<int32_t>(70U + ((10U - len) * 8U));
        text(buf, right_pos, y_pos);
    }
}

void
update_initial(State& state)
{
    *DRAW_COLORS = 3;
    draw_header();
    text("First to ", 5, 70);
    char buf[32] = {};
    num2str(buf, 32, state.score_cap);
    text(buf, 75, 70);
    text("Wins", 120, 70);
    text("\x84\x85", 83, 80);
    uint8_t players = state.farkle.num_players();
    if (players == 0U) {
        state.farkle.add_player();
        state.score_cap = 5000;
    }
    num2str(buf, 32, players);
    text(buf, 25, 40);
    text("Player Game", 43, 40);
    text("\x80 to Add Player", 20, 100);
    text("Press \x81 to Start", 16, 130);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.add_player();
    } else if (state.gamepad1_rising & BUTTON_2) {
        state.farkle.seed_rng(state.num_frames);
        state.farkle.set_score_cap(state.score_cap);
        state.farkle.prepare_turn();
    } else if ((state.gamepad1_rising & BUTTON_RIGHT) &&
               state.score_cap < SCORE_CAP_MAX) {
        state.score_cap += 500;
    } else if ((state.gamepad1_rising & BUTTON_LEFT) &&
               state.score_cap > SCORE_CAP_MIN) {
        state.score_cap -= 500;
    }
}

void
update_turn_start(State& state)
{
    *DRAW_COLORS = 3;
    draw_current_player(state, 5, 20);
    text("'s Turn", 70, 20);
    text("\x80 to Roll", 40, 50);
    draw_bank(state);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.take_action(Farkle::Action::Roll);
    }
}

void
update_turn_rolling(State& state)
{
    *DRAW_COLORS = 3;
    draw_current_player(state, 5, 20);
    text(" Rolling", 70, 20);
    draw_bank(state);
    text("Roll Score:", 5, 70);
    char buf[32] = {};
    num2str(buf, 32, state.farkle.roll_score());
    text(buf, 100, 70);
    text("Turn Score:", 5, 80);
    num2str(buf, 32, state.farkle.turn_score());
    text(buf, 100, 80);
    draw_dice(state);
    if (state.farkle.result() == Farkle::ActionResult::HotDice) {
        text("Hot Dice! Roll again", 0, 60);
    }
    text("\x80 Roll   \x81 Bank", 20, 0);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.take_action(Farkle::Action::Roll);
    } else if (state.gamepad1_rising & BUTTON_2) {
        state.farkle.take_action(Farkle::Action::Bank);
    }
}

void
update_turn_over(State& state)
{
    *DRAW_COLORS = 3;
    draw_current_player(state, 0, 20);
    text("'s Turn Over", 65, 20);
    Score score = 0;
    state.farkle.player_score(state.farkle.current_player(), score);
    Score turn_score = state.farkle.turn_score();
    if (state.farkle.result() == Farkle::ActionResult::Banked) {
        char buf[32];
        num2str(buf, 32, turn_score);
        text("Banked: ", 20, 40);
        text(buf, 84, 40);
        num2str(buf, 32, score);
        text("Total score: ", 10, 60);
        text(buf, 114, 60);
    } else {
        text("Farkled!", 40, 40);
        text("No dice scored", 20, 60);
    }
    text("\x80 Next Turn", 35, 90);
    if (state.gamepad1_rising & BUTTON_1) {
        state.farkle.prepare_turn();
    }
}

void
update_finished(State& state)
{
    *DRAW_COLORS = 3;
    draw_header();
    text("Game Over!", 40, 20);
    const Player winner = state.farkle.winning_player();
    char buf[8U] = {};
    text("Player", 20, 50);
    num2str(buf, 2U, winner + 1U);
    text(buf, 75, 50);
    text("Wins!", 93, 50);
    text("Press \x81 to", 35, 80);
    text("start again", 35, 90);
    if (state.gamepad1_rising & BUTTON_2) {
        state = State{};
    }
}

void
update()
{
    static State state{};

    state.gamepad1_rising = gamepad_rising(GAMEPAD1, true);
    state.num_frames++;

    PALETTE[0] = 0x6E4969;
    PALETTE[2] = 0xD7D9D7;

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
