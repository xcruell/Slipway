#include <CppUnitTest.h>

#include <algorithm>
#include <numbers>
#include <random>
#include <thread>
#include <vector>

#include "Slipway.Core/Audio/Limiter.h"
#include "Slipway.Core/Domain/MultiplyDivide.h"
#include "Slipway.Core/Threads/CommandQueue.h"
#include "Slipway.Core/Threads/HandedOver.h"
#include "Slipway.Core/Threads/LatestValue.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

namespace
{

constexpr int FrameRate = 48000;

} // namespace

TEST_CLASS(AudioTests)
{
public:
    TEST_METHOD(LimitsLoudChordsWithoutJumps)
    {
        Limiter limiter;
        std::vector<float> samples(size_t{FrameRate} * 2);
        // Quiet, then suddenly four times too loud, then quiet again.
        for (size_t frame = 0; frame < samples.size() / 2; ++frame)
        {
            const float volume = frame > 10000 && frame < 20000 ? 4.0f : 0.25f;
            const auto angle = static_cast<float>(frame) * 2 * std::numbers::pi_v<float> * 220 / FrameRate;
            samples[frame * 2] = volume * std::sin(angle);
            samples[frame * 2 + 1] = -samples[frame * 2];
        }
        const std::vector<float> before = samples;
        // In blocks as the device asks for them.
        for (size_t start = 0; start < samples.size(); start += 882)
        {
            limiter.Process(std::span{samples}.subspan(start, std::min<size_t>(882, samples.size() - start)));
        }
        Assert::IsTrue(
            std::ranges::all_of(samples, [](float sample) { return std::abs(sample) <= 0.9801f; }));
        // What is not too loud only comes later.
        for (size_t index = 0; index < 10000; ++index)
        {
            Assert::AreEqual(before[index], samples[index + Limiter::Delay * 2], 1e-6f);
        }
        // Within the second, the full volume is back.
        Assert::AreEqual(before[90000], samples[90000 + Limiter::Delay * 2], 0.01f);
    }

    TEST_METHOD(NeverExceedsCeiling)
    {
        Limiter limiter;
        std::mt19937 random{7};
        std::uniform_real_distribution<float> loud{-9, 9};
        std::vector<float> samples(200'000);
        for (float& sample : samples)
        {
            sample = random() % 50 == 0 ? loud(random) : 0.1f;
        }
        limiter.Process(samples);
        Assert::IsTrue(
            std::ranges::all_of(samples, [](float sample) { return std::abs(sample) <= 0.9801f; }));
    }

    TEST_METHOD(HandsOverCommandsInOrder)
    {
        CommandQueue<int, 8> queue;
        std::jthread sender{[&queue] {
            for (int value = 0; value < 30'000;)
            {
                value += queue.Push(value) ? 1 : 0;
            }
        }};
        for (int expected = 0; expected < 30'000;)
        {
            if (const std::optional<int> value = queue.Pop())
            {
                Assert::AreEqual(expected, *value);
                ++expected;
            }
        }
        Assert::IsFalse(queue.Pop().has_value());
        for (int value = 0; value < 8; ++value)
        {
            Assert::IsTrue(queue.Push(value));
        }
        Assert::IsFalse(queue.Push(8));
    }

    TEST_METHOD(DividesWithoutLosingAnything)
    {
        Assert::AreEqual<int64_t>(3'000'000'000'000'000'000,
                                  MultiplyDivide(3'000'000'000'000'000'000, 1000, 1000));
        Assert::AreEqual<int64_t>(3, MultiplyDivide(10, 1, 3));
        Assert::AreEqual<int64_t>(4, MultiplyDivide(10, 1, 3, 2));
        // The sum needs more than 64 bits as well.
        Assert::AreEqual<int64_t>(1ll << 62, MultiplyDivide(INT64_MAX, 4, 8, 4));
    }

    TEST_METHOD(ShowsValuesOnlyAsAWhole)
    {
        struct Pair
        {
            int64_t first;
            int64_t second;
        };
        LatestValue<Pair> latest;
        std::atomic<bool> isDone{};
        std::jthread writer{[&] {
            for (int64_t number = 1; number <= 200'000; ++number)
            {
                latest.Store({number, -number});
            }
            isDone = true;
        }};
        while (!isDone)
        {
            const Pair pair = latest.Load();
            Assert::AreEqual<int64_t>(0, pair.first + pair.second);
        }
        Assert::AreEqual<int64_t>(200'000, latest.Load().first);
    }

    TEST_METHOD(KeepsObjectsUntilTheNextOneIsUsed)
    {
        HandedOver<int> objects;
        auto first = std::make_shared<int>(1);
        const std::weak_ptr<int> watched = first;
        Assert::AreEqual(1, *objects.Give(std::move(first)));
        objects.Taken();
        (void)objects.Give(std::make_shared<int>(2));
        Assert::IsFalse(watched.expired(), L"The audio thread may still use it");
        objects.Taken();
        (void)objects.Give(std::make_shared<int>(3));
        Assert::IsTrue(watched.expired());
    }
};

} // namespace slipway::tests
