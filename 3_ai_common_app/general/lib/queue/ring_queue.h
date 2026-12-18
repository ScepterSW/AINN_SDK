#pragma once

#include <queue>
#include <mutex>

using namespace std;

template <class T>
class RingQueue
{
public:
    RingQueue(uint32_t queue_size, uint32_t in_size=1, uint32_t out_size=1):q_size_(queue_size), q_count_(0), q_read_(0), q_write_(0)
    {
        p_buf_queue_.resize(queue_size);
        p_buf_in_.resize(in_size);
        p_buf_out_.resize(out_size);
        for (int32_t loop_i=0; loop_i<q_size_; loop_i++)
        {
            p_buf_queue_[loop_i] = new T;
        }
        for (uint32_t loop_i=0; loop_i<in_size; loop_i++)
        {
            p_buf_in_[loop_i] = new T;
        }
        for (uint32_t loop_i=0; loop_i<out_size; loop_i++)
        {
            p_buf_out_[loop_i] = new T;
        }
    }

    ~RingQueue()
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        for (int32_t loop_i=0; loop_i<q_size_; loop_i++)
        {
            delete p_buf_queue_[loop_i];
            p_buf_queue_[loop_i] = NULL;
        }
        for (uint32_t loop_i=0; loop_i<p_buf_in_.size(); loop_i++)
        {
            delete p_buf_in_[loop_i];
            p_buf_in_[loop_i] = NULL;
        }
        for (uint32_t loop_i=0; loop_i<p_buf_out_.size(); loop_i++)
        {
            delete p_buf_out_[loop_i];
            p_buf_out_[loop_i] = NULL;
        }

        q_count_ = 0;
        q_read_  = 0;
        q_write_ = 0;
        p_buf_queue_.resize(0);
        p_buf_in_.resize(0);
        p_buf_out_.resize(0);
    }

    bool is_empty()
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        return (q_count_ <= 0);
    }

    bool is_full()
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        return (q_count_ >= q_size_);
    }

    void push(T** buffer)
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        T* tmp;
        if (q_count_ >= q_size_)
        {
            q_read_ = (q_read_ + 1)%q_size_;
            q_count_ = q_size_ - 1;
        }
        tmp = p_buf_queue_[q_write_];
        p_buf_queue_[q_write_] = *buffer;
        *buffer = tmp;

        q_write_ = (q_write_ + 1)%q_size_;
        q_count_ ++;
    }

    bool pop(int32_t index = 0)
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        if(q_count_ <= 0)
        {
            return false;
        }
        T* tmp = p_buf_out_[index];
        p_buf_out_ [index]= p_buf_queue_[q_read_];
        p_buf_queue_[q_read_] = tmp;
        q_read_ = (q_read_ + 1)%q_size_;
        q_count_ --;
        return true;
    }

    void clear_queue()
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        q_read_  = 0;
        q_write_ = 0;
        q_count_ = 0;
    }
    int32_t size()
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        return q_count_;
    }
    
    int32_t lock()
    {
        data_mutex_.lock();
        q_peek_ = q_read_;
        q_peek_count_ = q_count_;
        return true;
    }
    int32_t peek()
    {
        if(q_peek_count_ <= 0)
        {
            return false;
        }
        p_buf_peek_ = p_buf_queue_[q_peek_];
        q_peek_ = (q_peek_ + 1)%q_size_;
        q_peek_count_ --;
        return true;
    }

    int32_t unlock()
    {
        q_peek_ = q_read_;
        q_peek_count_ = q_count_;
        data_mutex_.unlock();
        return true;
    }

    std::mutex data_mutex_;
    std::vector<T *> p_buf_queue_;
    std::vector<T *> p_buf_in_;
    std::vector<T *> p_buf_out_;

    int32_t q_size_;
    int32_t q_count_;
    int32_t q_read_;
    int32_t q_write_;
    int32_t q_peek_;
    int32_t q_peek_count_;

    T *p_buf_peek_;
};

template <class T>
inline void node_swap(T **a, T **b)
{
    T *tmp = *a;
    *a = *b;
    *b = tmp;
};