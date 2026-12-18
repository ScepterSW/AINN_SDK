// #include "algo_api.h"
// #include "log/device_log.h"
// /**
//  * @brief        Initialize the algorithm library. This function must be invoked before any other APIs.
//  * @param[in]    p_init_param     The pointer of the initialization parameter
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_initialize(const ALGO_INIT_PARAM_T *p_init_param)
// {
//     AlgoInfoLog("Running to here \n");
//     return ALGO_RET_OK;
// }

// /**
//  * @brief        Start the processing thread of the algorithm
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_ctrl_start(void)
// {
//     AlgoInfoLog("Running to here \n");
//     return ALGO_RET_OK;
// }

// /**
//  * @brief        Stop the processing thread of the algorithm
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_ctrl_stop(void)
// {
//     AlgoInfoLog("Running to here \n");
//     return ALGO_RET_OK;
// }

// /**
//  * @brief        Push frame data to the algorithm
//  * @param[in]    p_joint_frame    The pointer of the input frame
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_push_frame(const CAM_JOINT_FRAME_T *p_joint_frame)
// {
//     AlgoInfoLog("Running to here \n");
//     return ALGO_RET_OK;
// }

// /**
//  * @brief        Set the parameters of the algorithm
//  * @param[in]    in_param         The variable for the input parameter buffer
//  * @param[out]   out_param        The variable for the output parameter buffer
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */

// ALG_C_API_EXPORT ALGO_RET_E algo_set_param(const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out__buf_len)
// {
//     AlgoInfoLog("Running to here \n");   
//     *p_out_buf = p_in_buf;
//     *p_out__buf_len = in_buf_len; 
//     return ALGO_RET_OK;
// }
// /**
//  * @brief        Get the parameters of the algorithm
//  * @param[in]    in_param         The variable for the input parameter buffer
//  * @param[out]   out_param        The variable for the output parameter buffer
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_get_param(const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out__buf_len)
// {
//     AlgoInfoLog("Running to here \n");
//     *p_out_buf = p_in_buf;
//     *p_out__buf_len = in_buf_len;
//     return ALGO_RET_OK;
// }

// /**
//  * @brief        Sets the output handle for the specified output type
//  * @param[in]    outputHandleType          The specified output type
//  * @param[in]    p_output_handle  The output handle for the specified output type
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_set_output_handle(OutputHandleType outputHandleType, void *p_output_handle)
// {
//     AlgoInfoLog("Running to here \n");
//     return ALGO_RET_OK;
// }

// /**
//  * @brief        Releases the resources used by the algorithm library. After invoking this function, no other APIs should be invoked except algo_initialize..
//  * @return       ::ALGO_RET_OK    If the function succeeded, or one of the error values defined by ::ALGO_RET_E.
//  */
// ALG_C_API_EXPORT ALGO_RET_E algo_release(void)
// {
//     AlgoInfoLog("Running to here \n");
//     return ALGO_RET_OK;
// }