# Data Logger com STM32F103

Projeto desenvolvido em grupo para a disciplina de Sistemas Embarcados 2. O objetivo foi construir um data logger embarcado capaz de coletar dados de sensores, aplicar filtragem digital, registrar data e hora das amostras e salvar os registros em um cartão SD.

## Visão geral

O firmware foi desenvolvido no STM32CubeIDE para o microcontrolador STM32F103C8T6. A aplicação utiliza ADC com DMA para leitura dos sensores, filtros Butterworth para suavização dos sinais, RTC para carimbo de data e hora, FATFS para gravação em cartão SD e USB CDC para comunicação com o computador.

## Funcionalidades

- Leitura de 8 canais analógicos via ADC + DMA.
- Medição de tensão, corrente, temperatura e massa.
- Filtragem digital Butterworth de segunda ordem.
- Registro de amostras com timestamp.
- Gravação dos dados em arquivo `.txt` no cartão SD.
- Comunicação USB CDC para mensagens de status, calibração e ajuste do relógio.

## Hardware utilizado

- STM32F103C8T6 com cristal HSE de 8 MHz (clock de 48 MHz). O esquema mostra 16 MHz, mas o firmware está configurado para 8 MHz.
- Módulo de cartão SD em SPI2: PB13 (SCK), PB14 (MISO), PB15 (MOSI) e PB12 (CS).
- Circuitos de condicionamento para sensores analógicos (PA0 a PA7).
- RTC interno com cristal de 32,768 kHz (LSE) e bateria CR2032 no VBAT, mantendo data e hora sem alimentação.
- Interface USB para comunicação com o host.

## Formato dos dados

Os dados são salvos em linhas de texto com campos separados por ponto e vírgula:

```txt
YYYY-MM-DD HH:MM:SS;T1=0.00V;C1=0.00A;TEMP1=0.00C;MASSA1=0.00kg;T2=0.00V;C2=0.00A;TEMP2=0.00C;MASSA2=0.00kg
```

## Comandos USB

Com a placa conectada, abra a porta serial virtual (USB CDC) em qualquer terminal e envie:

- Ajuste do relógio: `DATA=2025-06-12 14:30:00`
- Calibração (um ou mais parâmetros separados por vírgula): `T1_OFF=2047,T1_COEFF=0.1075`

Parâmetros de calibração aceitos: `T1`, `T2` (tensão), `C1`, `C2` (corrente), `TEMP1`, `TEMP2` (temperatura) e `MASSA1`, `MASSA2` (massa), cada um com os sufixos `_OFF` e `_COEFF`. O valor convertido é `(leitura_adc - OFF) * COEFF`.

## Estrutura do repositório

```txt
projeto-embarcados/   Projeto STM32CubeIDE com o firmware em C
Circuitos/            Diagramas, relatórios e materiais de apresentação
README.md             Documentação do projeto
```

## Como abrir o projeto

1. Instale o STM32CubeIDE.
2. Importe a pasta `projeto-embarcados` como projeto existente.
3. Compile o firmware no STM32CubeIDE.
4. Grave o firmware na placa STM32F103C8T6.

## Documentação

Informações completas sobre o circuito estão no arquivo:

```txt
Circuitos/Relatório Data Logger.pdf
```

![Circuito do projeto](Circuitos/circuito_atualizado.png)
