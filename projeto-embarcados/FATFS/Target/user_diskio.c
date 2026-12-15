/* USER CODE BEGIN Header */
/**
 ******************************************************************************
  * @file    user_diskio.c
  * @brief   This file includes a diskio driver skeleton to be completed by the user.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
 /* USER CODE END Header */

#ifdef USE_OBSOLETE_USER_CODE_SECTION_0
/*
 * Warning: the user section 0 is no more in use (starting from CubeMx version 4.16.0)
 * To be suppressed in the future.
 * Kept to ensure backward compatibility with previous CubeMx versions when
 * migrating projects.
 * User code previously added there should be copied in the new user sections before
 * the section contents can be deleted.
 */
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */
#endif

/* USER CODE BEGIN DECL */

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "ff_gen_drv.h"
#include "main.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Driver de cartão SD em modo SPI (SPI2: PB13 SCK, PB14 MISO, PB15 MOSI; CS em PB12). */
#define SD_CS_PORT      GPIOB
#define SD_CS_PIN       GPIO_PIN_12
#define SD_TIMEOUT_MS   500
#define SD_SECTOR_SIZE  512

#define CMD0    0           /* GO_IDLE_STATE */
#define CMD8    8           /* SEND_IF_COND */
#define CMD16   16          /* SET_BLOCKLEN */
#define CMD17   17          /* READ_SINGLE_BLOCK */
#define CMD24   24          /* WRITE_BLOCK */
#define CMD55   55          /* APP_CMD */
#define CMD58   58          /* READ_OCR */
#define ACMD41  (0x80 | 41) /* SD_SEND_OP_COND (comando de aplicação) */

extern SPI_HandleTypeDef hspi2;

/* Private variables ---------------------------------------------------------*/
/* Disk status */
static volatile DSTATUS Stat = STA_NOINIT;
/* Cartões SDHC/SDXC endereçam por bloco; SDSC (v1/v2) por byte. */
static uint8_t isBlockAddressed = 0;

static uint8_t SD_SPI_Xfer(uint8_t out)
{
  uint8_t in = 0xFF;
  HAL_SPI_TransmitReceive(&hspi2, &out, &in, 1, SD_TIMEOUT_MS);
  return in;
}

static void SD_Deselect(void)
{
  HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_SET);
  SD_SPI_Xfer(0xFF); /* um ciclo extra para o cartão soltar a linha MISO */
}

/* Espera o cartão sair do estado ocupado (MISO em 0xFF). */
static int SD_WaitReady(void)
{
  uint32_t start = HAL_GetTick();
  while (SD_SPI_Xfer(0xFF) != 0xFF)
  {
    if (HAL_GetTick() - start > SD_TIMEOUT_MS) return 0;
  }
  return 1;
}

static void SD_SetPrescaler(uint32_t prescaler)
{
  hspi2.Init.BaudRatePrescaler = prescaler;
  HAL_SPI_Init(&hspi2);
}

/* Envia um comando e devolve a resposta R1 (0xFF em caso de timeout). */
static uint8_t SD_SendCmd(uint8_t cmd, uint32_t arg)
{
  if (cmd & 0x80)
  {
    cmd &= 0x7F;
    uint8_t r = SD_SendCmd(CMD55, 0);
    if (r > 1) return r;
  }

  SD_Deselect();
  HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_RESET);
  if (!SD_WaitReady()) return 0xFF;

  SD_SPI_Xfer(0x40 | cmd);
  SD_SPI_Xfer((uint8_t)(arg >> 24));
  SD_SPI_Xfer((uint8_t)(arg >> 16));
  SD_SPI_Xfer((uint8_t)(arg >> 8));
  SD_SPI_Xfer((uint8_t)arg);
  /* CRC só é verificado em CMD0 e CMD8 no modo SPI. */
  SD_SPI_Xfer(cmd == CMD0 ? 0x95 : (cmd == CMD8 ? 0x87 : 0x01));

  uint8_t r;
  int tries = 10;
  do { r = SD_SPI_Xfer(0xFF); } while ((r & 0x80) && --tries);
  return r;
}

static int SD_ReceiveBlock(BYTE *buff)
{
  uint32_t start = HAL_GetTick();
  uint8_t token;
  do { token = SD_SPI_Xfer(0xFF); } while (token == 0xFF && HAL_GetTick() - start < SD_TIMEOUT_MS);
  if (token != 0xFE) return 0;

  for (int i = 0; i < SD_SECTOR_SIZE; i++) buff[i] = SD_SPI_Xfer(0xFF);
  SD_SPI_Xfer(0xFF); /* descarta o CRC */
  SD_SPI_Xfer(0xFF);
  return 1;
}

static int SD_TransmitBlock(const BYTE *buff)
{
  if (!SD_WaitReady()) return 0;
  SD_SPI_Xfer(0xFE); /* token de início de bloco */
  for (int i = 0; i < SD_SECTOR_SIZE; i++) SD_SPI_Xfer(buff[i]);
  SD_SPI_Xfer(0xFF); /* CRC fictício */
  SD_SPI_Xfer(0xFF);
  return (SD_SPI_Xfer(0xFF) & 0x1F) == 0x05; /* dado aceito */
}

/* USER CODE END DECL */

/* Private function prototypes -----------------------------------------------*/
DSTATUS USER_initialize (BYTE pdrv);
DSTATUS USER_status (BYTE pdrv);
DRESULT USER_read (BYTE pdrv, BYTE *buff, DWORD sector, UINT count);
#if _USE_WRITE == 1
  DRESULT USER_write (BYTE pdrv, const BYTE *buff, DWORD sector, UINT count);
#endif /* _USE_WRITE == 1 */
#if _USE_IOCTL == 1
  DRESULT USER_ioctl (BYTE pdrv, BYTE cmd, void *buff);
#endif /* _USE_IOCTL == 1 */

Diskio_drvTypeDef  USER_Driver =
{
  USER_initialize,
  USER_status,
  USER_read,
#if  _USE_WRITE
  USER_write,
#endif  /* _USE_WRITE == 1 */
#if  _USE_IOCTL == 1
  USER_ioctl,
#endif /* _USE_IOCTL == 1 */
};

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Initializes a Drive
  * @param  pdrv: Physical drive number (0..)
  * @retval DSTATUS: Operation status
  */
DSTATUS USER_initialize (
	BYTE pdrv           /* Physical drive nmuber to identify the drive */
)
{
  /* USER CODE BEGIN INIT */
    if (pdrv != 0) return STA_NOINIT;

    /* PB12 como CS (o NSS do SPI2 está em modo software). */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = SD_CS_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_SET);
    HAL_GPIO_Init(SD_CS_PORT, &gpio);

    /* A inicialização do cartão exige clock <= 400 kHz: 24 MHz / 64 = 375 kHz. */
    SD_SetPrescaler(SPI_BAUDRATEPRESCALER_64);
    for (int i = 0; i < 10; i++) SD_SPI_Xfer(0xFF); /* >= 74 ciclos com CS alto */

    Stat = STA_NOINIT;
    isBlockAddressed = 0;
    uint8_t ocr[4];

    if (SD_SendCmd(CMD0, 0) == 1)
    {
      uint32_t start = HAL_GetTick();
      if (SD_SendCmd(CMD8, 0x1AA) == 1)
      {
        /* SD v2: confere se aceita 2,7-3,6 V e o padrão de eco. */
        for (int i = 0; i < 4; i++) ocr[i] = SD_SPI_Xfer(0xFF);
        if (ocr[2] == 0x01 && ocr[3] == 0xAA)
        {
          uint8_t r;
          while ((r = SD_SendCmd(ACMD41, 1UL << 30)) != 0 && HAL_GetTick() - start < 1000);
          if (r == 0 && SD_SendCmd(CMD58, 0) == 0)
          {
            for (int i = 0; i < 4; i++) ocr[i] = SD_SPI_Xfer(0xFF);
            isBlockAddressed = (ocr[0] & 0x40) != 0;
            Stat = 0;
          }
        }
      }
      else
      {
        /* SD v1 */
        uint8_t r;
        while ((r = SD_SendCmd(ACMD41, 0)) != 0 && HAL_GetTick() - start < 1000);
        if (r == 0 && SD_SendCmd(CMD16, SD_SECTOR_SIZE) == 0) Stat = 0;
      }
    }
    SD_Deselect();

    if (Stat == 0) SD_SetPrescaler(SPI_BAUDRATEPRESCALER_4); /* 6 MHz para transferência */
    return Stat;
  /* USER CODE END INIT */
}

/**
  * @brief  Gets Disk Status
  * @param  pdrv: Physical drive number (0..)
  * @retval DSTATUS: Operation status
  */
DSTATUS USER_status (
	BYTE pdrv       /* Physical drive number to identify the drive */
)
{
  /* USER CODE BEGIN STATUS */
    return pdrv == 0 ? Stat : STA_NOINIT;
  /* USER CODE END STATUS */
}

/**
  * @brief  Reads Sector(s)
  * @param  pdrv: Physical drive number (0..)
  * @param  *buff: Data buffer to store read data
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to read (1..128)
  * @retval DRESULT: Operation result
  */
DRESULT USER_read (
	BYTE pdrv,      /* Physical drive nmuber to identify the drive */
	BYTE *buff,     /* Data buffer to store read data */
	DWORD sector,   /* Sector address in LBA */
	UINT count      /* Number of sectors to read */
)
{
  /* USER CODE BEGIN READ */
    if (pdrv != 0 || count == 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    for (; count > 0; count--, sector++, buff += SD_SECTOR_SIZE)
    {
      DWORD addr = isBlockAddressed ? sector : sector * SD_SECTOR_SIZE;
      if (SD_SendCmd(CMD17, addr) != 0 || !SD_ReceiveBlock(buff)) break;
    }
    SD_Deselect();
    return count ? RES_ERROR : RES_OK;
  /* USER CODE END READ */
}

/**
  * @brief  Writes Sector(s)
  * @param  pdrv: Physical drive number (0..)
  * @param  *buff: Data to be written
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to write (1..128)
  * @retval DRESULT: Operation result
  */
#if _USE_WRITE == 1
DRESULT USER_write (
	BYTE pdrv,          /* Physical drive nmuber to identify the drive */
	const BYTE *buff,   /* Data to be written */
	DWORD sector,       /* Sector address in LBA */
	UINT count          /* Number of sectors to write */
)
{
  /* USER CODE BEGIN WRITE */
    if (pdrv != 0 || count == 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    for (; count > 0; count--, sector++, buff += SD_SECTOR_SIZE)
    {
      DWORD addr = isBlockAddressed ? sector : sector * SD_SECTOR_SIZE;
      if (SD_SendCmd(CMD24, addr) != 0 || !SD_TransmitBlock(buff)) break;
    }
    SD_Deselect();
    return count ? RES_ERROR : RES_OK;
  /* USER CODE END WRITE */
}
#endif /* _USE_WRITE == 1 */

/**
  * @brief  I/O control operation
  * @param  pdrv: Physical drive number (0..)
  * @param  cmd: Control code
  * @param  *buff: Buffer to send/receive control data
  * @retval DRESULT: Operation result
  */
#if _USE_IOCTL == 1
DRESULT USER_ioctl (
	BYTE pdrv,      /* Physical drive nmuber (0..) */
	BYTE cmd,       /* Control code */
	void *buff      /* Buffer to send/receive control data */
)
{
  /* USER CODE BEGIN IOCTL */
    if (pdrv != 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    switch (cmd)
    {
      case CTRL_SYNC: /* espera o cartão terminar a última escrita */
      {
        HAL_GPIO_WritePin(SD_CS_PORT, SD_CS_PIN, GPIO_PIN_RESET);
        int ready = SD_WaitReady();
        SD_Deselect();
        return ready ? RES_OK : RES_ERROR;
      }
      case GET_BLOCK_SIZE:
        *(DWORD*)buff = 1; /* tamanho do bloco de apagamento desconhecido */
        return RES_OK;
      default:
        /* shortcut: GET_SECTOR_COUNT (só usado por f_mkfs) não implementado; ler o CSD se precisar formatar pelo firmware. */
        return RES_PARERR;
    }
  /* USER CODE END IOCTL */
}
#endif /* _USE_IOCTL == 1 */

