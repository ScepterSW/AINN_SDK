#pragma once
#include <mutex>
#include <queue>
#include <condition_variable>

/*This lock can avoid that the thread lock starvation*/
class OrderLock
{
public:
    OrderLock(): locked_(false) {};
    void lock(void)
    {
        std::unique_lock<std::mutex> lock(order_lock_);
        if(locked_)
        {
            std::condition_variable cond_var;
            order_var_.emplace(&cond_var);
            cond_var.wait(lock);
        }
        else
        {
            locked_ = true;
        }
    }

    void unlock(void)
    {
        std::unique_lock<std::mutex> lock(order_lock_);
        if(order_var_.empty())
        {
            locked_ = false;
        }
        else
        {
            order_var_.front()->notify_all();
            order_var_.pop();
        }
    }
    std::mutex  order_lock_;
    std::queue<std::condition_variable *> order_var_;
    bool        locked_ = false;
};

class OrderLockWrapper
{
public:
    OrderLockWrapper(OrderLock *p_order_lock):p_order_lock_(p_order_lock)
    {
        p_order_lock_->lock();
    };
    ~OrderLockWrapper()
    {
        p_order_lock_->unlock();
    };

    OrderLock *p_order_lock_;
};

class Fairmutex 
{
    std::size_t next_ = 0;
    std::size_t curr_ = 0;
    std::condition_variable cv_;
    std::mutex mtx_;

public:
    Fairmutex() = default;
    ~Fairmutex() = default;

    Fairmutex(const Fairmutex&) = delete;
    Fairmutex& operator=(const Fairmutex&) = delete;

    void lock()
    {
        std::unique_lock<decltype(mtx_)> lk(mtx_);
        const std::size_t request = next_++;
        while (request != curr_) {
            cv_.wait(lk);
        }
    }

    bool try_lock()
    {
        std::lock_guard<decltype(mtx_)> lk(mtx_);
        if (next_ != curr_)
            return false;
        ++next_;
        return true;
    }

    void unlock()
    {
        std::lock_guard<decltype(mtx_)> lk(mtx_);
        ++curr_;
        cv_.notify_all();
    }
};

class FairMutexWrapper
{
public:
    FairMutexWrapper(Fairmutex *p_fair_mutex):p_fair_mutex_(p_fair_mutex)
    {
        p_fair_mutex_->lock();
    };
    ~FairMutexWrapper()
    {
        p_fair_mutex_->unlock();
    };

    Fairmutex *p_fair_mutex_;
};
