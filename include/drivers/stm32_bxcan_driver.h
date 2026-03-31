#pragma once

// STM32F405 bxCAN driver using HAL directly (no external library)
// ODrive v3.x CAN1 pins: PB8 = RX, PB9 = TX
// APB1 = 42MHz → Prescaler=6, BS1=11TQ, BS2=2TQ → 500kbps

#include "can_driver.h"
#include <stm32f4xx_hal.h>

class STM32BxCANDriver : public CanDriver {
public:
    bool init() override {
        __HAL_RCC_CAN1_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();

        GPIO_InitTypeDef gpio = {};
        gpio.Pin       = GPIO_PIN_8 | GPIO_PIN_9;
        gpio.Mode      = GPIO_MODE_AF_PP;
        gpio.Pull      = GPIO_NOPULL;
        gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
        gpio.Alternate = GPIO_AF9_CAN1;
        HAL_GPIO_Init(GPIOB, &gpio);

        hcan_.Instance                  = CAN1;
        hcan_.Init.Prescaler            = 6;
        hcan_.Init.Mode                 = CAN_MODE_NORMAL;
        hcan_.Init.SyncJumpWidth        = CAN_SJW_1TQ;
        hcan_.Init.TimeSeg1             = CAN_BS1_11TQ;
        hcan_.Init.TimeSeg2             = CAN_BS2_2TQ;
        hcan_.Init.TimeTriggeredMode    = DISABLE;
        hcan_.Init.AutoBusOff           = ENABLE;
        hcan_.Init.AutoWakeUp           = DISABLE;
        hcan_.Init.AutoRetransmission   = ENABLE;
        hcan_.Init.ReceiveFifoLocked    = DISABLE;
        hcan_.Init.TransmitFifoPriority = DISABLE;

        if (HAL_CAN_Init(&hcan_) != HAL_OK) return false;

        // Accept all frames into FIFO0
        CAN_FilterTypeDef f = {};
        f.FilterBank           = 0;
        f.FilterMode           = CAN_FILTERMODE_IDMASK;
        f.FilterScale          = CAN_FILTERSCALE_32BIT;
        f.FilterIdHigh         = 0x0000;
        f.FilterIdLow          = 0x0000;
        f.FilterMaskIdHigh     = 0x0000;
        f.FilterMaskIdLow      = 0x0000;
        f.FilterFIFOAssignment = CAN_RX_FIFO0;
        f.FilterActivation     = ENABLE;
        if (HAL_CAN_ConfigFilter(&hcan_, &f) != HAL_OK) return false;

        return HAL_CAN_Start(&hcan_) == HAL_OK;
    }

    bool read(CanFrame& frame) override {
        if (HAL_CAN_GetRxFifoFillLevel(&hcan_, CAN_RX_FIFO0) == 0) return false;

        CAN_RxHeaderTypeDef hdr;
        uint8_t buf[8];
        if (HAL_CAN_GetRxMessage(&hcan_, CAN_RX_FIFO0, &hdr, buf) != HAL_OK) return false;

        frame.id  = hdr.StdId;
        frame.dlc = hdr.DLC;
        memcpy(frame.data, buf, hdr.DLC);
        return true;
    }

    void send(const CanFrame& frame) override {
        CAN_TxHeaderTypeDef hdr = {};
        hdr.StdId = frame.id;
        hdr.IDE   = CAN_ID_STD;
        hdr.RTR   = CAN_RTR_DATA;
        hdr.DLC   = frame.dlc;

        uint32_t mailbox;
        HAL_CAN_AddTxMessage(&hcan_, &hdr, const_cast<uint8_t*>(frame.data), &mailbox);
    }

private:
    CAN_HandleTypeDef hcan_ = {};
};
