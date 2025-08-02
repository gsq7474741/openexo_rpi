#include "sensors/adc_mcp3008.h"
#include "hal/spi_hal.h"
#include "hal/gpio_hal.h"

namespace openexo {
namespace sensors {

bool MCP3008_ADC::initialized_ = false;
int MCP3008_ADC::spi_channel_ = 0;
int MCP3008_ADC::cs_pin_ = 8;
float MCP3008_ADC::vref_ = 3.3;

bool MCP3008_ADC::init(int spi_channel, int cs_pin, float vref) {
    if (initialized_) {
        return true;
    }
    
    spi_channel_ = spi_channel;
    cs_pin_ = cs_pin;
    vref_ = vref;
    
    // 初始化SPI
    if (!hal::SPI_HAL::init(spi_channel, 1000000, hal::SPIMode::MODE_0)) {
        return false;
    }
    
    // 初始化GPIO并设置CS引脚
    if (!hal::GPIO_HAL::init()) {
        return false;
    }
    
    hal::GPIO_HAL::pinMode(cs_pin, hal::PinMode::GPIO_OUTPUT);
    hal::GPIO_HAL::digitalWrite(cs_pin, hal::PinState::GPIO_HIGH); // CS默认为高电平
    
    initialized_ = true;
    return true;
}

uint16_t MCP3008_ADC::spiReadChannel(int channel) {
    if (!initialized_ || channel < 0 || channel > 7) {
        return 0;
    }
    
    // MCP3008 SPI协议：
    // 发送3个字节：
    // 字节1: 0x01 (起始位)
    // 字节2: 0x80 | (channel << 4) (单端模式 + 通道选择)
    // 字节3: 0x00 (填充)
    
    uint8_t tx_data[3] = {
        0x01,
        static_cast<uint8_t>(0x80 | (channel << 4)),
        0x00
    };
    
    uint8_t rx_data[3] = {0};
    
    // 拉低CS开始传输
    hal::GPIO_HAL::digitalWrite(cs_pin_, hal::PinState::GPIO_LOW);
    
    // SPI传输
    hal::SPI_HAL::transfer(tx_data, rx_data, 3);
    
    // 拉高CS结束传输
    hal::GPIO_HAL::digitalWrite(cs_pin_, hal::PinState::GPIO_HIGH);
    
    // 提取10位ADC值
    // 结果在rx_data[1]的低2位和rx_data[2]的全部8位
    uint16_t result = ((rx_data[1] & 0x03) << 8) | rx_data[2];
    
    return result;
}

uint16_t MCP3008_ADC::readChannel(int channel) {
    return spiReadChannel(channel);
}

float MCP3008_ADC::readVoltage(int channel) {
    uint16_t adc_value = readChannel(channel);
    return (adc_value * vref_) / 1023.0f;
}

float MCP3008_ADC::readVoltage(int channel, float vref) {
    uint16_t adc_value = readChannel(channel);
    return (adc_value * vref) / 1023.0f;
}

void MCP3008_ADC::readAllChannels(uint16_t values[8]) {
    for (int i = 0; i < 8; i++) {
        values[i] = readChannel(i);
    }
}

void MCP3008_ADC::setVref(float vref) {
    vref_ = vref;
}

float MCP3008_ADC::getVref() {
    return vref_;
}

bool MCP3008_ADC::isInitialized() {
    return initialized_;
}

void MCP3008_ADC::close() {
    if (initialized_) {
        hal::SPI_HAL::close();
        initialized_ = false;
    }
}

} // namespace sensors
} // namespace openexo
