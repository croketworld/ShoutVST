#include "crkwshout/RetryPlan.h"

#include <doctest/doctest.h>

#include <chrono>

using namespace crkwshout;
using namespace std::chrono_literals;

TEST_CASE("The waits grow, and the last one is repeated")
{
    RetryPlan plan(StreamerTimes{});
    plan.wasLive(1s);
    for (const auto wait : {2s, 5s, 10s, 30s, 30s}) CHECK(plan.next(StreamError::CannotConnect) == wait);
}

TEST_CASE("Only a long broadcast makes the waits short again")
{
    RetryPlan plan(StreamerTimes{});
    plan.wasLive(1s);
    CHECK(plan.next(StreamError::ConnectionLost) == 2s);
    plan.wasLive(59s);
    CHECK(plan.next(StreamError::ConnectionLost) == 5s);
    plan.wasLive(60s);
    CHECK(plan.next(StreamError::ConnectionLost) == 2s);
}

TEST_CASE("What never worked is not tried again")
{
    RetryPlan plan(StreamerTimes{});
    CHECK_FALSE(plan.next(StreamError::CannotConnect));
    CHECK_FALSE(plan.next(StreamError::LoginRejected));
}

TEST_CASE("Only what another attempt can solve is tried again")
{
    RetryPlan plan(StreamerTimes{});
    plan.wasLive(1s);
    for (const auto error : {StreamError::ConnectionLost, StreamError::NetworkTooSlow, StreamError::CannotConnect, StreamError::ConnectionTimeout}) CHECK(plan.next(error));
    for (const auto error : {StreamError::None, StreamError::EncoderFailed, StreamError::PasswordMissing}) CHECK_FALSE(plan.next(error));
}

TEST_CASE("A server that goes on refusing the data is left alone")
{
    RetryPlan plan(StreamerTimes{});
    plan.wasLive(1s);
    for (int i = 0; i < 5; ++i) CHECK(plan.next(StreamError::LoginRejected));
    CHECK_FALSE(plan.next(StreamError::LoginRejected));
    plan.wasLive(1s);
    CHECK(plan.next(StreamError::LoginRejected));
}
