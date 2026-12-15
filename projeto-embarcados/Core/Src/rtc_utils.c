/*
 * rtc_utils.c
 *
 *  Created on: Jun 1, 2025
 *      Author: FeruMaga
 */


#include "rtc_utils.h"

void RTC_GetDateTime(RTC_HandleTypeDef* hrtc, RTC_TimeTypeDef* sTime, RTC_DateTypeDef* sDate) {
    HAL_RTC_GetTime(hrtc, sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(hrtc, sDate, RTC_FORMAT_BIN);
    RTC_SaveDate(hrtc); // mantém a data salva caso o dia tenha virado
}

// Implementação da função para obter a hora e a data atuais do RTC.
void RTC_SetDateTime(RTC_HandleTypeDef* hrtc, uint8_t hours, uint8_t minutes, uint8_t seconds, uint8_t day, uint8_t month, uint16_t year) {
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    sTime.Hours = hours;
    sTime.Minutes = minutes;
    sTime.Seconds = seconds;
    sDate.Date = day;
    sDate.Month = month;
    sDate.Year = year - 2000;

    HAL_RTC_SetTime(hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_SetDate(hrtc, &sDate, RTC_FORMAT_BIN);
    HAL_RTCEx_BKUPWrite(hrtc, RTC_BKP_DR1, RTC_BKUP_MAGIC);
    RTC_SaveDate(hrtc);
}

// Implementação da função para definir a hora e a data no RTC.
void RTC_FormatDateTime(RTC_TimeTypeDef* sTime, RTC_DateTypeDef* sDate, char* buffer, size_t bufferSize) {
    snprintf(buffer, bufferSize, "20%02d-%02d-%02d %02d:%02d:%02d",
             sDate->Year, sDate->Month, sDate->Date,
             sTime->Hours, sTime->Minutes, sTime->Seconds);
}

void RTC_SaveDate(RTC_HandleTypeDef* hrtc) {
    RTC_DateTypeDef* d = &hrtc->DateToUpdate;
    HAL_RTCEx_BKUPWrite(hrtc, RTC_BKP_DR2, ((uint32_t)d->Year << 8) | d->Month);
    HAL_RTCEx_BKUPWrite(hrtc, RTC_BKP_DR3, ((uint32_t)d->Date << 8) | d->WeekDay);
}

void RTC_RestoreDate(RTC_HandleTypeDef* hrtc) {
    uint32_t anoMes = HAL_RTCEx_BKUPRead(hrtc, RTC_BKP_DR2);
    uint32_t diaSemana = HAL_RTCEx_BKUPRead(hrtc, RTC_BKP_DR3);
    hrtc->DateToUpdate.Year = anoMes >> 8;
    hrtc->DateToUpdate.Month = anoMes & 0xFF;
    hrtc->DateToUpdate.Date = diaSemana >> 8;
    hrtc->DateToUpdate.WeekDay = diaSemana & 0xFF;
}
