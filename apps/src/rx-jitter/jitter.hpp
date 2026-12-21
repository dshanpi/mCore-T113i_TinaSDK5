#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

// The DSAV reader must be free to accept audio while video waits for its
// presentation time. A single worker preserves AVC reference frame order.
class TimedVideo {
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::milliseconds;
    struct Item {
        Clock::time_point due;
        std::function<void()> render;
    };
    std::deque<Item> queue;
    std::thread thread;
    std::condition_variable cv;
    std::mutex mutex;
    bool end = false, cancel = false;
    std::exception_ptr failure;

    void run() {
        std::unique_lock<std::mutex> lk(mutex);
        for (;;) {
            cv.wait(lk, [this]{return end || !queue.empty();});
            if (cancel || queue.empty()) return;
            auto due = queue.front().due;
            if (cv.wait_until(lk, due, [this]{return cancel;})) return;
            auto action = std::move(queue.front().render);
            queue.pop_front();
            cv.notify_all();
            lk.unlock();
            try { action(); }
            catch (...) {
                lk.lock();
                failure = std::current_exception();
                cv.notify_all();
                return;
            }
            lk.lock();
        }
    }
public:
    std::atomic<unsigned> discarded{0};
    bool put(Clock::time_point due, std::function<void()> f) {
        std::unique_lock<std::mutex> lk(mutex);
        if (!thread.joinable()) {
            end = cancel = false;
            failure = nullptr;
            thread = std::thread(&TimedVideo::run, this);
        }
        if (failure) std::rethrow_exception(failure);
        // At 15 fps two or three slots normally suffice. Allow 60 fps
        // fixtures as well. Never silently drop an inter-frame reference.
        if (queue.size() >= 12) return false;
        queue.push_back({due, std::move(f)});
        cv.notify_one();
        return true;
    }
    void finish(bool drain) {
        if (!thread.joinable()) return;
        {
            std::lock_guard<std::mutex> lk(mutex);
            end = true;
            cancel = !drain;
            cv.notify_all();
        }
        thread.join();
        discarded += unsigned(queue.size());
        queue.clear();
        if (drain && failure) std::rethrow_exception(failure);
    }
    ~TimedVideo() { finish(false); }
};
