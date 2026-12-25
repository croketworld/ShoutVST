#include "crkwshout/AudioRing.h"

#include <doctest/doctest.h>

#include <thread>
#include <vector>

using crkwshout::AudioRing;

TEST_CASE("The queue gives back the audio in order, also when it goes round")
{
    AudioRing ring(4);
    std::vector<float> out(6);
    float next = 0;
    float expected = 0;
    for (int turn = 0; turn < 10; ++turn) {
        const float left[] = {next, next + 1, next + 2};
        const float right[] = {-next, -(next + 1), -(next + 2)};
        next += 3;
        REQUIRE(ring.write(left, right, 3));
        REQUIRE(ring.read(out) == 3);
        for (std::size_t i = 0; i < 3; ++i, ++expected) {
            CHECK(out[i * 2] == expected);
            CHECK(out[i * 2 + 1] == -expected);
        }
    }
}

TEST_CASE("A block that does not fit is not added in part")
{
    AudioRing ring(4);
    const std::vector<float> block(5, 1.0F);
    std::vector<float> out(20);
    CHECK(ring.capacity() == 4);
    CHECK_FALSE(ring.write(block.data(), block.data(), 5));
    CHECK(ring.read(out) == 0);
    CHECK(ring.write(block.data(), block.data(), 4));
    CHECK_FALSE(ring.write(block.data(), block.data(), 1));
    CHECK(ring.read(out) == 4);
}

TEST_CASE("Clearing the queue leaves it empty and usable")
{
    AudioRing ring(8);
    const std::vector<float> block(8, 1.0F);
    std::vector<float> out(16);
    REQUIRE(ring.write(block.data(), block.data(), 8));
    ring.clear();
    CHECK(ring.read(out) == 0);
    CHECK(ring.write(block.data(), block.data(), 8));
}

TEST_CASE("One thread writes while another reads without losing or mixing anything")
{
    constexpr int total = 200000;
    AudioRing ring(256);
    std::thread writer([&ring] {
        for (int i = 0; i < total;) {
            const auto value = static_cast<float>(i);
            if (ring.write(&value, &value, 1)) ++i;
            else std::this_thread::yield();
        }
    });
    std::vector<float> out(128);
    int received = 0;
    bool inOrder = true;
    while (received < total) {
        const auto frames = ring.read(out);
        for (std::size_t i = 0; i < frames; ++i, ++received) {
            const auto value = static_cast<float>(received);
            inOrder = inOrder && out[i * 2] == value && out[i * 2 + 1] == value;
        }
    }
    writer.join();
    CHECK(inOrder);
}
