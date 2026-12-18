#pragma once
#include <string>
#define UART_DE_MODE_PIN_NAME    "uart_de_mode"
#define UART485_NAME             "/dev/ttyS3"

class Uart485Com
{
public:
	Uart485Com(std::string portname, std::string de_pin_name);
	~Uart485Com();

	int32_t open(int32_t baudrate, uint8_t parity = 0, uint8_t databit = 8, uint8_t stopbit = 1, uint8_t sync_flag = 1);
	bool is_opened();
	void close();
	int32_t send(const uint8_t *buf, int32_t len);
	int32_t receive(uint8_t *p_buffer, int32_t max_buffer_len, int32_t min_expect_len, uint32_t timeout_ms);
private:
	int32_t set_baudrate(int32_t baudrate);
	int32_t set_attr(int32_t baudrate, uint8_t parity, uint8_t databit, uint8_t stopbit);
	int32_t set_uart_de_mode(uint8_t mode);
	void ensure_send_output();
private:
	std::string uart_name_;
	std::string de_pin_name_;
	int32_t serial_fd_ = -1;
};