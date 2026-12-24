// Native unit tests for the recoverer's pure stall-escalation decision.
//
// Build and run on host x86 without CMake:
//   g++ -std=c++17 -Wall -Wextra -I Include -I ThirdParty
//       Tests/test_recoverer.cpp Tests/catch_main.cpp
//       Source/LontiumRecoverer.cpp Source/LontiumDevice.cpp
//       Source/LontiumHealth.cpp Source/I2cDevice.cpp Source/GpioDevice.cpp
//       Source/Log.cpp -o /tmp/opencode/recoverer_tests
//   /tmp/opencode/recoverer_tests

#include <catch.hpp>

#include "LontiumRecoverer.h"

using StallAction      = LontiumRecoverer::StallAction;
using StallCountUpdate = LontiumRecoverer::StallCountUpdate;
using LossEdgeAction   = LontiumRecoverer::LossEdgeAction;
using DegradedAction   = LontiumRecoverer::DegradedAction;

TEST_CASE("DecideDegradedAction: soft re-lock only for an in-place lock loss within its budget")
{
    LontiumRecoverer::DegradedDecisionInput in;
    in.lockLossFinding = true;
    in.tmdsPresent     = true;
    in.softRelockFails = 0;
    in.maxSoftRelocks  = 2;
    REQUIRE(LontiumRecoverer::DecideDegradedAction(in) == DegradedAction::SoftRelock);

    in.softRelockFails = 2; // budget spent -> full chip-side re-init
    REQUIRE(LontiumRecoverer::DecideDegradedAction(in) == DegradedAction::Recover);

    in.softRelockFails = 0;
    in.tmdsPresent     = false; // no input clock -> do not RX-reset blindly
    REQUIRE(LontiumRecoverer::DecideDegradedAction(in) == DegradedAction::Recover);

    in.tmdsPresent     = true;
    in.lockLossFinding = false; // other degradation -> normal recovery ladder
    REQUIRE(LontiumRecoverer::DecideDegradedAction(in) == DegradedAction::Recover);

    in.reNegotiating = true;
    REQUIRE(LontiumRecoverer::DecideDegradedAction(in) == DegradedAction::RecoverLink);

    in.lockLossFinding = true;
    in.reNegotiating   = false;
    in.softRelockFails = 2;
    in.reNegotiating   = true;
    REQUIRE(LontiumRecoverer::DecideDegradedAction(in) == DegradedAction::RecoverLink);
}

TEST_CASE("DecideStallCountUpdate: the stall state is frozen, not wiped, while our own recovery is in flight")
{
    // A chip that is still stalled while we await the heal verdict of our
    // own action must keep its escalation level; wiping it here would reset
    // the ladder after every failed recovery (Recover -> heal check ->
    // Recover -> ... forever, never reaching RecoverLink / hard reset).
    REQUIRE(LontiumRecoverer::DecideStallCountUpdate(true, false) == StallCountUpdate::Increment);
    REQUIRE(LontiumRecoverer::DecideStallCountUpdate(true, true) == StallCountUpdate::Freeze);
    REQUIRE(LontiumRecoverer::DecideStallCountUpdate(false, false) == StallCountUpdate::Reset);
    REQUIRE(LontiumRecoverer::DecideStallCountUpdate(false, true) == StallCountUpdate::Reset);
}

TEST_CASE("DecideLossEdgeAction: clean source re-lock per fresh loss-latch edge while the link is locked")
{
    // A fresh 0->1 edge of the sticky loss latches while the link reads
    // locked means the chip went through a loss/re-lock cycle since the last
    // re-init; the re-locked output can be "locked but dead" with every lock
    // bit up and CLEAN config invariants (field-verified 2026-12-22, 7th
    // power cycle: black panel, all invariants read back). The edge therefore
    // gets a clean source re-lock, not a soft re-init.
    REQUIRE(LontiumRecoverer::DecideLossEdgeAction(true, false, false, true) == LossEdgeAction::Heal);

    // No latch: nothing to heal.
    REQUIRE(LontiumRecoverer::DecideLossEdgeAction(false, false, false, true) == LossEdgeAction::None);
    REQUIRE(LontiumRecoverer::DecideLossEdgeAction(false, true, false, true) == LossEdgeAction::None);

    // Edge already consumed on the previous poll: the latch is sticky and
    // clears only on re-init, so it must not re-fire every poll.
    REQUIRE(LontiumRecoverer::DecideLossEdgeAction(true, true, false, true) == LossEdgeAction::None);

    // Rate-limited (window full, gap, or stall give-up): the edge is
    // consumed without an action; a recent recovery already re-inited.
    REQUIRE(LontiumRecoverer::DecideLossEdgeAction(true, false, true, true) == LossEdgeAction::None);

    // Link down (RX or LVDS not locked): the normal degradation path
    // recovers and its re-init clears the latches; a heavy HDMI cut is not
    // the right tool for a down link.
    REQUIRE(LontiumRecoverer::DecideLossEdgeAction(true, false, false, false) == LossEdgeAction::None);
}

TEST_CASE("DecideStallAction: no action when not stalled, under threshold, or rate-limited")
{
    REQUIRE(LontiumRecoverer::DecideStallAction(false, 30, 30, 0, false) == StallAction::None);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 29, 30, 0, false) == StallAction::None);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 0, true) == StallAction::None);
}

TEST_CASE("DecideStallAction: escalation ladder Recover x2 -> RecoverLink -> HardReset")
{
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 0, false) == StallAction::Recover);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 1, false) == StallAction::Recover);    // new: chip-side repeat
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 2, false) == StallAction::RecoverLink);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 3, false) == StallAction::HardReset);
    REQUIRE(LontiumRecoverer::DecideStallAction(true, 30, 30, 7, false) == StallAction::HardReset);
}

TEST_CASE("RecoverFailsAfterReinit: a no-lock re-init is a failed attempt")
{
    // Locked: the re-init worked, the escalation ladder resets.
    REQUIRE(LontiumRecoverer::RecoverFailsAfterReinit(true, 3) == 0);
    // No lock (the bounded LVDS-lock wait timed out): a failed attempt that
    // must NOT reset the ladder — it advances instead.
    REQUIRE(LontiumRecoverer::RecoverFailsAfterReinit(false, 0) == 1);
    REQUIRE(LontiumRecoverer::RecoverFailsAfterReinit(false, 2) == 3);
}
