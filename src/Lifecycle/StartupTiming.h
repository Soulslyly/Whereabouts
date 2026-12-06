#pragma once

#include <chrono>
#include <cstdint>
#include <optional>

namespace whereabouts
{
    enum class StartupTimingEvent
    {
        PluginLoaded,
        DataLoaded,
        MainMenuOpened,
        LoadingMenuOpened,
        LoadingMenuClosed,
        LoadStarted,
        LoadSucceeded,
        LoadFailed,
        SearchReady,
        SearchNotReady
    };

    struct StartupTimingSample
    {
        std::int64_t processMs{-1};
        std::uint64_t loadNumber{0};
        std::int64_t loadMs{-1};
        std::int64_t mainMenuToFirstLoadMs{-1};
    };

    class StartupTiming
    {
    public:
        using Clock = std::chrono::steady_clock;

        void SetProcessStart(Clock::time_point started) noexcept { processStarted_ = started; }

        [[nodiscard]] std::optional<StartupTimingSample> Observe(
            StartupTimingEvent event, Clock::time_point now) noexcept
        {
            switch (event) {
            case StartupTimingEvent::PluginLoaded:
            case StartupTimingEvent::DataLoaded:
                return MakeSample(now, false);
            case StartupTimingEvent::MainMenuOpened:
                if (mainMenuOpened_) return std::nullopt;
                mainMenuOpened_ = now;
                return MakeSample(now, false);
            case StartupTimingEvent::LoadingMenuOpened:
                loadingMenuOpen_ = true;
                if (load_ && !load_->postLoadSeen) load_->screenPending = true;
                return std::nullopt;
            case StartupTimingEvent::LoadingMenuClosed:
                loadingMenuOpen_ = false;
                if (!load_ || !load_->screenPending) return std::nullopt;
                load_->screenPending = false;
                return MakeSample(now, true);
            case StartupTimingEvent::LoadStarted:
                ++loadNumber_;
                load_ = LoadAttempt{.started = now, .screenPending = loadingMenuOpen_};
                return MakeSample(now, true);
            case StartupTimingEvent::LoadSucceeded:
                if (!load_ || load_->postLoadSeen) return std::nullopt;
                load_->postLoadSeen = true;
                return MakeSample(now, true);
            case StartupTimingEvent::LoadFailed: {
                if (!load_ || load_->postLoadSeen) return std::nullopt;
                const auto sample = MakeSample(now, true);
                load_.reset();
                return sample;
            }
            case StartupTimingEvent::SearchReady:
            case StartupTimingEvent::SearchNotReady:
                if (!load_ || !load_->postLoadSeen || load_->indexRecorded) return std::nullopt;
                load_->indexRecorded = true;
                return MakeSample(now, true);
            }
            return std::nullopt;
        }

    private:
        struct LoadAttempt
        {
            Clock::time_point started;
            bool screenPending{false};
            bool postLoadSeen{false};
            bool indexRecorded{false};
        };

        static std::int64_t Milliseconds(Clock::time_point began, Clock::time_point ended) noexcept
        {
            return ended >= began ?
                std::chrono::duration_cast<std::chrono::milliseconds>(ended - began).count() : -1;
        }

        [[nodiscard]] StartupTimingSample MakeSample(Clock::time_point now, bool includeLoad) const noexcept
        {
            StartupTimingSample sample;
            if (processStarted_) sample.processMs = Milliseconds(*processStarted_, now);
            if (includeLoad && load_) {
                sample.loadNumber = loadNumber_;
                sample.loadMs = Milliseconds(load_->started, now);
                if (loadNumber_ == 1 && mainMenuOpened_) {
                    sample.mainMenuToFirstLoadMs = Milliseconds(*mainMenuOpened_, load_->started);
                }
            }
            return sample;
        }

        std::optional<Clock::time_point> processStarted_;
        std::optional<Clock::time_point> mainMenuOpened_;
        std::optional<LoadAttempt> load_;
        std::uint64_t loadNumber_{0};
        bool loadingMenuOpen_{false};
    };
}
