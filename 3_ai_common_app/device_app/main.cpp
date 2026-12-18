#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <thread>
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <errno.h>
#include <getopt.h>
#include <sys/time.h>
#include <assert.h>

#include "cam_source.h"
#include "algo_wrapper.h"
#include "base_com.h"
#include "socket_com/socket_com.h"
#include "radiance_protocol/radiance_protocol_handler.h"
#include "log/device_log.h"
#include "misc/startup_args.h"
#include "signal_handler/sig_handler.h"
#include "signal_handler/seg_fault_handler.h"
#include "uart/uart_com.h"
#include "misc/misc_func.h"
#include "version/version.h"

#include "sdk_cam_source.h"
#include "device_config.h"
#include "device_bridge.h"

using namespace std;

std::shared_ptr<AlgorithmWrapper> p_algo_wrapper_ = std::make_shared<AlgorithmWrapper>();
std::shared_ptr<CameraSource>    p_cam_source_ = std::make_shared<SDKCameraSource>();
std::shared_ptr<DeviceConfig>    p_device_config_ = std::make_shared<DeviceConfig>();
std::shared_ptr<DeviceBridge> p_device_bridge_ = std::make_shared<DeviceBridge>(p_cam_source_, p_algo_wrapper_, p_device_config_);

//input queue
RingQueue<CameraFrame>    *p_cam_queue_   = new RingQueue<CameraFrame>(6);
std::condition_variable   cam_frame_cond_;
std::mutex  cam_frame_lock_;

//output queue
RingQueue<AlgoCombinedFrame> *p_output_queue_  = new RingQueue<AlgoCombinedFrame>(1);
std::condition_variable   thread_outdata_flag_;
std::mutex  thread_outdata_mutex_;

//Socket
std::shared_ptr<BaseCom>          p_cmd_com_handle_ = std::make_shared<SocketTcpCom>(SOCKET_CMD_PIPE_SERVER_PORT);
std::shared_ptr<BaseCom>          p_outdata_com_handle_ = std::make_shared<SocketTcpCom>(SOCKET_OUTDATA_PIPE_SERVER_PORT);

//protocol
std::shared_ptr<RadianceProtocol> p_rad_proto_handle_    = std::make_shared<RadianceProtocolHandler>(p_device_bridge_);

void get_frame_from_sdk_thread(void)
{
    std::string camera_ip = "127.0.0.1";
    p_cam_source_->init(camera_ip);

    DeviceInfoLog("The thread ID = %ld, cpu_nr = scheduler\n", gettidv1());
    DeviceInfoLog("Start the camera queue thread\n");
    int32_t write_data_cnt = 0;
    uint64_t last_fps_mark_time = __MY_MONO_TIMESTAMP__;
    while(1)
    {
        int32_t ret = p_cam_source_->get_frame(&p_cam_queue_->p_buf_in_[0], 1000);
        if(ret != RET_OK)
        {
            DeviceWarnLog("Get camera frame failed\n");
            continue;
        }
        {
            CameraFrame *p_cam_frame = p_cam_queue_->p_buf_in_[0];
            // DeviceWarnLog("Get camera frame successful, FrameIndex:%u, depth:%d ir:%d rgb:%d\n", 
            //                 p_cam_frame->head.frame_index,
            //                 p_cam_frame->depth_frame.frame_type,
            //                 p_cam_frame->ir_frame.frame_type,
            //                 p_cam_frame->rgb_frame.frame_type
            //             );

            ImageFrame *p_rgb_frame = &p_cam_frame->rgb_frame;
            uint64_t cur_mark_time = __MY_MONO_TIMESTAMP__;
            uint64_t delta_steady_time = cur_mark_time - last_fps_mark_time;
            if (++write_data_cnt >= 30 || (delta_steady_time>=1500))
            {
                double frame_instant_fps = write_data_cnt * 1000.0 / (delta_steady_time + 0.00000001); 
                DeviceInfoLog("Camera frame, D:%lu, RGB:%dx%d, FPS:%.3f\n", 
                                delta_steady_time, p_rgb_frame->width, p_rgb_frame->height, frame_instant_fps);
                write_data_cnt = 0;
                last_fps_mark_time = cur_mark_time;
            }
            std::unique_lock<std::mutex> lock(cam_frame_lock_);
            p_cam_queue_->push(&p_cam_queue_->p_buf_in_[0]);
            cam_frame_cond_.notify_all();
        }
    }
    DeviceInfoLog("Exit the camera queue thread\n");
    return;
}

void process_algo_input_thread(void *p_arg)
{
    AlgoInfoLog("The thread ID = %ld, cpu_nr = scheduler\n", gettidv1());
    uint8_t frame_cnt = 0;
    uint64_t last_Nframes_time = __MY_MONO_TIMESTAMP__;

    while (1)
    {
        {
            std::unique_lock<std::mutex> lock(cam_frame_lock_);
            cam_frame_cond_.wait_for(lock, std::chrono::milliseconds(10), [&]() { return (!p_cam_queue_->is_empty()); });
        }
        while (!p_cam_queue_->is_empty())
        {
            p_cam_queue_->pop();
            p_algo_wrapper_->push_cam_frame_to_algo(p_cam_queue_->p_buf_out_[0]);
            uint64_t current_steady_time = __MY_MONO_TIMESTAMP__;
            uint64_t delta_time_ms = current_steady_time - last_Nframes_time; 
            if (++frame_cnt >= 30 || (delta_time_ms>=1500))
            {
                double frame_instant_fps = frame_cnt * 1000.0 / (delta_time_ms*1.0 + 0.00000001); 
                AlgoInfoLog("Process algo input in time:%lu, D:%lu, FPS:%.3f\n", 
                            current_steady_time, delta_time_ms, frame_instant_fps);
                last_Nframes_time = current_steady_time;
                frame_cnt = 0;
            }
        }
    }
}

void algo_result_callback(AlgoCombinedFrame *p_result_frame)
{
    // DeviceInfoLog("Get result length=%d\n", p_result_frame->p_result->content_len);
    if(p_result_frame != NULL && (p_result_frame->p_result->content_len > 0))
    {
        AlgoCombinedFrame *p_cmb_frame = p_output_queue_->p_buf_in_[0];
        node_swap(&(p_result_frame->p_result), &p_cmb_frame->p_result);
        p_cmb_frame->frame_result = p_result_frame->frame_result;
        p_output_queue_->push(&p_output_queue_->p_buf_in_[0]);
        {
            std::unique_lock<std::mutex> lock(thread_outdata_mutex_);
            thread_outdata_flag_.notify_all();
        }
    }
}

void process_cmd_thread(void)
{
#ifdef CAM_CPU_AFFINITY
    int32_t cpu_nr = PROCESS_CMD_THREAD_CPU_ID;
    DeviceInfoLog("The thread ID = %ld, cpu_nr = %d\n", gettidv1(), cpu_nr);
    set_cpu_affinity(cpu_nr);
#else
    DeviceInfoLog("The thread ID = %ld, cpu_nr = scheduler\n", gettidv1());
#endif
    std::vector<uint8_t> p_in_data(BASE_PROTOCOL_MAX_VALID_FRAME_SIZE);
    std::vector<uint8_t> p_out_data(BASE_PROTOCOL_MAX_VALID_FRAME_SIZE);
    uint32_t in_data_len = 0, out_data_len = 0;
    while(1)
    {
        if(RET_ERROR == p_cmd_com_handle_->read(p_in_data.data(), &in_data_len, 100))
        {
            continue;
        }
        int32_t process_frame_count = 0;
        while(++process_frame_count <= 5)
        {
            int32_t process_ret = p_rad_proto_handle_->process_frame(p_in_data.data(), (int32_t)in_data_len, 
                                                                     p_out_data.data(), (int32_t *)&out_data_len, p_in_data.size());
            in_data_len = 0;/*clear it*/
            if (process_ret == PROTO_PARSE_ERROR)
            {
                // process failed
                break;
            }
            else if (process_ret == PROTO_PARSE_OK)
            {
                // parse_cmd OK
            }
            int32_t write_ret = p_cmd_com_handle_->write(p_out_data.data(), out_data_len, false);
            if (write_ret < 0)
            {
                // write failed
                break;
            }
        }
    }

    DeviceWarnLog("Exit the command thread\n");
}

void output_data_thread(void)
{
#ifdef CAM_CPU_AFFINITY
    int32_t cpu_nr = DATA_SEND_THREAD_CPU_ID;
    DeviceInfoLog("The thread ID = %ld, cpu_nr = %d\n", gettidv1(), cpu_nr);
    set_cpu_affinity(cpu_nr);
#else
    DeviceInfoLog("The thread ID = %ld, cpu_nr = scheduler\n", gettidv1());
#endif
    int32_t write_data_ret = RET_OK;
    int32_t write_data_cnt = 0;
    uint64_t  last_fps_mark_time = __MY_MONO_TIMESTAMP__;
    std::vector<uint8_t> p_out_data(PROTOCOL_SEND_BUFFER_SIZE);
    uint32_t out_data_len = 0;
    while (1)
    {
        {
            std::unique_lock<std::mutex> lock(thread_outdata_mutex_);
            thread_outdata_flag_.wait_for(lock, std::chrono::milliseconds(100));
        }
        while (!p_output_queue_->is_empty())
        {
            p_output_queue_->pop();

            DEVICE_ENTER_FUNCTION(Send_network_data);
            if(p_rad_proto_handle_->encode_data_frame(p_output_queue_->p_buf_out_[0], p_out_data.data(), 
                                    &out_data_len, p_out_data.size()) == PROTO_PROCESS_OK)
                                    {
                                        if (StartupParameter::instance().send_data_ways == TCP)
                                        {
                                            write_data_ret = p_outdata_com_handle_->write(p_out_data.data(), out_data_len, false);
                                        }
                                        else if(StartupParameter::instance().send_data_ways == UART485)
                                        {
                                            //use uart485
                                            std::string uart485_de_pin = "/sys/devices/platform/camera_io/";
                                            uart485_de_pin += UART_DE_MODE_PIN_NAME;
                                            Uart485Com uart_com(UART485_NAME, uart485_de_pin);
                                            if (uart_com.open(115200) == RET_OK)
                                            {
                                                uart_com.send(p_out_data.data(), out_data_len);
                                                uart_com.close();
                                                write_data_ret = RET_OK;
                                            }
                                            else
                                            {
                                                DeviceInfoLog("Open %s failed\n", UART485_NAME);
                                                write_data_ret = RET_ERROR;
                                            }
                                        }
                                        else
                                        {
                                            //no send
                                        }
                                    }
                                    else
                                    {
                                        write_data_ret = RET_ERROR;
                                    }      
            DEVICE_EXIT_FUNCTION(Send_network_data, true);

            if (RET_OK == write_data_ret)
            {
                uint64_t cur_mark_time = __MY_MONO_TIMESTAMP__;
                uint64_t delta_steady_time = cur_mark_time - last_fps_mark_time;
                if (++write_data_cnt >= 30 || (delta_steady_time>=1500))
                {
                    double frame_instant_fps = write_data_cnt * 1000.0 / (delta_steady_time + 0.00000001); 
                    DeviceInfoLog("Upload frame data  D:%lu, FPS:%.3f,send way is %d\n", delta_steady_time, frame_instant_fps, StartupParameter::instance().send_data_ways);
                    write_data_cnt = 0;
                    last_fps_mark_time = cur_mark_time;
                }
            }
            else if (RET_ERROR == write_data_ret)
            {
                //
            }
            else
            {
                /* code */
            }
        }
    }
    DeviceWarnLog("Exit the send data thread\n");
}


int main(int argc, char **argv)
{
    DeviceInfoLog("Main thread %lu, thread %ld\n", pthread_self(), gettidv1());
    DeviceInfoLog("Start the AI common world\n");

    int32_t proc_ret = RET_OK;
    
    print_version();
    parse_startup_args(argc, argv);
    sig_handler_init();
    reg_seg_fault_signal();

    //sdk get fram;
    {
        std::thread get_frame_thread(&get_frame_from_sdk_thread);
        pthread_setname_np(get_frame_thread.native_handle(), "Ai_cam_sdk");
        get_frame_thread.detach();
    }
    //push frame to alg
    {
        std::thread algo_input_thread(&process_algo_input_thread, (void *)NULL);
        pthread_setname_np(algo_input_thread.native_handle(), "AI_In");
        algo_input_thread.detach();
    }
    //get result from alg
    {
        AlgoWrapperResultFuncType alg_wrapper_result_func = std::bind(algo_result_callback, std::placeholders::_1);
        p_algo_wrapper_->set_result_func_cb(alg_wrapper_result_func);
        p_algo_wrapper_->start_algo_thread();

    }
    //send result to tcp
    p_outdata_com_handle_->initialize(NULL);
    {
        std::thread out_data_thread(&output_data_thread);
        pthread_setname_np(out_data_thread.native_handle(), "Ai_outdata");
        out_data_thread.detach();
    }
    //process cmd form tool
    p_cmd_com_handle_->initialize(NULL);
    {
        std::thread cmd_thread(&process_cmd_thread);
        pthread_setname_np(cmd_thread.native_handle(), "Ai_cmd");
        cmd_thread.detach();
    }

    while (1)
    {
        my_sleep(3);
    }

    DeviceInfoLog("Exit the AI world\n");
    if(p_cam_queue_)        delete p_cam_queue_;
    if(p_output_queue_)     delete p_output_queue_;

    return 0;
}
